#define _GNU_SOURCE
#include "container.hpp"
#include <cstring>
#include <ctime>
#include <errno.h>
#include <fcntl.h>
#include <filesystem>
#include <sched.h>
#include <signal.h>
#include <spdlog/spdlog.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

namespace docker_rebuild {

Container::Container(const ContainerConfig &config) : config_(config) {
  // Initialize managers
  cgroup_manager_ = std::make_unique<cgroup::CgroupManager>();
  network_manager_ = std::make_unique<network::NetworkManager>();
  storage_ = std::make_unique<storage::ContainerStorage>();

  // Configure namespaces based on config
  if (config_.enable_pid) {
    namespace_manager_.enablePidNamespace();
  }
  if (config_.enable_mount) {
    namespace_manager_.enableMountNamespace(config_.rootfs_path);
  }
  if (config_.enable_network) {
    namespace_manager_.enableNetworkNamespace();
  }
  if (config_.enable_uts) {
    namespace_manager_.enableUtsNamespace(config_.hostname);
  }
  if (config_.enable_ipc) {
    namespace_manager_.enableIpcNamespace();
  }
  if (config_.enable_user) {
    namespace_manager_.enableUserNamespace();
  }
}

int Container::run() {
#ifdef __linux__
  spdlog::info("Starting container {} with command: {}", config_.container_id,
               config_.command);

  // Setup network if enabled
  if (config_.enable_network) {
    network::NetworkConfig net_config;
    net_config.container_id = config_.container_id;
    if (!network_manager_->setup(net_config)) {
      spdlog::warn("Network setup failed, continuing anyway");
    }
  }

  // Setup cgroups if limits specified
  if (config_.cpu_percent > 0 || config_.memory_mb > 0) {
    cgroup::CgroupConfig cg_config;
    cg_config.container_id = config_.container_id;
    cg_config.cpu_percent = config_.cpu_percent;
    cg_config.memory_mb = config_.memory_mb;
    cg_config.memory_swap_mb = config_.memory_swap_mb;
    if (!cgroup_manager_->create(cg_config)) {
      spdlog::warn("Cgroup setup failed, continuing anyway");
    }
  }

  // Save container metadata
  storage::ContainerMetadata metadata;
  metadata.id = config_.container_id;
  metadata.name = config_.container_name;
  metadata.image = config_.image;
  metadata.command = config_.command;
  metadata.args = config_.args;
  metadata.status = storage::ContainerStatus::CREATED;
  metadata.created_at = std::time(nullptr);
  storage_->save(metadata);

  // Get combined clone flags
  int clone_flags = namespace_manager_.getCloneFlags();
  clone_flags |= SIGCHLD; // Parent gets signal when child terminates

  // Stack for child process
  const int STACK_SIZE = 1024 * 1024; // 1MB
  char *stack = static_cast<char *>(malloc(STACK_SIZE));
  if (!stack) {
    spdlog::error("Failed to allocate stack");
    return -1;
  }

  // Clone new process with all namespaces
  pid_t pid = clone(childFunction, stack + STACK_SIZE, clone_flags, this);

  if (pid < 0) {
    spdlog::error("Failed to clone process: {}", strerror(errno));
    free(stack);
    return -1;
  }

  container_pid_ = pid;
  spdlog::info("Container process created with PID: {}", pid);

  // Add to cgroup
  if (config_.cpu_percent > 0 || config_.memory_mb > 0) {
    cgroup_manager_->addProcess(pid, config_.container_id);
  }

  // Update storage
  storage_->updatePid(config_.container_id, pid);
  storage_->updateStatus(config_.container_id,
                         storage::ContainerStatus::RUNNING);

  // Network veth will be moved to container namespace by network manager
  // This happens after clone but before the child process starts

  // Handle detached mode
  if (config_.detach) {
    // Detached mode: don't wait, return immediately
    spdlog::info("Container {} running in detached mode with PID: {}",
                 config_.container_id, pid);
    // Don't free stack in detached mode - child process is still using it
    // Stack will be freed when process exits
    return 0;
  }

  // Attached mode: wait for child process to finish
  int status;
  if (waitpid(pid, &status, 0) < 0) {
    spdlog::error("Failed to wait for child process: {}", strerror(errno));
    free(stack);
    return -1;
  }

  free(stack);

  // Update storage with exit status
  int exit_code = -1;
  if (WIFEXITED(status)) {
    exit_code = WEXITSTATUS(status);
    spdlog::info("Container exited with code: {}", exit_code);
    metadata.exit_code = exit_code;
    storage_->updateStatus(config_.container_id,
                           storage::ContainerStatus::EXITED);
  } else if (WIFSIGNALED(status)) {
    spdlog::warn("Container terminated by signal: {}", WTERMSIG(status));
    exit_code = 128 + WTERMSIG(status);
    storage_->updateStatus(config_.container_id,
                           storage::ContainerStatus::EXITED);
  }

  // Cleanup
  if (config_.enable_network) {
    network_manager_->cleanup(config_.container_id);
  }
  if (config_.cpu_percent > 0 || config_.memory_mb > 0) {
    cgroup_manager_->remove(config_.container_id);
  }

  return exit_code;
#else
  spdlog::error("Container execution requires Linux");
  return -1;
#endif
}

bool Container::setupRootfs() {
#ifdef __linux__
  if (config_.rootfs_path.empty()) {
    spdlog::warn("No rootfs path specified, skipping rootfs setup");
    return true;
  }

  // Check if rootfs exists (follow symlinks)
  std::error_code ec;
  if (!std::filesystem::exists(config_.rootfs_path, ec)) {
    spdlog::error("Rootfs path does not exist: {}", config_.rootfs_path);

    // Try to resolve symlink if it's a symlink
    if (std::filesystem::is_symlink(config_.rootfs_path, ec)) {
      try {
        auto resolved = std::filesystem::read_symlink(config_.rootfs_path);
        spdlog::info("Rootfs is a symlink, resolved to: {}", resolved.string());
      } catch (...) {
        // Ignore errors
      }
    }
    return false;
  }

  // Resolve symlink to actual path if it's a symlink
  std::string actual_path = config_.rootfs_path;
  if (std::filesystem::is_symlink(config_.rootfs_path, ec)) {
    try {
      auto resolved = std::filesystem::canonical(config_.rootfs_path);
      actual_path = resolved.string();
      spdlog::info("Rootfs symlink resolved to: {}", actual_path);
    } catch (const std::filesystem::filesystem_error &e) {
      spdlog::warn("Failed to resolve symlink: {}, using original path",
                   e.what());
    }
  }

  // CRITICAL: Make root mount private BEFORE any mounts
  // This prevents mount propagation to the host filesystem
  auto *mount_ns = namespace_manager_.getMountNamespace();
  if (mount_ns) {
    if (!mount_ns->makeRootPrivate()) {
      spdlog::error(
          "Failed to make root mount private - this is a security risk!");
      return false;
    }

    // Now safe to mount filesystems - they won't propagate to host
    if (!mount_ns->mountProc()) {
      spdlog::warn("Failed to mount /proc, continuing anyway");
    }
    if (!mount_ns->mountSys()) {
      spdlog::warn("Failed to mount /sys, continuing anyway");
    }
    if (!mount_ns->mountDev()) {
      spdlog::warn("Failed to mount /dev, continuing anyway");
    }
  }

  spdlog::info("Rootfs setup completed");
  return true;
#else
  return false;
#endif
}

int Container::executeCommand() {
#ifdef __linux__
  // Setup rootfs if mount namespace is enabled
  if (config_.enable_mount) {
    setupRootfs();
  }

  // Prepare arguments for execvp
  std::vector<char *> argv;
  argv.push_back(const_cast<char *>(config_.command.c_str()));
  for (const auto &arg : config_.args) {
    argv.push_back(const_cast<char *>(arg.c_str()));
  }
  argv.push_back(nullptr);

  spdlog::info("Executing command: {}", config_.command);
  for (const auto &arg : config_.args) {
    spdlog::info("  Arg: {}", arg);
  }

  // Execute the command
  execvp(config_.command.c_str(), argv.data());

  // If we reach here, execvp failed
  spdlog::error("Failed to execute command: {}", strerror(errno));
  return 1;
#else
  spdlog::error("Command execution requires Linux");
  return 1;
#endif
}

bool Container::stop() {
#ifdef __linux__
  if (container_pid_ == 0) {
    spdlog::error("Container not running");
    return false;
  }

  if (kill(container_pid_, SIGTERM) < 0) {
    spdlog::error("Failed to stop container: {}", strerror(errno));
    return false;
  }

  storage_->updateStatus(config_.container_id,
                         storage::ContainerStatus::STOPPED);
  spdlog::info("Container {} stopped", config_.container_id);
  return true;
#else
  return false;
#endif
}

int Container::childFunction(void *arg) {
  Container *container = static_cast<Container *>(arg);
  return container->executeCommand();
}

} // namespace docker_rebuild

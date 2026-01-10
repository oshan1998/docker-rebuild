#include "cgroup_manager.hpp"
#include <cstring>
#include <errno.h>
#include <filesystem>
#include <fstream>
#include <spdlog/spdlog.h>
#include <sys/stat.h>
#include <unistd.h>

namespace docker_rebuild::cgroup {

CgroupManager::CgroupManager() {
  // Try to detect cgroup v2 mount point
  if (isCgroupV2Available()) {
    cgroup_root_ = "/sys/fs/cgroup";
  } else {
    cgroup_root_ = "/sys/fs/cgroup";
  }
}

CgroupManager::~CgroupManager() = default;

bool CgroupManager::isCgroupV2Available() {
#ifdef __linux__
  struct stat st;
  if (stat("/sys/fs/cgroup/cgroup.controllers", &st) == 0) {
    return true;
  }
#endif
  return false;
}

std::string CgroupManager::getCgroupPath(const std::string &container_id) {
  return cgroup_root_ + "/docker-rebuild/" + container_id;
}

bool CgroupManager::writeCgroupFile(const std::string &path,
                                    const std::string &content) {
#ifdef __linux__
  std::ofstream file(path);
  if (!file.is_open()) {
    return false;
  }
  file << content;
  file.close();
  return true;
#else
  (void)path;
  (void)content;
  return false;
#endif
}

bool CgroupManager::create(const CgroupConfig &config) {
#ifdef __linux__
  std::string cgroup_path = getCgroupPath(config.container_id);

  // Create cgroup directory
  std::error_code ec;
  std::filesystem::create_directories(cgroup_path, ec);
  if (ec) {
    spdlog::error("Failed to create cgroup directory: {}", ec.message());
    return false;
  }

  // Set CPU limit if specified
  if (config.cpu_percent > 0) {
    setCpuLimit(config.container_id, config.cpu_percent);
  }

  // Set memory limit if specified
  if (config.memory_mb > 0) {
    setMemoryLimit(config.container_id, config.memory_mb);
  }

  // Set swap limit if specified
  if (config.memory_swap_mb > 0) {
    setSwapLimit(config.container_id, config.memory_swap_mb);
  }

  spdlog::info("Cgroup created for container: {}", config.container_id);
  return true;
#else
  (void)config;
  spdlog::warn("Cgroups not supported on this platform");
  return false;
#endif
}

bool CgroupManager::addProcess(pid_t pid, const std::string &container_id) {
#ifdef __linux__
  std::string cgroup_procs = getCgroupPath(container_id) + "/cgroup.procs";
  std::string pid_str = std::to_string(pid);
  return writeCgroupFile(cgroup_procs, pid_str);
#else
  (void)pid;
  (void)container_id;
  return false;
#endif
}

bool CgroupManager::setCpuLimit(const std::string &container_id,
                                int cpu_percent) {
#ifdef __linux__
  if (cpu_percent < 0 || cpu_percent > 100) {
    spdlog::error("CPU percent must be between 0 and 100");
    return false;
  }

  // For cgroup v2, use cpu.max
  std::string cpu_max = getCgroupPath(container_id) + "/cpu.max";
  std::string cpu_limit = std::to_string(cpu_percent) + "%";
  bool success = writeCgroupFile(cpu_max, cpu_limit);

  if (success) {
    spdlog::info("CPU limit set to {}% for container: {}", cpu_percent,
                 container_id);
  }
  return success;
#else
  (void)container_id;
  (void)cpu_percent;
  return false;
#endif
}

bool CgroupManager::setMemoryLimit(const std::string &container_id,
                                   int64_t memory_mb) {
#ifdef __linux__
  std::string memory_max = getCgroupPath(container_id) + "/memory.max";
  int64_t memory_bytes = memory_mb * 1024 * 1024;
  std::string memory_limit = std::to_string(memory_bytes);
  bool success = writeCgroupFile(memory_max, memory_limit);

  if (success) {
    spdlog::info("Memory limit set to {}MB for container: {}", memory_mb,
                 container_id);
  }
  return success;
#else
  (void)container_id;
  (void)memory_mb;
  return false;
#endif
}

bool CgroupManager::setSwapLimit(const std::string &container_id,
                                 int64_t swap_mb) {
#ifdef __linux__
  std::string memory_swap_max =
      getCgroupPath(container_id) + "/memory.swap.max";
  int64_t swap_bytes = swap_mb * 1024 * 1024;
  std::string swap_limit = std::to_string(swap_bytes);
  bool success = writeCgroupFile(memory_swap_max, swap_limit);

  if (success) {
    spdlog::info("Swap limit set to {}MB for container: {}", swap_mb,
                 container_id);
  }
  return success;
#else
  (void)container_id;
  (void)swap_mb;
  return false;
#endif
}

bool CgroupManager::remove(const std::string &container_id) {
#ifdef __linux__
  std::string cgroup_path = getCgroupPath(container_id);
  std::error_code ec;
  std::filesystem::remove_all(cgroup_path, ec);
  if (ec) {
    spdlog::error("Failed to remove cgroup: {}", ec.message());
    return false;
  }
  spdlog::info("Cgroup removed for container: {}", container_id);
  return true;
#else
  (void)container_id;
  return false;
#endif
}

} // namespace docker_rebuild::cgroup

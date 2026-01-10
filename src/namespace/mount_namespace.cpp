#define _GNU_SOURCE
#include "mount_namespace.hpp"
#include <cstring>
#include <errno.h>
#include <fcntl.h>
#include <sched.h>
#include <spdlog/spdlog.h>
#include <string>
#include <sys/mount.h>
#include <sys/stat.h>
#include <unistd.h>

namespace docker_rebuild::namespace_ {
MountNamespace::MountNamespace(const std::string& rootfs) : rootfs_path_(rootfs) {}

bool MountNamespace::create() {
#ifdef __linux__
  if (unshare(CLONE_NEWNS) < 0) {
    spdlog::error("Failed to create mount namespace: {}", strerror(errno));
    return false;
  }
  spdlog::info("Mount namespace created successfully");
  return true;
#else
  spdlog::warn("Mount namespace creation not supported on this platform (requires Linux)");
  return false;
#endif
}

bool MountNamespace::enter(pid_t pid) {
#ifdef __linux__
  std::string path = "/proc/" + std::to_string(pid) + "/ns/mnt";
  int namespace_fd = open(path.c_str(), O_RDONLY);

  if (namespace_fd < 0) {
    spdlog::error("Failed to open mount namespace: {}", strerror(errno));
    return false;
  }

  if (setns(namespace_fd, CLONE_NEWNS) < 0) {
    spdlog::error("Failed to enter mount namespace: {}", strerror(errno));
    close(namespace_fd);
    return false;
  }

  close(namespace_fd);
  spdlog::info("Mount namespace entered successfully for PID: {}", pid);
  return true;
#else
  (void)pid;
  spdlog::warn("Entering mount namespace not supported on this platform (requires Linux)");
  return false;
#endif
}

bool MountNamespace::makeRootPrivate() {
#ifdef __linux__
  // CRITICAL: Make root mount private to prevent mount propagation to host
  // This MUST be done before any mounts to ensure isolation
  if (mount("none", "/", NULL, MS_REC | MS_PRIVATE, NULL) < 0) {
    spdlog::error("Failed to make root mount private: {}", strerror(errno));
    return false;
  }
  spdlog::info("Root mount made private (isolated from host)");
  return true;
#else
  return false;
#endif
}

bool MountNamespace::setupRootfs(const std::string& rootfs_path) {
#ifdef __linux__
  rootfs_path_ = rootfs_path;
  
  // CRITICAL: Make root mount private FIRST before any mounts
  if (!makeRootPrivate()) {
    spdlog::error("Failed to make root mount private, aborting rootfs setup");
    return false;
  }
  
  // Implementation for setting up rootfs would go here
  // This typically involves pivot_root or chroot
  spdlog::info("Rootfs setup: {}", rootfs_path);
  return true;
#else
  (void)rootfs_path;
  return false;
#endif
}

bool MountNamespace::mountProc() {
#ifdef __linux__
  if (mount("proc", "/proc", "proc", 0, nullptr) < 0) {
    spdlog::error("Failed to mount /proc: {}", strerror(errno));
    return false;
  }
  spdlog::info("Mounted /proc successfully");
  return true;
#else
  return false;
#endif
}

bool MountNamespace::mountSys() {
#ifdef __linux__
  if (mount("sysfs", "/sys", "sysfs", 0, nullptr) < 0) {
    spdlog::error("Failed to mount /sys: {}", strerror(errno));
    return false;
  }
  spdlog::info("Mounted /sys successfully");
  return true;
#else
  return false;
#endif
}

bool MountNamespace::mountDev() {
#ifdef __linux__
  if (mount("tmpfs", "/dev", "tmpfs", 0, nullptr) < 0) {
    spdlog::error("Failed to mount /dev: {}", strerror(errno));
    return false;
  }
  spdlog::info("Mounted /dev successfully");
  return true;
#else
  return false;
#endif
}

std::string MountNamespace::getType() const { return "MOUNT"; }

int MountNamespace::getFlags() const { return CLONE_NEWNS; }

} // namespace docker_rebuild::namespace_


#define _GNU_SOURCE
#include "pid_namespace.hpp"
#include <cstring>
#include <errno.h>
#include <fcntl.h>
#include <sched.h>
#include <spdlog/spdlog.h>
#include <string>
#include <sys/wait.h>
#include <unistd.h>

// Linux namespace constants and functions (not available on macOS)
#ifndef CLONE_NEWPID
#define CLONE_NEWPID 0x20000000
#endif

#ifdef __linux__
#include <sys/syscall.h>
// unshare and setns are Linux-specific and available via <sched.h>
#else
// Note: unshare and setns are Linux-specific system calls
// These functions are not available on macOS/BSD systems
// The code will compile but namespace operations will fail at runtime
#endif

namespace docker_rebuild::namespace_ {
bool PidNamespace::create() {
#ifdef __linux__
  if (unshare(CLONE_NEWPID) < 0) {
    spdlog::error("Failed to create PID namespace: {}", strerror(errno));
    return false;
  }
  spdlog::info("PID namespace created successfully");
  return true;
#else
  spdlog::warn(
      "PID namespace creation not supported on this platform (requires Linux)");
  return false;
#endif
}

bool PidNamespace::enter(pid_t pid) {
#ifdef __linux__
  std::string path = "/proc/" + std::to_string(pid) + "/ns/pid";
  int namespace_fd = open(path.c_str(), O_RDONLY);

  if (namespace_fd < 0) {
    spdlog::error("Failed to open PID namespace: {}", strerror(errno));
    return false;
  }

  if (setns(namespace_fd, CLONE_NEWPID) < 0) {
    spdlog::error("Failed to enter PID namespace: {}", strerror(errno));
    close(namespace_fd);
    return false;
  }

  close(namespace_fd);
  spdlog::info("PID namespace entered successfully for PID: {}", pid);
  return true;
#else
  (void)pid;
  spdlog::warn(
      "Entering PID namespace not supported on this platform (requires Linux)");
  return false;
#endif
}

std::string PidNamespace::getType() const { return "PID"; }

int PidNamespace::getFlags() const { return CLONE_NEWPID; }
} // namespace docker_rebuild::namespace_
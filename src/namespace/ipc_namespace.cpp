#define _GNU_SOURCE
#include "ipc_namespace.hpp"
#include <cstring>
#include <errno.h>
#include <fcntl.h>
#include <sched.h>
#include <spdlog/spdlog.h>
#include <string>
#include <unistd.h>

namespace docker_rebuild::namespace_ {
bool IpcNamespace::create() {
#ifdef __linux__
  if (unshare(CLONE_NEWIPC) < 0) {
    spdlog::error("Failed to create IPC namespace: {}", strerror(errno));
    return false;
  }
  spdlog::info("IPC namespace created successfully");
  return true;
#else
  spdlog::warn(
      "IPC namespace creation not supported on this platform (requires Linux)");
  return false;
#endif
}

bool IpcNamespace::enter(pid_t pid) {
#ifdef __linux__
  std::string path = "/proc/" + std::to_string(pid) + "/ns/ipc";
  int namespace_fd = open(path.c_str(), O_RDONLY);

  if (namespace_fd < 0) {
    spdlog::error("Failed to open IPC namespace: {}", strerror(errno));
    return false;
  }

  if (setns(namespace_fd, CLONE_NEWIPC) < 0) {
    spdlog::error("Failed to enter IPC namespace: {}", strerror(errno));
    close(namespace_fd);
    return false;
  }

  close(namespace_fd);
  spdlog::info("IPC namespace entered successfully for PID: {}", pid);
  return true;
#else
  (void)pid;
  spdlog::warn(
      "Entering IPC namespace not supported on this platform (requires Linux)");
  return false;
#endif
}

std::string IpcNamespace::getType() const { return "IPC"; }

int IpcNamespace::getFlags() const { return CLONE_NEWIPC; }

} // namespace docker_rebuild::namespace_

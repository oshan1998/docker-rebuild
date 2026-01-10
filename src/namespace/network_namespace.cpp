#define _GNU_SOURCE
#include "network_namespace.hpp"
#include <cstring>
#include <errno.h>
#include <fcntl.h>
#include <sched.h>
#include <spdlog/spdlog.h>
#include <string>
#include <unistd.h>

namespace docker_rebuild::namespace_ {
bool NetworkNamespace::create() {
#ifdef __linux__
  if (unshare(CLONE_NEWNET) < 0) {
    spdlog::error("Failed to create network namespace: {}", strerror(errno));
    return false;
  }
  spdlog::info("Network namespace created successfully");
  return true;
#else
  spdlog::warn("Network namespace creation not supported on this platform "
               "(requires Linux)");
  return false;
#endif
}

bool NetworkNamespace::enter(pid_t pid) {
#ifdef __linux__
  std::string path = "/proc/" + std::to_string(pid) + "/ns/net";
  int namespace_fd = open(path.c_str(), O_RDONLY);

  if (namespace_fd < 0) {
    spdlog::error("Failed to open network namespace: {}", strerror(errno));
    return false;
  }

  if (setns(namespace_fd, CLONE_NEWNET) < 0) {
    spdlog::error("Failed to enter network namespace: {}", strerror(errno));
    close(namespace_fd);
    return false;
  }

  close(namespace_fd);
  spdlog::info("Network namespace entered successfully for PID: {}", pid);
  return true;
#else
  (void)pid;
  spdlog::warn("Entering network namespace not supported on this platform "
               "(requires Linux)");
  return false;
#endif
}

std::string NetworkNamespace::getType() const { return "NETWORK"; }

int NetworkNamespace::getFlags() const { return CLONE_NEWNET; }

} // namespace docker_rebuild::namespace_

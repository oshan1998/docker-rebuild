#define _GNU_SOURCE
#include "uts_namespace.hpp"
#include <cstring>
#include <errno.h>
#include <fcntl.h>
#include <sched.h>
#include <spdlog/spdlog.h>
#include <string>
#include <sys/utsname.h>
#include <unistd.h>

namespace docker_rebuild::namespace_ {
UtsNamespace::UtsNamespace(const std::string &hostname) : hostname_(hostname) {}

bool UtsNamespace::create() {
#ifdef __linux__
  if (unshare(CLONE_NEWUTS) < 0) {
    spdlog::error("Failed to create UTS namespace: {}", strerror(errno));
    return false;
  }
  spdlog::info("UTS namespace created successfully");

  if (!hostname_.empty()) {
    return setHostname(hostname_);
  }
  return true;
#else
  spdlog::warn(
      "UTS namespace creation not supported on this platform (requires Linux)");
  return false;
#endif
}

bool UtsNamespace::enter(pid_t pid) {
#ifdef __linux__
  std::string path = "/proc/" + std::to_string(pid) + "/ns/uts";
  int namespace_fd = open(path.c_str(), O_RDONLY);

  if (namespace_fd < 0) {
    spdlog::error("Failed to open UTS namespace: {}", strerror(errno));
    return false;
  }

  if (setns(namespace_fd, CLONE_NEWUTS) < 0) {
    spdlog::error("Failed to enter UTS namespace: {}", strerror(errno));
    close(namespace_fd);
    return false;
  }

  close(namespace_fd);
  spdlog::info("UTS namespace entered successfully for PID: {}", pid);
  return true;
#else
  (void)pid;
  spdlog::warn(
      "Entering UTS namespace not supported on this platform (requires Linux)");
  return false;
#endif
}

bool UtsNamespace::setHostname(const std::string &hostname) {
#ifdef __linux__
  if (sethostname(hostname.c_str(), hostname.length()) < 0) {
    spdlog::error("Failed to set hostname: {}", strerror(errno));
    return false;
  }
  spdlog::info("Hostname set to: {}", hostname);
  hostname_ = hostname;
  return true;
#else
  (void)hostname;
  return false;
#endif
}

std::string UtsNamespace::getType() const { return "UTS"; }

int UtsNamespace::getFlags() const { return CLONE_NEWUTS; }

} // namespace docker_rebuild::namespace_

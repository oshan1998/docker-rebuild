#define _GNU_SOURCE
#include "user_namespace.hpp"
#include <cstring>
#include <errno.h>
#include <fcntl.h>
#include <sched.h>
#include <spdlog/spdlog.h>
#include <string>
#include <unistd.h>

namespace docker_rebuild::namespace_ {
UserNamespace::UserNamespace(uid_t uid_map, gid_t gid_map)
    : uid_map_(uid_map), gid_map_(gid_map) {}

bool UserNamespace::create() {
#ifdef __linux__
  if (unshare(CLONE_NEWUSER) < 0) {
    spdlog::error("Failed to create user namespace: {}", strerror(errno));
    return false;
  }
  spdlog::info("User namespace created successfully");
  return true;
#else
  spdlog::warn("User namespace creation not supported on this platform "
               "(requires Linux)");
  return false;
#endif
}

bool UserNamespace::enter(pid_t pid) {
#ifdef __linux__
  std::string path = "/proc/" + std::to_string(pid) + "/ns/user";
  int namespace_fd = open(path.c_str(), O_RDONLY);

  if (namespace_fd < 0) {
    spdlog::error("Failed to open user namespace: {}", strerror(errno));
    return false;
  }

  if (setns(namespace_fd, CLONE_NEWUSER) < 0) {
    spdlog::error("Failed to enter user namespace: {}", strerror(errno));
    close(namespace_fd);
    return false;
  }

  close(namespace_fd);
  spdlog::info("User namespace entered successfully for PID: {}", pid);
  return true;
#else
  (void)pid;
  spdlog::warn("Entering user namespace not supported on this platform "
               "(requires Linux)");
  return false;
#endif
}

bool UserNamespace::setupUidMapping(uid_t host_uid, uid_t container_uid,
                                    int count) {
#ifdef __linux__
  std::string map_str = std::to_string(container_uid) + " " +
                        std::to_string(host_uid) + " " + std::to_string(count) +
                        "\n";
  std::string path = "/proc/self/uid_map";

  int fd = open(path.c_str(), O_WRONLY);
  if (fd < 0) {
    spdlog::error("Failed to open uid_map: {}", strerror(errno));
    return false;
  }

  if (write(fd, map_str.c_str(), map_str.length()) < 0) {
    spdlog::error("Failed to write uid_map: {}", strerror(errno));
    close(fd);
    return false;
  }

  close(fd);
  spdlog::info("UID mapping set: {} -> {} (count: {})", container_uid, host_uid,
               count);
  return true;
#else
  (void)host_uid;
  (void)container_uid;
  (void)count;
  return false;
#endif
}

bool UserNamespace::setupGidMapping(gid_t host_gid, gid_t container_gid,
                                    int count) {
#ifdef __linux__
  std::string map_str = std::to_string(container_gid) + " " +
                        std::to_string(host_gid) + " " + std::to_string(count) +
                        "\n";
  std::string path = "/proc/self/gid_map";

  int fd = open(path.c_str(), O_WRONLY);
  if (fd < 0) {
    spdlog::error("Failed to open gid_map: {}", strerror(errno));
    return false;
  }

  if (write(fd, map_str.c_str(), map_str.length()) < 0) {
    spdlog::error("Failed to write gid_map: {}", strerror(errno));
    close(fd);
    return false;
  }

  close(fd);
  spdlog::info("GID mapping set: {} -> {} (count: {})", container_gid, host_gid,
               count);
  return true;
#else
  (void)host_gid;
  (void)container_gid;
  (void)count;
  return false;
#endif
}

std::string UserNamespace::getType() const { return "USER"; }

int UserNamespace::getFlags() const { return CLONE_NEWUSER; }

} // namespace docker_rebuild::namespace_

// src/namespace/namespace_base.hpp
#pragma once

#include <string>
#include <sys/types.h>

namespace docker_rebuild::namespace_ {

enum class NamespaceType { PID, MOUNT, NETWORK, UTS, IPC, USER, CGROUP };

class NamespaceBase {
public:
  virtual ~NamespaceBase() = default;
  virtual bool create() = 0;
  virtual bool enter(pid_t pid) = 0;
  virtual std::string getType() const = 0;
  virtual int getFlags() const = 0;
};
} // namespace docker_rebuild::namespace_
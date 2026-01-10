#pragma once

#include "namespace_base.hpp"
#include <sys/types.h>
#include <sched.h>

// Linux namespace constants (not available on macOS)
#ifndef CLONE_NEWIPC
#define CLONE_NEWIPC 0x08000000
#endif

namespace docker_rebuild::namespace_ {
class IpcNamespace : public NamespaceBase {
public:
  IpcNamespace() = default;
  ~IpcNamespace() override = default;

  bool create() override;
  bool enter(pid_t pid) override;
  std::string getType() const override;
  int getFlags() const override;
};

} // namespace docker_rebuild::namespace_


#pragma once

#include "namespace_base.hpp"
#include <sys/types.h>
#include <sched.h>

// Linux namespace constants (not available on macOS)
#ifndef CLONE_NEWNET
#define CLONE_NEWNET 0x40000000
#endif

namespace docker_rebuild::namespace_ {
class NetworkNamespace : public NamespaceBase {
public:
  NetworkNamespace() = default;
  ~NetworkNamespace() override = default;

  bool create() override;
  bool enter(pid_t pid) override;
  std::string getType() const override;
  int getFlags() const override;
};

} // namespace docker_rebuild::namespace_


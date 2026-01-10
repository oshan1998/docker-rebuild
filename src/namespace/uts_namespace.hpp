#pragma once

#include "namespace_base.hpp"
#include <sys/types.h>
#include <sched.h>
#include <string>

// Linux namespace constants (not available on macOS)
#ifndef CLONE_NEWUTS
#define CLONE_NEWUTS 0x04000000
#endif

namespace docker_rebuild::namespace_ {
class UtsNamespace : public NamespaceBase {
public:
  UtsNamespace(const std::string& hostname = "");
  ~UtsNamespace() override = default;

  bool create() override;
  bool enter(pid_t pid) override;
  std::string getType() const override;
  int getFlags() const override;

  bool setHostname(const std::string& hostname);

private:
  std::string hostname_;
};

} // namespace docker_rebuild::namespace_


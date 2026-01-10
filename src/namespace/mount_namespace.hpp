#pragma once

#include "namespace_base.hpp"
#include <sys/types.h>
#include <sched.h>
#include <string>

// Linux namespace constants (not available on macOS)
#ifndef CLONE_NEWNS
#define CLONE_NEWNS 0x00020000
#endif

namespace docker_rebuild::namespace_ {
class MountNamespace : public NamespaceBase {
public:
  MountNamespace(const std::string& rootfs = "");
  ~MountNamespace() override = default;

  bool create() override;
  bool enter(pid_t pid) override;
  std::string getType() const override;
  int getFlags() const override;

  bool setupRootfs(const std::string& rootfs_path);
  bool makeRootPrivate();
  bool mountProc();
  bool mountSys();
  bool mountDev();

private:
  std::string rootfs_path_;
};

} // namespace docker_rebuild::namespace_


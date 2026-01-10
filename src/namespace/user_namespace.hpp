#pragma once

#include "namespace_base.hpp"
#include <sys/types.h>
#include <sched.h>

// Linux namespace constants (not available on macOS)
#ifndef CLONE_NEWUSER
#define CLONE_NEWUSER 0x10000000
#endif

namespace docker_rebuild::namespace_ {
class UserNamespace : public NamespaceBase {
public:
  UserNamespace(uid_t uid_map = 0, gid_t gid_map = 0);
  ~UserNamespace() override = default;

  bool create() override;
  bool enter(pid_t pid) override;
  std::string getType() const override;
  int getFlags() const override;

  bool setupUidMapping(uid_t host_uid, uid_t container_uid, int count);
  bool setupGidMapping(gid_t host_gid, gid_t container_gid, int count);

private:
  uid_t uid_map_;
  gid_t gid_map_;
};

} // namespace docker_rebuild::namespace_


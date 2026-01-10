#pragma once

#include "namespace_base.hpp"
#include "pid_namespace.hpp"
#include "mount_namespace.hpp"
#include "network_namespace.hpp"
#include "uts_namespace.hpp"
#include "ipc_namespace.hpp"
#include "user_namespace.hpp"
#include <memory>
#include <vector>
#include <string>

namespace docker_rebuild::namespace_ {

class NamespaceManager {
public:
  NamespaceManager();
  ~NamespaceManager() = default;

  // Configure which namespaces to create
  void enablePidNamespace();
  void enableMountNamespace(const std::string& rootfs = "");
  void enableNetworkNamespace();
  void enableUtsNamespace(const std::string& hostname = "");
  void enableIpcNamespace();
  void enableUserNamespace();

  // Get combined clone flags for all enabled namespaces
  int getCloneFlags() const;

  // Create all enabled namespaces
  bool createAll();

  // Get individual namespace instances
  PidNamespace* getPidNamespace() { return pid_ns_.get(); }
  MountNamespace* getMountNamespace() { return mount_ns_.get(); }
  NetworkNamespace* getNetworkNamespace() { return network_ns_.get(); }
  UtsNamespace* getUtsNamespace() { return uts_ns_.get(); }
  IpcNamespace* getIpcNamespace() { return ipc_ns_.get(); }
  UserNamespace* getUserNamespace() { return user_ns_.get(); }

private:
  std::unique_ptr<PidNamespace> pid_ns_;
  std::unique_ptr<MountNamespace> mount_ns_;
  std::unique_ptr<NetworkNamespace> network_ns_;
  std::unique_ptr<UtsNamespace> uts_ns_;
  std::unique_ptr<IpcNamespace> ipc_ns_;
  std::unique_ptr<UserNamespace> user_ns_;

  bool pid_enabled_{false};
  bool mount_enabled_{false};
  bool network_enabled_{false};
  bool uts_enabled_{false};
  bool ipc_enabled_{false};
  bool user_enabled_{false};
};

} // namespace docker_rebuild::namespace_


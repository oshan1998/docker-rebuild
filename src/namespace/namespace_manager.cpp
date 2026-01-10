#include "namespace_manager.hpp"
#include <spdlog/spdlog.h>

namespace docker_rebuild::namespace_ {

NamespaceManager::NamespaceManager() = default;

void NamespaceManager::enablePidNamespace() {
  if (!pid_ns_) {
    pid_ns_ = std::make_unique<PidNamespace>();
  }
  pid_enabled_ = true;
}

void NamespaceManager::enableMountNamespace(const std::string& rootfs) {
  if (!mount_ns_) {
    mount_ns_ = std::make_unique<MountNamespace>(rootfs);
  }
  mount_enabled_ = true;
}

void NamespaceManager::enableNetworkNamespace() {
  if (!network_ns_) {
    network_ns_ = std::make_unique<NetworkNamespace>();
  }
  network_enabled_ = true;
}

void NamespaceManager::enableUtsNamespace(const std::string& hostname) {
  if (!uts_ns_) {
    uts_ns_ = std::make_unique<UtsNamespace>(hostname);
  }
  uts_enabled_ = true;
}

void NamespaceManager::enableIpcNamespace() {
  if (!ipc_ns_) {
    ipc_ns_ = std::make_unique<IpcNamespace>();
  }
  ipc_enabled_ = true;
}

void NamespaceManager::enableUserNamespace() {
  if (!user_ns_) {
    user_ns_ = std::make_unique<UserNamespace>();
  }
  user_enabled_ = true;
}

int NamespaceManager::getCloneFlags() const {
  int flags = 0;

  if (pid_enabled_ && pid_ns_) {
    flags |= pid_ns_->getFlags();
  }
  if (mount_enabled_ && mount_ns_) {
    flags |= mount_ns_->getFlags();
  }
  if (network_enabled_ && network_ns_) {
    flags |= network_ns_->getFlags();
  }
  if (uts_enabled_ && uts_ns_) {
    flags |= uts_ns_->getFlags();
  }
  if (ipc_enabled_ && ipc_ns_) {
    flags |= ipc_ns_->getFlags();
  }
  if (user_enabled_ && user_ns_) {
    flags |= user_ns_->getFlags();
  }

  return flags;
}

bool NamespaceManager::createAll() {
  bool success = true;

  if (pid_enabled_ && pid_ns_) {
    if (!pid_ns_->create()) {
      spdlog::error("Failed to create PID namespace");
      success = false;
    }
  }

  if (mount_enabled_ && mount_ns_) {
    if (!mount_ns_->create()) {
      spdlog::error("Failed to create mount namespace");
      success = false;
    }
  }

  if (network_enabled_ && network_ns_) {
    if (!network_ns_->create()) {
      spdlog::error("Failed to create network namespace");
      success = false;
    }
  }

  if (uts_enabled_ && uts_ns_) {
    if (!uts_ns_->create()) {
      spdlog::error("Failed to create UTS namespace");
      success = false;
    }
  }

  if (ipc_enabled_ && ipc_ns_) {
    if (!ipc_ns_->create()) {
      spdlog::error("Failed to create IPC namespace");
      success = false;
    }
  }

  if (user_enabled_ && user_ns_) {
    if (!user_ns_->create()) {
      spdlog::error("Failed to create user namespace");
      success = false;
    }
  }

  if (success) {
    spdlog::info("All namespaces created successfully");
  }

  return success;
}

} // namespace docker_rebuild::namespace_


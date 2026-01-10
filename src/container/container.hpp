#pragma once

#include "../namespace/namespace_manager.hpp"
#include "../cgroup/cgroup_manager.hpp"
#include "../network/network_manager.hpp"
#include "../storage/container_storage.hpp"
#include <string>
#include <vector>
#include <functional>
#include <memory>

namespace docker_rebuild {

struct ContainerConfig {
  std::string container_id;
  std::string container_name;
  std::string command;
  std::vector<std::string> args;
  std::string rootfs_path;
  std::string hostname;
  std::string image;
  bool enable_pid{true};
  bool enable_mount{true};
  bool enable_network{true};
  bool enable_uts{true};
  bool enable_ipc{true};
  bool enable_user{false};
  int cpu_percent{-1};
  int64_t memory_mb{-1};
  int64_t memory_swap_mb{-1};
  bool detach{false};
};

class Container {
public:
  Container(const ContainerConfig& config);
  ~Container() = default;

  // Run the container
  int run();

  // Stop the container
  bool stop();

  // Setup root filesystem
  bool setupRootfs();

  // Execute command in container
  int executeCommand();

  // Get container ID
  std::string getId() const { return config_.container_id; }

private:
  ContainerConfig config_;
  namespace_::NamespaceManager namespace_manager_;
  std::unique_ptr<cgroup::CgroupManager> cgroup_manager_;
  std::unique_ptr<network::NetworkManager> network_manager_;
  std::unique_ptr<storage::ContainerStorage> storage_;
  pid_t container_pid_{0};

  // Child process function (runs inside container)
  static int childFunction(void* arg);
};

} // namespace docker_rebuild


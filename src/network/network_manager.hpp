#pragma once

#include <string>

namespace docker_rebuild::network {

struct NetworkConfig {
  std::string container_id;
  std::string bridge_name{"docker-rebuild0"};
  std::string container_ip;
  std::string gateway_ip{"172.17.0.1"};
  std::string subnet{"172.17.0.0/16"};
};

class NetworkManager {
public:
  NetworkManager();
  ~NetworkManager() = default;

  // Setup network for container
  bool setup(const NetworkConfig &config);

  // Create bridge if it doesn't exist
  bool createBridge(const std::string &bridge_name);

  // Create veth pair
  bool createVethPair(const std::string &veth_host,
                      const std::string &veth_container);

  // Move veth to container namespace
  bool moveVethToNamespace(const std::string &veth_name, pid_t pid);

  // Configure IP address
  bool configureIP(const std::string &interface, const std::string &ip,
                   const std::string &netmask);

  // Setup routing
  bool setupRouting(const std::string &interface, const std::string &gateway);

  // Cleanup network
  bool cleanup(const std::string &container_id);

private:
  bool executeCommand(const std::string &command);
  std::string getVethHostName(const std::string &container_id);
  std::string getVethContainerName(const std::string &container_id);
};

} // namespace docker_rebuild::network

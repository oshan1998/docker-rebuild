#include "network_manager.hpp"
#include <cstdlib>
#include <cstring>
#include <spdlog/spdlog.h>
#include <sys/stat.h>
#include <unistd.h>

namespace docker_rebuild::network {

NetworkManager::NetworkManager() = default;

bool NetworkManager::executeCommand(const std::string &command) {
#ifdef __linux__
  int result = system(command.c_str());
  return (result == 0);
#else
  (void)command;
  return false;
#endif
}

std::string NetworkManager::getVethHostName(const std::string &container_id) {
  return "veth" + container_id.substr(0, 8) + "h";
}

std::string
NetworkManager::getVethContainerName(const std::string &container_id) {
  return "veth" + container_id.substr(0, 8) + "c";
}

bool NetworkManager::createBridge(const std::string &bridge_name) {
#ifdef __linux__
  // Check if bridge already exists
  struct stat st;
  std::string bridge_path = "/sys/class/net/" + bridge_name;
  if (stat(bridge_path.c_str(), &st) == 0) {
    spdlog::info("Bridge {} already exists", bridge_name);
    return true;
  }

  // Create bridge using ip command
  std::string cmd = "ip link add name " + bridge_name + " type bridge";
  if (!executeCommand(cmd)) {
    spdlog::error("Failed to create bridge: {}", bridge_name);
    return false;
  }

  // Bring bridge up
  cmd = "ip link set " + bridge_name + " up";
  if (!executeCommand(cmd)) {
    spdlog::error("Failed to bring bridge up: {}", bridge_name);
    return false;
  }

  spdlog::info("Bridge {} created and brought up", bridge_name);
  return true;
#else
  (void)bridge_name;
  return false;
#endif
}

bool NetworkManager::createVethPair(const std::string &veth_host,
                                    const std::string &veth_container) {
#ifdef __linux__
  std::string cmd =
      "ip link add " + veth_host + " type veth peer name " + veth_container;
  if (!executeCommand(cmd)) {
    spdlog::error("Failed to create veth pair");
    return false;
  }

  spdlog::info("Veth pair created: {} <-> {}", veth_host, veth_container);
  return true;
#else
  (void)veth_host;
  (void)veth_container;
  return false;
#endif
}

bool NetworkManager::moveVethToNamespace(const std::string &veth_name,
                                         pid_t pid) {
#ifdef __linux__
  std::string ns_path = "/proc/" + std::to_string(pid) + "/ns/net";
  std::string cmd = "ip link set " + veth_name + " netns " + ns_path;
  if (!executeCommand(cmd)) {
    spdlog::error("Failed to move veth to namespace");
    return false;
  }

  spdlog::info("Veth {} moved to namespace of PID {}", veth_name, pid);
  return true;
#else
  (void)veth_name;
  (void)pid;
  return false;
#endif
}

bool NetworkManager::configureIP(const std::string &interface,
                                 const std::string &ip,
                                 const std::string &netmask) {
#ifdef __linux__
  std::string cmd = "ip addr add " + ip + "/" + netmask + " dev " + interface;
  if (!executeCommand(cmd)) {
    spdlog::error("Failed to configure IP for {}", interface);
    return false;
  }

  cmd = "ip link set " + interface + " up";
  if (!executeCommand(cmd)) {
    spdlog::error("Failed to bring interface up: {}", interface);
    return false;
  }

  spdlog::info("IP {} configured on {}", ip, interface);
  return true;
#else
  (void)interface;
  (void)ip;
  (void)netmask;
  return false;
#endif
}

bool NetworkManager::setupRouting(const std::string &interface,
                                  const std::string &gateway) {
#ifdef __linux__
  std::string cmd = "ip route add default via " + gateway + " dev " + interface;
  if (!executeCommand(cmd)) {
    spdlog::error("Failed to setup routing");
    return false;
  }

  spdlog::info("Default route via {} configured", gateway);
  return true;
#else
  (void)interface;
  (void)gateway;
  return false;
#endif
}

bool NetworkManager::setup(const NetworkConfig &config) {
#ifdef __linux__
  // Create bridge if needed
  if (!createBridge(config.bridge_name)) {
    return false;
  }

  // Create veth pair
  std::string veth_host = getVethHostName(config.container_id);
  std::string veth_container = getVethContainerName(config.container_id);

  if (!createVethPair(veth_host, veth_container)) {
    return false;
  }

  // Attach host veth to bridge
  std::string cmd =
      "ip link set " + veth_host + " master " + config.bridge_name;
  if (!executeCommand(cmd)) {
    spdlog::error("Failed to attach veth to bridge");
    return false;
  }

  // Bring host veth up
  cmd = "ip link set " + veth_host + " up";
  if (!executeCommand(cmd)) {
    spdlog::error("Failed to bring host veth up");
    return false;
  }

  spdlog::info("Network setup completed for container: {}",
               config.container_id);
  return true;
#else
  (void)config;
  spdlog::warn("Network setup not supported on this platform");
  return false;
#endif
}

bool NetworkManager::cleanup(const std::string &container_id) {
#ifdef __linux__
  std::string veth_host = getVethHostName(container_id);
  std::string cmd = "ip link delete " + veth_host;
  executeCommand(cmd); // Ignore errors, might already be deleted

  spdlog::info("Network cleaned up for container: {}", container_id);
  return true;
#else
  (void)container_id;
  return false;
#endif
}

} // namespace docker_rebuild::network

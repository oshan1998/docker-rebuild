#pragma once

#include <string>
#include <vector>
#include <map>
#include <ctime>

namespace docker_rebuild::storage {

enum class ContainerStatus {
  CREATED,
  RUNNING,
  STOPPED,
  EXITED
};

struct ContainerMetadata {
  std::string id;
  std::string name;
  std::string image;
  std::string command;
  std::vector<std::string> args;
  ContainerStatus status{ContainerStatus::CREATED};
  pid_t pid{0};
  std::time_t created_at{0};
  std::time_t started_at{0};
  std::time_t stopped_at{0};
  int exit_code{0};
};

class ContainerStorage {
public:
  ContainerStorage();
  ~ContainerStorage() = default;

  // Save container metadata
  bool save(const ContainerMetadata& metadata);

  // Load container metadata
  ContainerMetadata load(const std::string& container_id);

  // List all containers
  std::vector<ContainerMetadata> list();

  // Remove container metadata
  bool remove(const std::string& container_id);

  // Update container status
  bool updateStatus(const std::string& container_id, ContainerStatus status);

  // Update container PID
  bool updatePid(const std::string& container_id, pid_t pid);

  // Generate unique container ID
  std::string generateId();

private:
  std::string storage_dir_;
  std::map<std::string, ContainerMetadata> containers_;

  std::string getContainerPath(const std::string& container_id);
  bool loadAllContainers();
  bool saveContainerMetadata(const ContainerMetadata& metadata);
};

} // namespace docker_rebuild::storage


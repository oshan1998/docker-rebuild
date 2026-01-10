#include "container_storage.hpp"
#include <spdlog/spdlog.h>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <random>
#include <ctime>
#include <iomanip>

namespace docker_rebuild::storage {

ContainerStorage::ContainerStorage() {
  // Set storage directory
  const char* home = std::getenv("HOME");
  if (home) {
    storage_dir_ = std::string(home) + "/.docker-rebuild/containers";
  } else {
    storage_dir_ = "/tmp/docker-rebuild/containers";
  }

  // Create storage directory if it doesn't exist
  std::error_code ec;
  std::filesystem::create_directories(storage_dir_, ec);

  // Load existing containers
  loadAllContainers();
}

std::string ContainerStorage::generateId() {
  std::random_device rd;
  std::mt19937 gen(rd());
  std::uniform_int_distribution<> dis(0, 15);

  std::stringstream ss;
  for (int i = 0; i < 12; i++) {
    ss << std::hex << dis(gen);
  }
  return ss.str();
}

std::string ContainerStorage::getContainerPath(const std::string& container_id) {
  return storage_dir_ + "/" + container_id;
}

bool ContainerStorage::loadAllContainers() {
  // TODO: Implement loading from filesystem
  // For now, containers are kept in memory
  return true;
}

bool ContainerStorage::saveContainerMetadata(const ContainerMetadata& metadata) {
  std::string container_path = getContainerPath(metadata.id);
  std::error_code ec;
  std::filesystem::create_directories(container_path, ec);

  // TODO: Implement JSON serialization
  // For now, just store in memory
  containers_[metadata.id] = metadata;
  return true;
}

bool ContainerStorage::save(const ContainerMetadata& metadata) {
  return saveContainerMetadata(metadata);
}

ContainerMetadata ContainerStorage::load(const std::string& container_id) {
  if (containers_.find(container_id) != containers_.end()) {
    return containers_[container_id];
  }
  return ContainerMetadata{};
}

std::vector<ContainerMetadata> ContainerStorage::list() {
  std::vector<ContainerMetadata> result;
  for (const auto& [id, metadata] : containers_) {
    result.push_back(metadata);
  }
  return result;
}

bool ContainerStorage::remove(const std::string& container_id) {
  std::string container_path = getContainerPath(container_id);
  std::error_code ec;
  std::filesystem::remove_all(container_path, ec);
  if (ec) {
    spdlog::error("Failed to remove container directory: {}", ec.message());
    return false;
  }

  containers_.erase(container_id);
  spdlog::info("Container {} removed", container_id);
  return true;
}

bool ContainerStorage::updateStatus(const std::string& container_id, ContainerStatus status) {
  if (containers_.find(container_id) != containers_.end()) {
    containers_[container_id].status = status;
    if (status == ContainerStatus::RUNNING) {
      containers_[container_id].started_at = std::time(nullptr);
    } else if (status == ContainerStatus::STOPPED || status == ContainerStatus::EXITED) {
      containers_[container_id].stopped_at = std::time(nullptr);
    }
    saveContainerMetadata(containers_[container_id]);
    return true;
  }
  return false;
}

bool ContainerStorage::updatePid(const std::string& container_id, pid_t pid) {
  if (containers_.find(container_id) != containers_.end()) {
    containers_[container_id].pid = pid;
    saveContainerMetadata(containers_[container_id]);
    return true;
  }
  return false;
}

} // namespace docker_rebuild::storage


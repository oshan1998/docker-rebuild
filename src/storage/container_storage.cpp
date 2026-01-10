#include "container_storage.hpp"
#include <spdlog/spdlog.h>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <random>
#include <ctime>
#include <iomanip>
#include <chrono>
#include <signal.h>
#include <unistd.h>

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
  // Scan filesystem for existing containers
  // This allows containers created in previous sessions to be discovered
  if (!std::filesystem::exists(storage_dir_)) {
    return true; // Directory doesn't exist yet, nothing to load
  }

  try {
    // Iterate through container directories
    for (const auto& container_entry : std::filesystem::directory_iterator(storage_dir_)) {
      if (!container_entry.is_directory()) {
        continue;
      }

      std::string container_id = container_entry.path().filename().string();
      
      // If not already in map, try to load metadata
      if (containers_.find(container_id) == containers_.end()) {
        // Try to read metadata file if it exists
        std::string metadata_file = container_entry.path().string() + "/metadata.json";
        
        // For now, create basic metadata from directory
        // TODO: Implement JSON parsing when metadata.json exists
        ContainerMetadata metadata;
        metadata.id = container_id;
        metadata.name = container_id; // Default name
        metadata.status = ContainerStatus::EXITED; // Assume exited if we don't know
        
        // Try to get creation time from directory
        try {
          auto ftime = std::filesystem::last_write_time(container_entry.path());
          metadata.created_at = std::chrono::duration_cast<std::chrono::seconds>(
              ftime.time_since_epoch()).count();
        } catch (...) {
          metadata.created_at = std::time(nullptr);
        }
        
        // Try to read PID from /proc if container is still running
        // This is a simple check - in production, you'd want more robust tracking
        std::string pid_file = container_entry.path().string() + "/pid";
        std::ifstream pid_stream(pid_file);
        if (pid_stream.is_open()) {
          pid_t pid;
          if (pid_stream >> pid) {
            // Check if process is still running
            if (kill(pid, 0) == 0) {
              metadata.pid = pid;
              metadata.status = ContainerStatus::RUNNING;
            } else {
              metadata.status = ContainerStatus::EXITED;
            }
          }
          pid_stream.close();
        }
        
        containers_[container_id] = metadata;
        spdlog::debug("Discovered existing container: {} (status: {})", 
                     container_id, 
                     metadata.status == ContainerStatus::RUNNING ? "Running" : "Exited");
      }
    }
  } catch (const std::filesystem::filesystem_error& e) {
    spdlog::warn("Error scanning containers directory: {}", e.what());
    return false;
  }

  return true;
}

bool ContainerStorage::saveContainerMetadata(const ContainerMetadata& metadata) {
  std::string container_path = getContainerPath(metadata.id);
  std::error_code ec;
  std::filesystem::create_directories(container_path, ec);

  // Store in memory
  containers_[metadata.id] = metadata;
  
  // Save PID to file for persistence
  if (metadata.pid > 0) {
    std::string pid_file = container_path + "/pid";
    std::ofstream pid_stream(pid_file);
    if (pid_stream.is_open()) {
      pid_stream << metadata.pid;
      pid_stream.close();
    }
  }
  
  // TODO: Implement JSON serialization for full metadata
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


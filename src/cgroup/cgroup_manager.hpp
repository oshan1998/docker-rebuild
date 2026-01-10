#pragma once

#include <memory>
#include <string>

namespace docker_rebuild::cgroup {

struct CgroupConfig {
  std::string container_id;
  int cpu_percent{-1};        // CPU limit as percentage (0-100)
  int64_t memory_mb{-1};      // Memory limit in MB
  int64_t memory_swap_mb{-1}; // Swap limit in MB
};

class CgroupManager {
public:
  CgroupManager();
  ~CgroupManager();

  // Create cgroup for container
  bool create(const CgroupConfig &config);

  // Add process to cgroup
  bool addProcess(pid_t pid, const std::string &container_id);

  // Set CPU limit
  bool setCpuLimit(const std::string &container_id, int cpu_percent);

  // Set memory limit
  bool setMemoryLimit(const std::string &container_id, int64_t memory_mb);

  // Set swap limit
  bool setSwapLimit(const std::string &container_id, int64_t swap_mb);

  // Remove cgroup
  bool remove(const std::string &container_id);

  // Check if cgroup v2 is available
  static bool isCgroupV2Available();

private:
  std::string getCgroupPath(const std::string &container_id);
  bool writeCgroupFile(const std::string &path, const std::string &content);
  std::string cgroup_root_;
};

} // namespace docker_rebuild::cgroup

#pragma once

#include <string>
#include <vector>

namespace docker_rebuild::cli {

enum class CommandType {
  RUN,
  PS,
  STOP,
  RM,
  IMAGES,
  PULL,
  RMI,
  HELP,
  UNKNOWN
};

struct ParsedCommand {
  CommandType type{CommandType::UNKNOWN};
  std::string container_id;
  std::string container_name;
  std::string image;
  std::string command;
  std::vector<std::string> args;
  std::string rootfs_path;
  std::string hostname;
  bool enable_pid{true};
  bool enable_mount{true};
  bool enable_network{true};
  bool enable_uts{true};
  bool enable_ipc{true};
  bool enable_user{false};
  int cpu_percent{-1};
  int64_t memory_mb{-1};
  bool detach{false};
  bool help{false};
};

ParsedCommand parseCommand(int argc, char* argv[]);
void printUsage(const char* program_name);
void printHelp(const char* program_name);

} // namespace docker_rebuild::cli


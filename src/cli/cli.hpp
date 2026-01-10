#pragma once

#include "../container/container.hpp"
#include <string>
#include <vector>

namespace docker_rebuild::cli {

struct ParsedArgs {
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
  bool help{false};
};

ParsedArgs parseArguments(int argc, char* argv[]);
void printUsage(const char* program_name);

} // namespace docker_rebuild::cli


#include "../src/cli/cli_extended.hpp"
#include "../src/container/container.hpp"
#include "../src/image/image_manager.hpp"
#include "../src/storage/container_storage.hpp"
#include <cerrno>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <signal.h>
#include <spdlog/spdlog.h>

int main(int argc, char *argv[]) {
  spdlog::info("Docker Rebuild - Container Runtime");

  // Parse command
  auto parsed = docker_rebuild::cli::parseCommand(argc, argv);

  if (parsed.help) {
    docker_rebuild::cli::printHelp(argv[0]);
    return 0;
  }

  // Handle different commands
  switch (parsed.type) {
  case docker_rebuild::cli::CommandType::RUN: {
    // Generate container ID if not provided
    docker_rebuild::storage::ContainerStorage storage;
    std::string container_id = parsed.container_id.empty()
                                   ? storage.generateId()
                                   : parsed.container_id;

    // Get image path if image specified
    std::string rootfs = parsed.rootfs_path;
    if (!parsed.image.empty()) {
      docker_rebuild::image::ImageManager img_mgr;
      // Parse image name and tag (format: name:tag or just name)
      size_t colon_pos = parsed.image.find(':');
      std::string image_name = parsed.image;
      std::string image_tag = "latest";
      if (colon_pos != std::string::npos) {
        image_name = parsed.image.substr(0, colon_pos);
        image_tag = parsed.image.substr(colon_pos + 1);
      }

      rootfs = img_mgr.getImagePath(image_name, image_tag);
      if (rootfs.empty()) {
        spdlog::error("Image not found: {}:{}", image_name, image_tag);
        spdlog::info("Try running: {} pull {}:{}", argv[0], image_name,
                     image_tag);
        return 1;
      }
    }

    // Create container configuration
    docker_rebuild::ContainerConfig config;
    config.container_id = container_id;
    config.container_name =
        parsed.container_name.empty() ? container_id : parsed.container_name;
    config.command = parsed.command;
    config.args = parsed.args;
    config.rootfs_path = rootfs;
    config.hostname = parsed.hostname;
    config.image = parsed.image;
    config.enable_pid = parsed.enable_pid;
    config.enable_mount = parsed.enable_mount;
    config.enable_network = parsed.enable_network;
    config.enable_uts = parsed.enable_uts;
    config.enable_ipc = parsed.enable_ipc;
    config.enable_user = parsed.enable_user;
    config.cpu_percent = parsed.cpu_percent;
    config.memory_mb = parsed.memory_mb;
    config.detach = parsed.detach;

    // Create and run container
    docker_rebuild::Container container(config);
    int exit_code = container.run();

    if (parsed.detach && exit_code == 0) {
      std::cout << "Container " << container_id
                << " started in detached mode\n";
    }

    return exit_code;
  }

  case docker_rebuild::cli::CommandType::PS: {
    docker_rebuild::storage::ContainerStorage storage;
    auto containers = storage.list();

    std::cout << std::left << std::setw(12) << "CONTAINER ID" << std::setw(20)
              << "NAME" << std::setw(15) << "STATUS" << std::setw(10) << "PID"
              << "COMMAND\n";
    std::cout << std::string(80, '-') << "\n";

    for (const auto &c : containers) {
      std::string status_str;
      switch (c.status) {
      case docker_rebuild::storage::ContainerStatus::CREATED:
        status_str = "Created";
        break;
      case docker_rebuild::storage::ContainerStatus::RUNNING:
        status_str = "Running";
        break;
      case docker_rebuild::storage::ContainerStatus::STOPPED:
        status_str = "Stopped";
        break;
      case docker_rebuild::storage::ContainerStatus::EXITED:
        status_str = "Exited";
        break;
      }

      std::cout << std::left << std::setw(12) << c.id.substr(0, 12)
                << std::setw(20) << (c.name.empty() ? "-" : c.name)
                << std::setw(15) << status_str << std::setw(10)
                << (c.pid > 0 ? std::to_string(c.pid) : "-") << c.command
                << "\n";
    }
    return 0;
  }

  case docker_rebuild::cli::CommandType::STOP: {
    docker_rebuild::storage::ContainerStorage storage;
    auto metadata = storage.load(parsed.container_id);
    if (metadata.id.empty()) {
      spdlog::error("Container not found: {}", parsed.container_id);
      return 1;
    }

    if (metadata.pid > 0) {
      if (kill(metadata.pid, SIGTERM) < 0) {
        spdlog::error("Failed to stop container: {}", strerror(errno));
        return 1;
      }
      storage.updateStatus(parsed.container_id,
                           docker_rebuild::storage::ContainerStatus::STOPPED);
      spdlog::info("Container {} stopped", parsed.container_id);
    } else {
      spdlog::warn("Container {} is not running", parsed.container_id);
    }
    return 0;
  }

  case docker_rebuild::cli::CommandType::RM: {
    docker_rebuild::storage::ContainerStorage storage;
    if (!storage.remove(parsed.container_id)) {
      spdlog::error("Failed to remove container: {}", parsed.container_id);
      return 1;
    }
    spdlog::info("Container {} removed", parsed.container_id);
    return 0;
  }

  case docker_rebuild::cli::CommandType::IMAGES: {
    docker_rebuild::image::ImageManager img_mgr;
    auto images = img_mgr.list();

    std::cout << std::left << std::setw(20) << "IMAGE" << std::setw(15) << "TAG"
              << std::setw(12) << "IMAGE ID"
              << "SIZE\n";
    std::cout << std::string(70, '-') << "\n";

    for (const auto &img : images) {
      std::cout << std::left << std::setw(20) << img.name << std::setw(15)
                << img.tag << std::setw(12) << img.id.substr(0, 12)
                << std::to_string(img.size / 1024 / 1024) << " MB\n";
    }
    return 0;
  }

  case docker_rebuild::cli::CommandType::PULL: {
    docker_rebuild::image::ImageManager img_mgr;
    size_t colon_pos = parsed.image.find(':');
    std::string name = parsed.image;
    std::string tag = "latest";
    if (colon_pos != std::string::npos) {
      name = parsed.image.substr(0, colon_pos);
      tag = parsed.image.substr(colon_pos + 1);
    }

    if (!img_mgr.pull(name, tag)) {
      spdlog::error("Failed to pull image: {}", parsed.image);
      return 1;
    }
    spdlog::info("Image {}:{} pulled successfully", name, tag);
    return 0;
  }

  case docker_rebuild::cli::CommandType::RMI: {
    docker_rebuild::image::ImageManager img_mgr;
    size_t colon_pos = parsed.image.find(':');
    std::string name = parsed.image;
    std::string tag = "latest";
    if (colon_pos != std::string::npos) {
      name = parsed.image.substr(0, colon_pos);
      tag = parsed.image.substr(colon_pos + 1);
    }

    if (!img_mgr.remove(name, tag)) {
      spdlog::error("Failed to remove image: {}", parsed.image);
      return 1;
    }
    spdlog::info("Image {}:{} removed", name, tag);
    return 0;
  }

  case docker_rebuild::cli::CommandType::HELP:
    docker_rebuild::cli::printHelp(argv[0]);
    return 0;

  default:
    spdlog::error("Unknown command");
    docker_rebuild::cli::printUsage(argv[0]);
    return 1;
  }
}

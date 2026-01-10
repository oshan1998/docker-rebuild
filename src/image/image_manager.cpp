#include "image_manager.hpp"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <random>
#include <spdlog/spdlog.h>
#include <sstream>

namespace docker_rebuild::image {

ImageManager::ImageManager() {
  // Set images directory
  const char *home = std::getenv("HOME");
  if (home) {
    images_dir_ = std::string(home) + "/.docker-rebuild/images";
  } else {
    images_dir_ = "/tmp/docker-rebuild/images";
  }

  // Create images directory if it doesn't exist
  std::error_code ec;
  std::filesystem::create_directories(images_dir_, ec);

  // Load existing image metadata
  loadImageMetadata();
}

std::string ImageManager::getImageKey(const std::string &image_name,
                                      const std::string &tag) {
  return image_name + ":" + tag;
}

std::string ImageManager::generateImageId() {
  std::random_device rd;
  std::mt19937 gen(rd());
  std::uniform_int_distribution<> dis(0, 15);

  std::stringstream ss;
  for (int i = 0; i < 12; i++) {
    ss << std::hex << dis(gen);
  }
  return ss.str();
}

bool ImageManager::loadImageMetadata() {
  // Scan filesystem for existing images
  // This allows images created in previous sessions or manually to be
  // discovered
  if (!std::filesystem::exists(images_dir_)) {
    return true; // Directory doesn't exist yet, nothing to load
  }

  try {
    // Iterate through image directories (e.g., ubuntu, alpine, etc.)
    for (const auto &image_entry :
         std::filesystem::directory_iterator(images_dir_)) {
      if (!image_entry.is_directory()) {
        continue;
      }

      std::string image_name = image_entry.path().filename().string();

      // Skip metadata.json if it exists as a file
      if (image_name == "metadata.json") {
        continue;
      }

      // Check for tags (subdirectories like "latest", "20.04", etc.)
      for (const auto &tag_entry :
           std::filesystem::directory_iterator(image_entry.path())) {
        if (!tag_entry.is_directory()) {
          continue;
        }

        std::string tag = tag_entry.path().filename().string();
        std::string key = getImageKey(image_name, tag);

        // If not already in map, add it
        if (images_.find(key) == images_.end()) {
          ImageInfo info;
          info.name = image_name;
          info.tag = tag;
          info.id = generateImageId(); // Generate ID (could be improved to read
                                       // from file)
          info.path = tag_entry.path().string();

          // Calculate directory size
          int64_t size = 0;
          try {
            for (const auto &file :
                 std::filesystem::recursive_directory_iterator(
                     tag_entry.path())) {
              if (file.is_regular_file()) {
                size += std::filesystem::file_size(file.path());
              }
            }
          } catch (...) {
            // Ignore errors calculating size
          }
          info.size = size;

          images_[key] = info;
          spdlog::debug("Discovered existing image: {}:{} at {}", image_name,
                        tag, info.path);
        }
      }
    }
  } catch (const std::filesystem::filesystem_error &e) {
    spdlog::warn("Error scanning images directory: {}", e.what());
    return false;
  }

  return true;
}

bool ImageManager::saveImageMetadata() {
  std::string metadata_file = images_dir_ + "/metadata.json";
  // TODO: Implement JSON serialization
  return true;
}

bool ImageManager::pull(const std::string &image_name, const std::string &tag) {
  std::string key = getImageKey(image_name, tag);

  if (exists(image_name, tag)) {
    spdlog::info("Image {}:{} already exists", image_name, tag);
    return true;
  }

  // Create image directory
  std::string image_path = images_dir_ + "/" + image_name + "/" + tag;
  std::error_code ec;
  std::filesystem::create_directories(image_path, ec);
  if (ec) {
    spdlog::error("Failed to create image directory: {}", ec.message());
    return false;
  }

  // For now, just create a placeholder
  // In a real implementation, this would:
  // 1. Connect to Docker registry
  // 2. Download image layers
  // 3. Extract and store them

  ImageInfo info;
  info.name = image_name;
  info.tag = tag;
  info.id = generateImageId();
  info.path = image_path;
  info.size = 0;

  images_[key] = info;
  saveImageMetadata();

  spdlog::info("Image {}:{} pulled (placeholder)", image_name, tag);
  return true;
}

std::vector<ImageInfo> ImageManager::list() {
  std::vector<ImageInfo> result;
  for (const auto &[key, info] : images_) {
    result.push_back(info);
  }
  return result;
}

ImageInfo ImageManager::getImage(const std::string &image_name,
                                 const std::string &tag) {
  std::string key = getImageKey(image_name, tag);
  if (images_.find(key) != images_.end()) {
    return images_[key];
  }
  return ImageInfo{};
}

bool ImageManager::remove(const std::string &image_name,
                          const std::string &tag) {
  std::string key = getImageKey(image_name, tag);
  if (images_.find(key) == images_.end()) {
    spdlog::warn("Image {}:{} not found", image_name, tag);
    return false;
  }

  std::string image_path = images_[key].path;
  std::error_code ec;
  std::filesystem::remove_all(image_path, ec);
  if (ec) {
    spdlog::error("Failed to remove image directory: {}", ec.message());
    return false;
  }

  images_.erase(key);
  saveImageMetadata();

  spdlog::info("Image {}:{} removed", image_name, tag);
  return true;
}

std::string ImageManager::getImagePath(const std::string &image_name,
                                       const std::string &tag) {
  ImageInfo info = getImage(image_name, tag);
  if (!info.path.empty()) {
    return info.path + "/rootfs";
  }
  return "";
}

bool ImageManager::exists(const std::string &image_name,
                          const std::string &tag) {
  std::string key = getImageKey(image_name, tag);
  return images_.find(key) != images_.end();
}

} // namespace docker_rebuild::image

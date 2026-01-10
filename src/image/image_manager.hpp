#pragma once

#include <map>
#include <string>
#include <vector>

namespace docker_rebuild::image {

struct ImageInfo {
  std::string name;
  std::string tag;
  std::string id;
  std::string path;
  int64_t size{0};
};

class ImageManager {
public:
  ImageManager();
  ~ImageManager() = default;

  // Pull image (placeholder - would need to implement registry client)
  bool pull(const std::string &image_name, const std::string &tag = "latest");

  // List all images
  std::vector<ImageInfo> list();

  // Get image info
  ImageInfo getImage(const std::string &image_name,
                     const std::string &tag = "latest");

  // Remove image
  bool remove(const std::string &image_name, const std::string &tag = "latest");

  // Get image path
  std::string getImagePath(const std::string &image_name,
                           const std::string &tag = "latest");

  // Check if image exists
  bool exists(const std::string &image_name, const std::string &tag = "latest");

private:
  std::string images_dir_;
  std::map<std::string, ImageInfo> images_;

  std::string getImageKey(const std::string &image_name,
                          const std::string &tag);
  bool loadImageMetadata();
  bool saveImageMetadata();
  std::string generateImageId();
};

} // namespace docker_rebuild::image

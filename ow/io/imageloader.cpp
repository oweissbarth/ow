#include "imageloader.h"

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

namespace ow::io::ImageLoader {
cg::Image<cg::PixelF32> load(const std::string& path) {
  int width;
  int height;
  int channels;

  float* data = stbi_loadf(path.c_str(), &width, &height, &channels, 0);

  if (channels != 3) {
    stbi_image_free(data);
    throw std::runtime_error("unsupported number of channels");
  }
  const auto pixelData =
      std::span(reinterpret_cast<cg::PixelF32*>(data), width * height);
  cg::Image<cg::PixelF32> image{width, height, pixelData};
  stbi_image_free(data);
  return image;
}
}  // namespace ow::io::ImageLoader
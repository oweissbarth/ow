#pragma once

#include "ow/math/vec3.h"

#include <algorithm>
#include <cassert>
#include <fstream>
#include <mutex>
#include <shared_mutex>
#include <span>
#include <string>
#include <vector>

namespace ow::cg {

struct PixelU8 {
  uint8_t r;
  uint8_t g;
  uint8_t b;
};

struct PixelF32 {
  float r;
  float g;
  float b;
};

struct PixelU8A {
  uint8_t r;
  uint8_t g;
  uint8_t b;
  uint8_t a;
};

template <typename PixelFormat = PixelF32>
class Image {
 public:
  Image(int width, int height) : m_width(width), m_height(height) {
    m_pixels.resize(m_width * m_height);
  }

  Image(int width, int height, const std::span<PixelFormat>& pixels)
      : m_width(width), m_height(height) {
    m_pixels.reserve(m_width * m_height);
    m_pixels.assign(pixels.begin(), pixels.end());
  }

  Image(const Image& other) : m_width(other.m_width), m_height(other.m_height) {
    std::shared_lock lock(other.m_lock);
    m_pixels = other.m_pixels;
  }
  Image(Image&& other) noexcept
      : m_width(other.m_width), m_height(other.m_height) {
    std::unique_lock lock(other.m_lock);
    m_pixels = std::move(other.m_pixels);
  }

  [[nodiscard]] bool savePPM(const std::string& path) const {
    std::ofstream file;
    file.open(path);
    if (!file.is_open()) {
      return false;
    }

    file << "P3\n" << m_width << " " << m_height << "\n255\n";

    for (int i = m_height - 1; i >= 0; --i) {
      for (int j = 0; j < m_width; ++j) {
        PixelFormat p = get(j, i);
        int ir = static_cast<int>(256 * std::clamp(p.r, 0.0F, 0.999F));
        int ig = static_cast<int>(256 * std::clamp(p.g, 0.0F, 0.999F));
        int ib = static_cast<int>(256 * std::clamp(p.b, 0.0F, 0.999F));
        assert(0 <= ir && ir <= 256);
        assert(0 <= ig && ig <= 256);
        assert(0 <= ib && ib <= 256);
        file << ir << " " << ig << " " << ib << "\n";
      }
    }
    file.close();
    return true;
  }

  [[nodiscard]] PixelFormat get(int x, int y) const {
    std::shared_lock lock(m_lock);
    int offset = (y * m_width) + x;
    return m_pixels[offset];
  }

  void set(int x, int y, PixelFormat pixel) {
    std::unique_lock lock(m_lock);
    int offset = (y * m_width) + x;
    m_pixels[offset] = pixel;
  }

  [[nodiscard]] int get_width() const { return m_width; }
  [[nodiscard]] int get_height() const { return m_height; }

  [[nodiscard]] const PixelFormat* data() const { return m_pixels.data(); }

 private:
  const int m_width;
  const int m_height;
  std::vector<PixelFormat> m_pixels;

  mutable std::shared_mutex m_lock;
};

}  // namespace ow::cg
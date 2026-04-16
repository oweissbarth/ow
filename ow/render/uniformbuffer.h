#pragma once

#include <cstddef>
#include <cstdint>

namespace ow::render {
struct UniformBuffer {
  uint32_t buffer_ref;
  size_t size;
  size_t binding_point;
};

}  // namespace ow::render
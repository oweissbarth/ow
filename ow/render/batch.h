#pragma once

#include "ow/cg/mesh.h"
#include "ow/math/mat4.h"

namespace ow::render {
struct Batch {
  cg::Mesh mesh;
  uint32_t shader_ref;
  uint32_t vao_ref;
  math::Mat4f modelMatrix;
};
}  // namespace ow::render
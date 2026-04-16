#pragma once

#include "mesh.h"
#include "ow/math/mat4.h"

#include <memory>
#include <string>
#include <vector>

namespace ow::cg {

struct Object {
  std::string name;
  std::vector<std::shared_ptr<Mesh>> meshes;
  math::Mat4f transform;
};

}  // namespace ow::cg
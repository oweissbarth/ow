#pragma once

#include "ow/math/mat4.h"
#include "ow/math/vec4.h"

namespace ow::render {

struct FrameData {
  math::Mat4f viewMatrix;
  math::Mat4f projectionMatrix;
  math::Vec4f cameraPosition;
  math::Vec4f params;  // x: exposure, yzw: unused
};

class RenderPass {
 public:
  virtual bool execute(const FrameData& frameData) = 0;
};

}  // namespace ow::render
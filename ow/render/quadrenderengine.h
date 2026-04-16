#pragma once

#include "ow/cg/image.h"
#include "ow/render/renderengine.h"
#include "ow/render/renderingbackend.h"

#include <sys/types.h>
#include <memory>
#include <optional>
#include <vector>

namespace ow::render {

class QuadRenderEngine : public RenderEngine {
 public:
  explicit QuadRenderEngine(const RenderBackend& backend);
  bool init() override;
  bool register_object(const cg::Object& object) override;
  bool prepare_render() override;
  bool render(const math::Mat4f& viewMatrix,
              const math::Mat4f& projectionMatrix,
              const math::Vec3f& cameraPosition,
              int width,
              int height) override;
  bool shutdown() override;

  bool set_image(const cg::Image& image);

 private:
  Batch m_batch;
  Texture m_texture;
};
}  // namespace ow::render
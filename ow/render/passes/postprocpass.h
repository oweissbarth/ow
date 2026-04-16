#pragma once

#include "ow/render/batch.h"
#include "ow/render/framebuffer.hpp"
#include "ow/render/passes/renderpass.h"
#include "ow/render/renderingbackend.h"
#include "ow/render/texture.hpp"

namespace ow::render {

class PostProcPass : public RenderPass {
 public:
  PostProcPass(const RenderBackend& backend,
               const Framebuffer& inputFramebuffer);
  bool execute(const FrameData& frameData) override;

 private:
  const RenderBackend& m_backend;
  Batch m_batch;
  const Framebuffer& m_input_framebuffer;
};

}  // namespace ow::render
#pragma once

#include "ow/render/batch.h"
#include "ow/render/passes/renderpass.h"
#include "ow/render/renderingbackend.h"

namespace ow::render {

class ForwardPass : public RenderPass {
 public:
  ForwardPass(const ow::render::RenderBackend& backend,
              const std::vector<ow::render::Batch>& batches);
  bool execute(const FrameData& frameData) override;

 private:
  const RenderBackend& m_backend;
  const std::vector<Batch>& m_batches;
  UniformBuffer m_object_uniform_buffer;
};

}  // namespace ow::render
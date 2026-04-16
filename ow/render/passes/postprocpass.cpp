#include "ow/render/passes/postprocpass.h"

#include "ow/math/mat4.h"
#include "ow/render/framebuffer.hpp"
#include "ow/render/texture.hpp"
#include "spdlog/spdlog.h"

#include <span>

namespace ow::render {

struct PostProcData {
  math::Vec4f params;  // exposure, unused, unused, unused
};

PostProcPass::PostProcPass(const ow::render::RenderBackend& backend,
                           const Framebuffer& inputFramebuffer)
    : m_backend(backend),
      m_input_framebuffer(inputFramebuffer),
      m_batch(Batch{}) {
  auto quad = cg::Mesh::create_quad();
  m_batch.mesh = quad;
  if (!backend.buffer_geometry(m_batch)) {
    spdlog::error("Failed to buffer geometry");
    return;
  }

  auto shader = Shader::from_files({"res/shaders/postproc.vert"},
                                   {"res/shaders/postproc.frag"});

  if (!backend.prepare_shader(shader, m_batch)) {
    spdlog::error("Failed to prepare shader");
    return;
  }
}

bool PostProcPass::execute(const FrameData& frameData) {
  if (!m_backend.clear()) [[unlikely]] {
    spdlog::error("Failed to clear");
    return false;
  }

  if (!m_backend.activate_shader(m_batch)) {
    spdlog::error("Failed to activate shader");
    return false;
  }

  if (!m_backend.bind_texture(m_input_framebuffer.color_attachments[0])) {
    spdlog::error("Failed to bind texture");
    return false;
  }

  if (!m_backend.draw(m_batch)) [[unlikely]] {
    spdlog::error("Drawing failed");
  }

  if (!m_backend.deactivate_shader()) {
    spdlog::error("Failed to deactivate shader");
    return false;
  }

  if (!m_backend.unbind_texture()) {
    spdlog::error("Failed to unbind texture");
    return false;
  }

  return true;
}
}  // namespace ow::render

#include <glad/gl.h>
#include <spdlog/spdlog.h>
#include <cstdint>
#include "ow/math/mat4.h"
#include "ow/math/utils.h"
#include "ow/math/vec3.h"
#include "ow/render/batch.h"
#include "ow/render/framebuffer.hpp"
#include "ow/render/renderingbackend.h"
#include "ow/render/shader.h"

namespace ow::render {

std::optional<Texture> create_output_cubemap(const RenderBackend& backend,
                                             uint32_t resolution,
                                             Texture::StorageFormat format) {
  auto opt_texture = backend.create_texture(resolution, resolution, format,
                                            Texture::Target::TEXTURE_CUBEMAP);
  if (!opt_texture.has_value()) {
    spdlog::error("Failed to create output cubemap texture");
    return std::nullopt;
  }
  auto& texture = opt_texture.value();
  if (!backend.bind_texture(texture)) {
    spdlog::error("Failed to bind output cubemap texture");
    return std::nullopt;
  }

  if (!backend.set_texture_parameter(texture, Texture::Parameter::MIN_FILTER,
                                     Texture::ParameterValue::LINEAR)) {
    spdlog::error("Failed to set texture parameter");
    return std::nullopt;
  }

  if (!backend.set_texture_parameter(texture, Texture::Parameter::MAG_FILTER,
                                     Texture::ParameterValue::LINEAR)) {
    spdlog::error("Failed to set texture parameter");
    return std::nullopt;
  }

  if (!backend.set_texture_parameter(texture, Texture::Parameter::WRAP_S,
                                     Texture::ParameterValue::CLAMP_TO_EDGE)) {
    spdlog::error("Failed to set texture parameter");
    return std::nullopt;
  }

  if (!backend.set_texture_parameter(texture, Texture::Parameter::WRAP_T,
                                     Texture::ParameterValue::CLAMP_TO_EDGE)) {
    spdlog::error("Failed to set texture parameter");
    return std::nullopt;
  }

  if (!backend.set_texture_parameter(texture, Texture::Parameter::WRAP_R,
                                     Texture::ParameterValue::CLAMP_TO_EDGE)) {
    spdlog::error("Failed to set texture parameter");
    return std::nullopt;
  }

  if (!backend.unbind_texture()) {
    spdlog::error("Failed to unbind output cubemap texture");
    return std::nullopt;
  }

  return texture;
}

bool filter_cubemap(
    const RenderBackend& backend,
    Shader& shader,
    const Texture& input_texture,
    Texture& output_texture,
    int mip_level = 0,
    const std::function<bool(const RenderBackend&, const Batch&)>&
        set_uniforms = nullptr) {
  Batch batch;
  auto quad = cg::Mesh::create_quad();
  batch.mesh = quad;
  if (!backend.buffer_geometry(batch)) {
    spdlog::error("Failed to buffer geometry");
    return false;
  }

  if (!backend.prepare_shader(shader, batch)) {
    spdlog::error("Failed to prepare shader");
    return false;
  }

  if (!backend.activate_shader(batch)) {
    spdlog::error("Failed to activate shader");
    return false;
  }

  if (!backend.bind_texture(input_texture)) {
    spdlog::error("Failed to bind input texture");
    return false;
  }

  FramebufferSpec framebuffer_spec;
  framebuffer_spec.width = output_texture.width >> mip_level;
  framebuffer_spec.height = output_texture.height >> mip_level;
  framebuffer_spec.color_attachments.push_back(
      {.format = output_texture.format,
       .sampleable = true,
       .source = AttachmentSourceKind::External});
  framebuffer_spec.depth_attachment = {.format = output_texture.format,
                                       .sampleable = false};
  auto opt_framebuffer = backend.create_framebuffer(framebuffer_spec);
  if (!opt_framebuffer.has_value()) {
    spdlog::error("Failed to create framebuffer");
    return false;
  }
  auto& framebuffer = opt_framebuffer.value();
  if (!backend.bind_framebuffer(framebuffer)) {
    spdlog::error("Failed to bind framebuffer");
    return false;
  }

  if (!backend.setup_viewport(0, 0, output_texture.width >> mip_level,
                              output_texture.height >> mip_level)) {
    spdlog::error("Failed to setup viewport");
    return false;
  }

  // Render to each face of the cubemap
  for (unsigned int face = 0; face < 6; ++face) {
    if (!backend.set_uniform(batch.shader_ref,
                             Uniform<int>("face_index", face))) {
      spdlog::error("Failed to set faceIndex uniform");
      return false;
    }

    if (set_uniforms) {
      if (!set_uniforms(backend, batch)) {
        spdlog::error("Failed to set uniforms");
        return false;
      }
    }

    if (!backend.bind_color_attachment(framebuffer, output_texture, face,
                                       mip_level)) {
      spdlog::error("Failed to bind color attachment");
      return false;
    }

    if (!backend.bind_framebuffer(framebuffer)) {
      spdlog::error("Failed to bind framebuffer");
      return false;
    }

    if (!backend.clear()) {
      spdlog::error("Failed to clear framebuffer");
      return false;
    }

    if (!backend.draw(batch)) {
      spdlog::error("Failed to draw batch");
      return false;
    }
  }
  if (!backend.unbind_framebuffer()) {
    spdlog::error("Failed to unbind framebuffer");
    return false;
  }

  return true;
}

}  // namespace ow::render
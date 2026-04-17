#pragma once

#include "ow/cg/image.h"
#include "ow/render/batch.h"
#include "ow/render/framebuffer.hpp"
#include "ow/render/renderingbackend.h"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <glad/gl.h>

#include <memory>

namespace ow::render {

class OpenGLRenderBackend : public RenderBackend {
 public:
  OpenGLRenderBackend() = default;
  //~OpenGLRenderBackend() = default;

  [[nodiscard]] bool init() const override;

  [[nodiscard]] bool enable_depth_test(bool enable) const override;

  [[nodiscard]] bool setup_viewport(unsigned int x,
                                    unsigned int y,
                                    unsigned int width,
                                    unsigned int height) const override;

  [[nodiscard]] bool clear() const override;

  [[nodiscard]] bool buffer_geometry(Batch& batch) const override;
  [[nodiscard]] bool prepare_shader(const Shader& shader,
                                    Batch& batch) const override;
  [[nodiscard]] bool set_uniform(const uint32_t shader_ref,
                                 const Uniform<float>& uniform) const override;
  [[nodiscard]] bool set_uniform(const uint32_t shader_ref,
                                 const Uniform<int>& uniform) const override;
  [[nodiscard]] std::optional<Texture> upload_texture(
      const cg::Image<cg::PixelF32>& image) const override;
  [[nodiscard]] std::optional<Texture> create_texture(
      unsigned int width,
      unsigned int height,
      Texture::StorageFormat format,
      Texture::Target type) const override;
  [[nodiscard]] bool bind_texture(const Texture& texture,
                                  unsigned int unit) const override;
  [[nodiscard]] bool unbind_texture() const override;
  [[nodiscard]] bool clear_texture(const Texture& texture) const override;
  [[nodiscard]] bool resize_texture(const Texture& texture,
                                    unsigned int width,
                                    unsigned int height) const override;
  [[nodiscard]] bool generate_mipmaps(const Texture& texture) const override;
  [[nodiscard]] bool set_texture_parameter(
      const Texture& texture,
      Texture::Parameter parameter,
      Texture::ParameterValue value) const override;
  [[nodiscard]] std::optional<Framebuffer> create_framebuffer(
      const FramebufferSpec& spec) const override;
  [[nodiscard]] bool bind_framebuffer(
      const Framebuffer& framebuffer) const override;
  [[nodiscard]] bool resize_framebuffer(const Framebuffer& framebuffer,
                                        unsigned int width,
                                        unsigned int height) const override;
  [[nodiscard]] bool bind_color_attachment(
      const Framebuffer& framebuffer,
      const Texture& texture,
      unsigned int attachment_index,
      unsigned int mip_level) const override;
  [[nodiscard]] bool unbind_framebuffer() const override;
  [[nodiscard]] std::optional<UniformBuffer> create_uniform_buffer(
      size_t size) const override;
  [[nodiscard]] bool update_uniform_buffer(
      const UniformBuffer& buffer,
      const std::span<std::byte>& data) const override;
  [[nodiscard]] bool bind_uniform_buffer(
      const UniformBuffer& buffer,
      unsigned int binding_point) const override;
  [[nodiscard]] bool unbind_uniform_buffer(
      unsigned int binding_point) const override;
  [[nodiscard]] bool activate_shader(const Batch& batch) const override;
  [[nodiscard]] bool deactivate_shader() const override;
  [[nodiscard]] bool draw(const Batch& batch) const override;
};
}  // namespace ow::render
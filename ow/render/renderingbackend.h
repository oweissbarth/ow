#pragma once

#include <ow/cg/image.h>
#include <ow/cg/mesh.h>
#include <ow/math/mat4.h>
#include <ow/render/batch.h>
#include <ow/render/shader.h>
#include <cstddef>
#include <ow/render/texture.hpp>
#include "ow/render/framebuffer.hpp"
#include "ow/render/uniform.h"
#include "ow/render/uniformbuffer.h"

namespace ow::render {

class RenderBackend {
 public:
  [[nodiscard]] virtual bool init() const = 0;
  [[nodiscard]] virtual bool enable_depth_test(bool enable) const = 0;
  [[nodiscard]] virtual bool setup_viewport(unsigned int x,
                                            unsigned int y,
                                            unsigned int width,
                                            unsigned int height) const = 0;
  [[nodiscard]] virtual bool clear() const = 0;
  [[nodiscard]] virtual bool buffer_geometry(Batch& batch) const = 0;
  [[nodiscard]] virtual bool prepare_shader(const Shader& shader,
                                            Batch& batch) const = 0;
  [[nodiscard]] virtual std::optional<Texture> upload_texture(
      const cg::Image<cg::PixelF32>& image) const = 0;
  [[nodiscard]] virtual std::optional<Texture> create_texture(
      unsigned int width,
      unsigned int height,
      Texture::StorageFormat format,
      Texture::Target target) const = 0;
  [[nodiscard]] virtual bool bind_texture(const Texture& texture,
                                          unsigned int unit = 0) const = 0;
  [[nodiscard]] virtual bool unbind_texture() const = 0;
  [[nodiscard]] virtual bool resize_texture(const Texture& texture,
                                            unsigned int width,
                                            unsigned int height) const = 0;
  [[nodiscard]] virtual bool clear_texture(const Texture& texture) const = 0;
  [[nodiscard]] virtual bool generate_mipmaps(const Texture& texture) const = 0;
  [[nodiscard]] virtual bool set_texture_parameter(
      const Texture& texture,
      Texture::Parameter parameter,
      Texture::ParameterValue value) const = 0;
  [[nodiscard]] virtual std::optional<Framebuffer> create_framebuffer(
      const FramebufferSpec& spec) const = 0;
  [[nodiscard]] virtual bool bind_framebuffer(
      const Framebuffer& framebuffer) const = 0;
  [[nodiscard]] virtual bool unbind_framebuffer() const = 0;
  [[nodiscard]] virtual bool resize_framebuffer(const Framebuffer& framebuffer,
                                                unsigned int width,
                                                unsigned int height) const = 0;
  [[nodiscard]] virtual bool bind_color_attachment(
      const Framebuffer& framebuffer,
      const Texture& texture,
      unsigned int attachment_index,
      unsigned int mip_level = 0) const = 0;
  [[nodiscard]] virtual std::optional<UniformBuffer> create_uniform_buffer(
      size_t size) const = 0;
  [[nodiscard]] virtual bool update_uniform_buffer(
      const UniformBuffer& buffer,
      const std::span<std::byte>& data) const = 0;
  [[nodiscard]] virtual bool bind_uniform_buffer(
      const UniformBuffer& buffer,
      unsigned int binding_point) const = 0;
  [[nodiscard]] virtual bool unbind_uniform_buffer(
      unsigned int binding_point) const = 0;
  [[nodiscard]] virtual bool activate_shader(const Batch& batch) const = 0;
  [[nodiscard]] virtual bool deactivate_shader() const = 0;
  [[nodiscard]] virtual bool set_uniform(
      const uint32_t shader_ref,
      const Uniform<float>& uniform) const = 0;
  [[nodiscard]] virtual bool set_uniform(const uint32_t shader_ref,
                                         const Uniform<int>& uniform) const = 0;
  [[nodiscard]] virtual bool draw(const Batch& batch) const = 0;
};
}  // namespace ow::render
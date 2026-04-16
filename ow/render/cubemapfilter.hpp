#pragma once

#include "ow/render/texture.hpp"
#include "ow/render/shader.h"
#include "ow/render/renderingbackend.h"

#include <optional>
#include <functional>


namespace ow::render {

std::optional<Texture> create_output_cubemap(const RenderBackend& backend, uint32_t resolution, Texture::StorageFormat format);

bool filter_cubemap(const RenderBackend& backend, Shader& shader, const Texture& input_texture, Texture& output_texture, int mip_level = 0, const std::function<bool(const RenderBackend&, const Batch&)>& set_uniforms=nullptr);

}
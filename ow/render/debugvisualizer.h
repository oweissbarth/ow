#pragma once

#include "ow/render/renderingbackend.h"
#include "ow/render/texture.hpp"

namespace ow::render::debug {
bool unwrap_cubemap(const RenderBackend& backend,
                    const Texture& cubemap,
                    Texture& out2DTexture,
                    unsigned int faceSize,
                    unsigned int mip_level = 0);
}

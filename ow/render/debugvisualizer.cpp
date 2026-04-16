#include "ow/render/debugvisualizer.h"
#include "ow/cg/mesh.h"
#include "ow/math/vec2.h"
#include "ow/render/framebuffer.hpp"

#include <spdlog/spdlog.h>

#include <ranges>


namespace ow::render::debug {
    bool unwrap_cubemap(const RenderBackend& backend, const Texture& cubemap, Texture& out2DTexture, unsigned int faceSize, unsigned int mip_level){
        // This renderes a cubemapt to a 2D texture for debugging purposes. It renders the cubemap to a 2D texture with 6 viewports, one for each face of the cubemap.
        // The layout of the 2D texture is as follows:
        // +----+----+----+----+
        // |    | +Y |    |    |
        // | -X | +Z | +X | -Z |
        // |    | -Y |    |    |
        // +----+----+----+----+

        // Create framebuffer and texture for rendering
        FramebufferSpec spec{
            .width = faceSize * 4,
            .height = faceSize * 3,
            .color_attachments = {
                {
                    .format = Texture::StorageFormat::RGB16F,
                    .sampleable = true,
                    .source = AttachmentSourceKind::Owned
                }
            }
        };
        auto opt_framebuffer = backend.create_framebuffer(spec);
        if(!opt_framebuffer.has_value()){
            spdlog::error("Failed to create framebuffer for cubemap unwrapping.");
            return false;
        }
        auto& framebuffer = opt_framebuffer.value();


        if(!backend.bind_framebuffer(framebuffer)){
            spdlog::error("Failed to bind framebuffer for cubemap unwrapping.");
            return false;
        }

        const auto viewport_positions = std::array<math::Vec2ui, 6>{
            math::Vec2ui{2 * faceSize, faceSize}, // +X
            math::Vec2ui{0, faceSize},          // -X
            math::Vec2ui{faceSize, 0},          // +Y
            math::Vec2ui{faceSize, 2 * faceSize},  // -Y
            math::Vec2ui{faceSize, faceSize},   // +Z
            math::Vec2ui{3 * faceSize, faceSize}, // -Z
        };

        auto shader = Shader::from_files({"res/shaders/quad.vert"}, {"res/shaders/cubemap_unwrap.frag"});

        Batch batch;
        auto quad = cg::Mesh::create_quad();
        batch.mesh = quad;
        if(!backend.buffer_geometry(batch)){
            spdlog::error("Failed to buffer geometry");
            return false;
        }

        if(!backend.prepare_shader(shader, batch)){
            spdlog::error("Failed to prepare shader");
            return false;
        }

        if(!backend.activate_shader(batch)){
            spdlog::error("Failed to activate shader");
            return false;
        }

        if(!backend.bind_texture(cubemap)){
            spdlog::error("Failed to bind input cubemap");
            return false;
        }

        if(!backend.enable_depth_test(false)){
            spdlog::error("Failed to disable depth test for cubemap unwrapping.");
            return false;
        }

        // Render each face of the cubemap to the corresponding viewport
        for(const auto& [face, viewport_pos] : std::views::enumerate(viewport_positions)){
            if(!backend.setup_viewport(viewport_pos.x, viewport_pos.y, faceSize, faceSize)){
                spdlog::error("Failed to setup viewport for cubemap unwrapping.");
                return false;
            }

            if(!backend.set_uniform(batch.shader_ref, Uniform<int>("face_index", face))){
                spdlog::error("Failed to set face_index uniform for cubemap unwrapping.");
                return false;
            }
            
            if(!backend.set_uniform(batch.shader_ref, Uniform<int>("mip_level", mip_level))){
                 spdlog::error("Failed to set mip_level uniform for cubemap unwrapping.");
                return false;
            }

            if(!backend.draw(batch))
            {
                spdlog::error("Failed to draw batch for cubemap unwrapping.");
                return false;
            }

        }

        if(!backend.unbind_framebuffer()){
            spdlog::error("Failed to unbind framebuffer after cubemap unwrapping.");
            return false;
        }

        out2DTexture = framebuffer.color_attachments[0];

        return true;
    }
}

#include "ow/math/mat4.h"
#include "ow/math/utils.h"
#include "ow/math/vec3.h"
#include "ow/render/batch.h"
#include "ow/render/framebuffer.hpp"
#include "ow/render/renderingbackend.h"
#include "ow/render/shader.h"
#include <cstdint>
#include <glad/gl.h>

namespace ow::render {

std::optional<Texture> filter_cubemap(const RenderBackend& backend, Shader& shader, const Texture& input_texture, uint32_t resolution, Texture::Format format){
    auto opt_output_texture = backend.create_texture(resolution, resolution, format, Texture::Type::TEXTURE_CUBEMAP);
    if(!opt_output_texture.has_value()){
        std::cout << "Failed to create output texture" << std::endl;
        return std::nullopt;
    }
    auto& output_texture = opt_output_texture.value();
    if(!backend.bind_texture(output_texture)){
        std::cout << "Failed to bind output texture" << std::endl;
        return std::nullopt;
    }

    if(!backend.clear_texture(output_texture)){
        std::cout << "Failed to clear output texture" << std::endl;
        return std::nullopt;
    }

    if(!backend.set_texture_parameter(output_texture, Texture::Parameter::MIN_FILTER, Texture::ParameterValue::LINEAR)){
        std::cout << "Failed to set texture parameter" << std::endl;
        return std::nullopt;
    }

    if(!backend.set_texture_parameter(output_texture, Texture::Parameter::MAG_FILTER, Texture::ParameterValue::LINEAR)){
        std::cout << "Failed to set texture parameter" << std::endl;
        return std::nullopt;
    }

    if(!backend.set_texture_parameter(output_texture, Texture::Parameter::WRAP_S, Texture::ParameterValue::CLAMP_TO_EDGE)){
        std::cout << "Failed to set texture parameter" << std::endl;
        return std::nullopt;
    }

    if(!backend.set_texture_parameter(output_texture, Texture::Parameter::WRAP_T, Texture::ParameterValue::CLAMP_TO_EDGE)){
        std::cout << "Failed to set texture parameter" << std::endl;
        return std::nullopt;
    }

    if(!backend.set_texture_parameter(output_texture, Texture::Parameter::WRAP_R, Texture::ParameterValue::CLAMP_TO_EDGE)){
        std::cout << "Failed to set texture parameter" << std::endl;
        return std::nullopt;
    }

    Batch batch;
    auto quad = cg::Mesh::create_quad();
    batch.mesh = quad;
    if(!backend.buffer_geometry(batch)){
        std::cout << "Failed to buffer geometry" << std::endl;
        return std::nullopt;
    }

    if(!backend.prepare_shader(shader, batch)){
        std::cout << "Failed to prepare shader" << std::endl;
        return std::nullopt;
    }

    if(!backend.activate_shader(batch)){
        std::cout << "Failed to activate shader" << std::endl;
        return std::nullopt;
    }

    if(!backend.bind_texture(input_texture)){
        std::cout << "Failed to bind input texture" << std::endl;
        return std::nullopt;
    }

    FramebufferSpec framebuffer_spec;
    framebuffer_spec.width = resolution;
    framebuffer_spec.height = resolution;
    framebuffer_spec.color_attachments.push_back({.format=format, .sampleable=true, .source=AttachmentSourceKind::External});
    framebuffer_spec.depth_attachment = {.format=format, .sampleable=false};
    auto opt_framebuffer = backend.create_framebuffer(framebuffer_spec);
    if(!opt_framebuffer.has_value()){
        std::cout << "Failed to create framebuffer" << std::endl;
        return std::nullopt;
    }
    auto& framebuffer = opt_framebuffer.value();
    if(!backend.bind_framebuffer(framebuffer)){
        std::cout << "Failed to bind framebuffer" << std::endl;
        return std::nullopt;
    }

    if(!backend.setup_viewport(0, 0, resolution, resolution)){
        std::cout << "Failed to setup viewport" << std::endl;
        return std::nullopt;
    }

    // Render to each face of the cubemap
    for(unsigned int face = 0; face < 6; ++face){
        if(!backend.set_uniform(batch.shader_ref, Uniform<int>("faceIndex", face))){
            std::cout << "Failed to set faceIndex uniform" << std::endl;
            return std::nullopt;
        }

        if(!backend.bind_color_attachment(framebuffer, output_texture, face)){
            std::cout << "Failed to bind color attachment" << std::endl;
            return std::nullopt;
        }

        if(!backend.clear_texture(output_texture)){
            std::cout << "Failed to clear output texture" << std::endl;
            return std::nullopt;
        }

        if(!backend.draw(batch)){
            std::cout << "Failed to draw batch" << std::endl;
            return std::nullopt;
        }
    }
    if(!backend.unbind_framebuffer()){
        std::cout << "Failed to unbind framebuffer" << std::endl;
        return std::nullopt;
    }

    return output_texture;
    
}

}
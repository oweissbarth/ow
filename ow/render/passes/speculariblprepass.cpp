#include "ow/render/passes/speculariblprepass.h"
#include "ow/render/cubemapfilter.hpp"

#include <spdlog/spdlog.h>

namespace ow::render{

    SpecularIBLPrePass::SpecularIBLPrePass(const RenderBackend& backend, const Texture& environmentMap)
        : m_backend(backend), m_environmentMap(environmentMap) {
        
    }

    bool SpecularIBLPrePass::execute(const FrameData& frameData) {
        // Generate BRDF LUT

        FramebufferSpec spec{
            .width = 512,
            .height = 512,
            .color_attachments = {
                {
                    .format = Texture::StorageFormat::RGB16F,
                    .sampleable = true,
                    .source = AttachmentSourceKind::Owned
                }
            }
        };
        auto opt_framebuffer = m_backend.create_framebuffer(spec);
        if(!opt_framebuffer.has_value()){
            spdlog::error("Failed to create framebuffer for cubemap unwrapping.");
            return false;
        }
        auto& framebuffer = opt_framebuffer.value();


        if(!m_backend.bind_framebuffer(framebuffer)){
            spdlog::error("Failed to bind framebuffer for cubemap unwrapping.");
            return false;
        }

        auto shader = Shader::from_files({"res/shaders/quad.vert"}, {"res/shaders/brdf_integrate.frag"});

        Batch batch;
        auto quad = cg::Mesh::create_quad();
        batch.mesh = quad;
        if(!m_backend.buffer_geometry(batch)){
            spdlog::error("Failed to buffer geometry");
            return false;
        }

        if(!m_backend.prepare_shader(shader, batch)){
            spdlog::error("Failed to prepare shader");
            return false;
        }

        if(!m_backend.activate_shader(batch)){
            spdlog::error("Failed to activate shader");
            return false;
        }

        if(!m_backend.enable_depth_test(false)){
            spdlog::error("Failed to disable depth test for cubemap unwrapping.");
            return false;
        }

        if(!m_backend.setup_viewport(0, 0, 512, 512)){
            spdlog::error("Failed to setup viewport for cubemap unwrapping.");
            return false;
        }

        if(!m_backend.clear()) [[unlikely]]{
            spdlog::error("Failed to clear framebuffer for cubemap unwrapping.");
            return false;
        }

        if(!m_backend.draw(batch))
        {
            spdlog::error("Failed to draw batch for cubemap unwrapping.");
            return false;
        }

        if(!m_backend.unbind_framebuffer()){
            spdlog::error("Failed to unbind framebuffer after cubemap unwrapping.");
            return false;
        }

        m_brdflut = framebuffer.color_attachments[0];

        // Generate prefiltered environment map
        const auto prefilteredEnvMapBaseSize = 128;
        auto envMapPrefilterShader = Shader::from_files({"res/shaders/cubemapfilter.vert"}, {"res/shaders/cubemapfilter_specular_ibl.frag"});
        auto opt_prefilteredEnvMap = create_output_cubemap(m_backend, prefilteredEnvMapBaseSize, Texture::StorageFormat::RGB16F);
        if(!opt_prefilteredEnvMap.has_value()){
            spdlog::error("Failed to create output cubemap for prefiltered environment map.");
            return false;
        }
        auto prefilteredEnvMap = opt_prefilteredEnvMap.value();

        if(!m_backend.set_texture_parameter(prefilteredEnvMap, Texture::Parameter::MIN_FILTER, Texture::ParameterValue::LINEAR_MIPMAP_LINEAR)){
            spdlog::error("Failed to set texture parameter");
            return false;
        }

        if(!m_backend.generate_mipmaps(prefilteredEnvMap)){
            spdlog::error("Failed to generate mipmaps for prefiltered environment map.");
            return false;
        }
        
        const auto mipLevelCount = 5;
        for(uint32_t mip = 0; mip < mipLevelCount; ++mip){
            uint32_t mipWidth = prefilteredEnvMapBaseSize >> mip;
            uint32_t mipHeight = prefilteredEnvMapBaseSize >> mip;
            float roughness = static_cast<float>(mip) / static_cast<float>(mipLevelCount - 1);
            const auto setup_uniforms = [roughness](const RenderBackend& backend, const Batch& batch){
                if(!backend.set_uniform(batch.shader_ref, Uniform<float>{"roughness",roughness})){
                    spdlog::error("Failed to set roughness uniform");
                    return false;
                }
                return true;
            };
            if(!filter_cubemap(m_backend, envMapPrefilterShader, m_environmentMap, prefilteredEnvMap, mip, setup_uniforms)){
                spdlog::error("Failed to filter prefiltered environment map for mip level {}", mip);
                return false;
            }
        }
        
        m_prefilteredEnvMap = prefilteredEnvMap;

        return true;
    }

    std::optional<Texture> SpecularIBLPrePass::prefilteredEnvMap() const {
        return m_prefilteredEnvMap;
    }

    std::optional<Texture> SpecularIBLPrePass::brdfLUT() const {
        return m_brdflut;
    }
}
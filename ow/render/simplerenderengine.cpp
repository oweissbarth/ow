
#include "ow/render/simplerenderengine.h"
#include "ow/cg/object.h"
#include "ow/cg/mesh.h"
#include "ow/math/vec4.h"
#include "ow/render/batch.h"
#include "ow/render/batchingStrategy.h"
#include "ow/render/debugvisualizer.h"
#include "ow/render/framebuffer.hpp"
#include "ow/render/passes/forwardpass.h"
#include "ow/render/passes/postprocpass.h"
#include "ow/render/passes/renderpass.h"
#include "ow/render/passes/speculariblprepass.h"
#include "ow/render/renderengine.h"
#include "ow/render/renderingbackend.h"
#include "ow/render/shader.h"
#include "ow/render/cubemapfilter.hpp"
#include "ow/render/texture.hpp"
#include "ow/utils/timer.h"
#include "simplerenderengine.h"
#include <spdlog/spdlog.h>


namespace ow::render {

    SimpleRenderEngine::SimpleRenderEngine(const RenderBackend& backend)
    : RenderEngine(backend)
    , m_batchingStrategy(std::make_shared<NoBatchingStrategy>())
    {

    }


    bool SimpleRenderEngine::init() {
        return m_backend.init();
    }

    bool SimpleRenderEngine::register_object(const cg::Object& object) {
        for(const auto& mesh_ptr: object.meshes){
            cg::Mesh mesh = *mesh_ptr;
            m_batchingStrategy->add_mesh(mesh, object.transform);
        }
        return true;
    }

    bool SimpleRenderEngine::prepare_render() {
        m_batches = m_batchingStrategy->get_batches();


        // Buffer geometry
        for(auto& batch: m_batches){
            if(!m_backend.buffer_geometry(batch)){
                spdlog::error("Failed to buffer geometry");
                return false;
            }
        }
        spdlog::info("Buffered geometry for {} batches", m_batches.size());
        // Setup textures

        // Setup shaders
        auto shader = Shader::from_files({"res/shaders/simple.vert"}, {"res/shaders/simple.frag", "res/shaders/pbr.glsl"});
        for(auto& batch: m_batches){
            if(!m_backend.prepare_shader(shader, batch)){
                spdlog::error("Failed to prepare shader");
                return false;
            }
        }

        // Setup environment map
        m_environmentMapBatch = Batch{};
        m_environmentMapBatch.mesh = cg::Mesh::create_quad();
        if(!m_backend.buffer_geometry(m_environmentMapBatch)){
            spdlog::error("Failed to buffer geometry for environment map");
            return false;
        }
        auto environmentMapShader = Shader::from_files({"res/shaders/environment_map.vert"}, {"res/shaders/environment_map.frag"});
        if(!m_backend.prepare_shader(environmentMapShader, m_environmentMapBatch)){
            spdlog::error("Failed to prepare shader for environment map");
            return false;
        }

        FramebufferSpec hdrFramebufferSpec{
            .width = 0,
            .height = 0,
            .color_attachments = {
                {
                    .format = Texture::StorageFormat::RGB16F,
                    .sampleable = true,
                    .source = AttachmentSourceKind::Owned
                }
            },
            .depth_attachment = AttachmentSpec{
                .format = Texture::StorageFormat::DEPTH24,
                .sampleable = true,
                .source = AttachmentSourceKind::Owned
            }
        };
        const auto opt_hdrColorBuffer = m_backend.create_framebuffer(hdrFramebufferSpec);
        if(!opt_hdrColorBuffer.has_value()){
            spdlog::error("Failed to create HDR color buffer framebuffer");
            return false;
        }
        m_hdrColorBuffer = opt_hdrColorBuffer.value();

        m_geometryPass = std::make_unique<ForwardPass>(m_backend, m_batches);
        m_postprocPass = std::make_unique<PostProcPass>(m_backend, m_hdrColorBuffer);


        const auto opt_frame_uniform_buffer = m_backend.create_uniform_buffer(sizeof(FrameData));
        if(!opt_frame_uniform_buffer.has_value()){
            spdlog::error("Failed to create uniform buffer for frame data");
            return false;
        }
        m_frameUniformBuffer = opt_frame_uniform_buffer.value();

        return true;
    }

    bool SimpleRenderEngine::set_exposure(float exposure) {
        m_exposure = exposure;
        return true;
    }

    bool SimpleRenderEngine::set_environment_map(const cg::Image& environmentMap) {
        auto opt_equirectangular = m_backend.upload_texture(environmentMap);
        if(!opt_equirectangular.has_value()){
            spdlog::error("Failed to upload environment map");
            return false;
        }

        // convert equirectangular to cubemap
        auto equirectangular = opt_equirectangular.value();
        auto shader = Shader::from_files({"res/shaders/cubemapfilter.vert"}, {"res/shaders/cubemapfilter_from_equi.frag"});
        auto opt_cubemap = create_output_cubemap(m_backend, 1024, Texture::StorageFormat::RGB16F);
        if(!opt_cubemap.has_value()){
            spdlog::error("Failed to create output cubemap for environment map.");
            return false;
        }
        auto cubemap = opt_cubemap.value();
        if(!filter_cubemap(m_backend, shader, equirectangular, cubemap)){
            spdlog::error("Failed to filter cubemap for environment map");
            return false;
        }
        m_environmentMapTexture = cubemap;

        Texture environmentUnwrapped;
        if(!debug::unwrap_cubemap(m_backend, m_environmentMapTexture, environmentUnwrapped, 512)){
            spdlog::error("Failed to unwrap cubemap for debug visualization");
            return false;
        }

        m_debugInfo["environmentMap"] = DebugInfo{
            .name = "Environment Map",
            .data = environmentUnwrapped
        };

        // generate irradiance map
        auto irradianceShader = Shader::from_files({"res/shaders/cubemapfilter.vert"}, {"res/shaders/cubemapfilter_blur.frag"});
        auto opt_irradianceMap = create_output_cubemap(m_backend, 32, Texture::StorageFormat::RGB16F);
        if(!opt_irradianceMap.has_value()){
            spdlog::error("Failed to create output cubemap for irradiance map.");
            return false;
        }
        auto irradianceMap = opt_irradianceMap.value();
        if(!filter_cubemap(m_backend, irradianceShader, m_environmentMapTexture, irradianceMap)){
            spdlog::error("Failed to filter irradiance map");
            return false;
        }
        m_irradianceMapTexture = irradianceMap;

        Texture irradianceUnwrapped;
        if(!debug::unwrap_cubemap(m_backend, m_irradianceMapTexture, irradianceUnwrapped, 512)){
            spdlog::error("Failed to unwrap cubemap for debug visualization");
            return false;
        }

        m_debugInfo["irradianceMap"] = DebugInfo{
            .name = "Irradiance Map",
            .data = irradianceUnwrapped
        };

        // Generate bdrf LUT
        SpecularIBLPrePass specularIBLPrePass(m_backend, m_environmentMapTexture);
        if(!specularIBLPrePass.execute(FrameData{})){
            spdlog::error("Failed to execute specular IBL pre-pass");
            return false;
        }
        m_brdfLUTTexture = specularIBLPrePass.brdfLUT().value();
        m_prefilteredEnvMapTexture = specularIBLPrePass.prefilteredEnvMap().value();

        m_debugInfo["brdfLUT"] = DebugInfo{
            .name = "BRDF LUT",
            .data = specularIBLPrePass.brdfLUT().value()
        };

        for(auto mip_level = 0; mip_level < 5; ++mip_level){
            Texture prefilteredEnvMapUnwrapped;
            if(!debug::unwrap_cubemap(m_backend, specularIBLPrePass.prefilteredEnvMap().value(), prefilteredEnvMapUnwrapped, 512, mip_level)){
                spdlog::error("Failed to unwrap cubemap for debug visualization");
                return false;
            }
            m_debugInfo["prefilteredEnvMap_mip" + std::to_string(mip_level)] = DebugInfo{
                .name = "Prefiltered Environment Map Mip " + std::to_string(mip_level),
                .data = prefilteredEnvMapUnwrapped
            };
        }

        return true;
    }

    bool SimpleRenderEngine::render(const math::Mat4f& viewMatrix, const math::Mat4f& projectionMatrix, const math::Vec3f& cameraPosition, int width, int height) {
        util::Timer renderTimer;

        if(!m_backend.clear()) [[unlikely]]{
            spdlog::error("Failed to clear");
            return false;
        }

        if(width != m_width || height != m_height){
            m_width = width;
            m_height = height;
            if(!m_backend.resize_framebuffer(m_hdrColorBuffer, width, height)){
                spdlog::error("Failed to resize HDR color buffer framebuffer");
                return false;
            }
        }

        FrameData frameData{
            .viewMatrix = viewMatrix,
            .projectionMatrix = projectionMatrix,
            .cameraPosition = math::Vec4f(cameraPosition.x, cameraPosition.y, cameraPosition.z, 1.0f),
            .params = math::Vec4f(m_exposure, 0, 0, 0)
        };

        if(!m_backend.update_uniform_buffer(m_frameUniformBuffer, std::span(reinterpret_cast<std::byte*>(&frameData), sizeof(FrameData)))){
            spdlog::error("Failed to update uniform buffer for frame data");
            return false;
        }

        if(!m_backend.bind_uniform_buffer(m_frameUniformBuffer, 0)){
            spdlog::error("Failed to bind uniform buffer for frame data");
            return false;
        }


        // draw environment map
        if(!m_backend.activate_shader(m_environmentMapBatch)){
            spdlog::error("Failed to activate shader for environment map");
            return false;
        }
        if(!m_backend.set_uniform(m_environmentMapBatch.shader_ref, Uniform<float>("view", viewMatrix))){
            spdlog::error("Failed to set viewMatrix uniform for environment map");
            return false;
        }
        
        if(!m_backend.set_uniform(m_environmentMapBatch.shader_ref, Uniform<float>("projection", projectionMatrix))){
            spdlog::error("Failed to set projectionMatrix uniform for environment map");
            return false;
        }

        if(!m_backend.bind_texture(m_environmentMapTexture, 0)){
            spdlog::error("Failed to bind texture for environment map");
            return false;
        }

        if(!m_backend.enable_depth_test(false)){
            spdlog::error("Failed to disable depth test for environment map");
            return false;
        }

        if(!m_backend.bind_framebuffer(m_hdrColorBuffer)){
            spdlog::error("Failed to bind HDR framebuffer");
            return false;
        }

        if(!m_backend.clear()) [[unlikely]]{
            spdlog::error("Failed to clear");
            return false;
        }

        if(!m_backend.draw(m_environmentMapBatch)){
            spdlog::error("Failed to draw environment map");
            return false;
        }
        
        if(!m_backend.enable_depth_test(true)){
            spdlog::error("Failed to enable depth test for environment map");
            return false;
        }


        if(!m_backend.deactivate_shader()){
            spdlog::error("Failed to deactivate shader for environment map");
            return false;
        }

        if(!m_backend.unbind_texture()){
            spdlog::error("Failed to unbind texture for environment map");
            return false;
        }

        if(!m_backend.bind_texture(m_irradianceMapTexture)){
            spdlog::error("Failed to bind irradiance map texture");
            return false;
        }

        if(!m_backend.bind_texture(m_prefilteredEnvMapTexture, 1)){
            spdlog::error("Failed to bind texture for environment map");
            return false;
        }

        if(!m_backend.bind_texture(m_brdfLUTTexture, 2)){
            spdlog::error("Failed to bind texture for environment map");
            return false;
        }

        util::Timer geometryPassTimer;

        m_geometryPass->execute(frameData);
        if(!m_backend.unbind_texture()){
            spdlog::error("Failed to unbind irradiance map texture");
            return false;
        }
        m_debugInfo["geometryPassTime"] = DebugInfo{
            .name = "Geometry Pass Time",
            .data = geometryPassTimer.elapsedMs()
        };

        if(!m_backend.unbind_framebuffer()){
            spdlog::error("Failed to unbind HDR framebuffer");
            return false;
        }

        util::Timer postprocPassTimer;
        m_postprocPass->execute(frameData);
        m_debugInfo["postprocPassTime"] = DebugInfo{
            .name = "Post-Processing Pass Time",
            .data = postprocPassTimer.elapsedMs()
        };

        if(!m_backend.unbind_uniform_buffer(0)){
            spdlog::error("Failed to bind uniform buffer for frame data");
            return false;
        }

        m_debugInfo["renderTime"] = DebugInfo{
            .name = "Total Render Time",
            .data = renderTimer.elapsedMs()
        };

        return true;
    }

    bool SimpleRenderEngine::shutdown() {
        return true;
    }

    std::vector<DebugInfo> SimpleRenderEngine::get_debug_info() const {
        std::vector<DebugInfo> debugInfoVec;
        debugInfoVec.reserve(m_debugInfo.size());
        for(const auto& [key, debugInfo]: m_debugInfo){
            debugInfoVec.push_back(debugInfo);
        }
        return debugInfoVec;
    }
}

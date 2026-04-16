
#include "ow/render/simplerenderengine.h"
#include "ow/cg/object.h"
#include "ow/cg/mesh.h"
#include "ow/render/batchingStrategy.h"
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
            m_batchingStrategy->add_mesh(mesh);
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
        auto equirectangular = opt_equirectangular.value();

        auto shader = Shader::from_files({"res/shaders/cubemapfilter.vert"}, {"res/shaders/cubemapfilter_from_equi.frag"});
        auto opt_cubemap = filter_cubemap(m_backend, shader, equirectangular, 512, Texture::Format::RGBA16F);
        
        return true;
    }

    bool SimpleRenderEngine::render(const math::Mat4f& viewMatrix, const math::Mat4f& projectionMatrix, const math::Vec3f& cameraPosition) {
util::Timer renderTimer;

        if(!m_backend.clear()) [[unlikely]]{
            spdlog::error("Failed to clear");
            return false;
        }

        math::Mat4f modelMatrix = math::Mat4f::identity();
        math::Mat4f modelViewProjectionMatrix = projectionMatrix * viewMatrix * modelMatrix;
        math::Mat3f normalMatrix = (modelMatrix).toMat3().inverse().transpose();

        for(auto& batch: m_batches){
            if(!m_backend.activate_shader(batch)){
                std::cout << "Failed to activate shader" << std::endl;
                return false;
            }
            
            if(!m_backend.set_uniform(batch.shader_ref, Uniform<float>("viewMatrix", viewMatrix))){
                std::cout << "Failed to set viewMatrix uniform" << std::endl;
                return false;
            }
            if(!m_backend.set_uniform(batch.shader_ref, Uniform<float>("modelMatrix", modelMatrix))){
                std::cout << "Failed to set modelMatrix uniform" << std::endl;
                return false;
            }
            if(!m_backend.set_uniform(batch.shader_ref, Uniform<float>("modelViewProjectionMatrix", modelViewProjectionMatrix))){
                spdlog::error("Failed to activate shader for environment map");
                return false;
            }
            if(!m_backend.set_uniform(batch.shader_ref, Uniform<float>("normalMatrix", normalMatrix))){
                spdlog::error("Failed to set viewMatrix uniform for environment map");
                return false;
            }
            if(!m_backend.set_uniform(batch.shader_ref, Uniform<float>("cameraPosition", cameraPosition))){
                spdlog::error("Failed to set projectionMatrix uniform for environment map");
                return false;
            }

            if(!m_backend.bind_texture(m_environmentMapTexture, 0)){
            spdlog::error("Failed to bind texture for environment map");
                return false;
            }

            // Material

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

            if(!m_backend.draw(batch)) [[unlikely]]{
                std::cout << "Drawing failed" << std::endl;
            }

            if(!m_backend.deactivate_shader()){
            spdlog::error("Failed to deactivate shader for environment map");
                return false;
            }

            if(!m_backend.unbind_texture()){
                std::cout << "Failed to unbind texture" << std::endl;
                return false;
            }
        }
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

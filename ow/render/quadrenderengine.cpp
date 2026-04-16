#include "ow/render/quadrenderengine.h"
#include "ow/render/batch.h"
#include <spdlog/spdlog.h>


namespace ow::render {

QuadRenderEngine::QuadRenderEngine(const RenderBackend& backend): RenderEngine(backend) {}

bool QuadRenderEngine::init(){
    return false;
}

bool QuadRenderEngine::shutdown(){
    return false;
}

bool QuadRenderEngine::prepare_render() {
    auto quad = cg::Mesh::create_quad();
    m_batch.mesh = quad;

    if(!m_backend.buffer_geometry(m_batch)){
        spdlog::error("Failed to buffer geometry");
        return false;
    }

    auto shader = render::Shader::from_files({"res/shaders/quad.vert"}, {"res/shaders/quad.frag"});

    if(!m_backend.prepare_shader(shader, m_batch)){
        spdlog::error("Failed to prepare shader");
        return false;
    }

    return true;

}

bool QuadRenderEngine::set_image(const cg::Image& image){
    auto opt_texture = m_backend.upload_texture(image);
    if(!opt_texture.has_value()){
        spdlog::error("Failed to upload texture");
        return false;
    }
    m_texture = opt_texture.value();
    return true;
}

bool QuadRenderEngine::register_object(const cg::Object& object) {
    return false;
}

bool QuadRenderEngine::render(const math::Mat4f& viewMatrix, const math::Mat4f& projectionMatrix, const math::Vec3f& cameraPosition, int width, int height) {
     if(!m_backend.clear()) [[unlikely]]{
            spdlog::error("Failed to clear");
            return false;
        }

    if(!m_backend.clear()) [[unlikely]]{
            spdlog::error("Failed to clear");
            return false;
        }

        if(!m_backend.activate_shader(m_batch)){
            spdlog::error("Failed to activate shader");
            return false;
        }

        if(!m_backend.bind_texture(m_texture)){
            spdlog::error("Failed to bind texture");
            return false;
        }


        if(!m_backend.draw(m_batch)) [[unlikely]]{
            spdlog::error("Drawing failed");
        }

        if(!m_backend.deactivate_shader()){
            spdlog::error("Failed to deactivate shader");
            return false;
        }

        if(!m_backend.unbind_texture()){
            spdlog::error("Failed to unbind texture");
            return false;
        }

        return true;
}


}


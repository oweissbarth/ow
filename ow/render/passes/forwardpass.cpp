#include "ow/render/passes/forwardpass.h"

#include "ow/math/mat4.h"
#include "spdlog/spdlog.h"

#include <span>

namespace ow::render {


struct ObjectData{
    math::Mat4f modelMatrix;
    math::Mat4f modelViewProjectionMatrix;
    math::Mat4f normalMatrix;
};

ForwardPass::ForwardPass(const ow::render::RenderBackend& backend, const std::vector<ow::render::Batch>& batches)
: m_backend(backend)
, m_batches(batches)
{

    const auto opt_uniform_buffer = m_backend.create_uniform_buffer(sizeof(ObjectData));
    if(!opt_uniform_buffer.has_value()){
        spdlog::error("Failed to create uniform buffer");
        return;
    }
    m_object_uniform_buffer = opt_uniform_buffer.value();

}

bool ForwardPass::execute(const FrameData& frameData) {

    

    for(const auto& batch: m_batches){

        math::Mat4f modelMatrix = batch.modelMatrix;
        math::Mat4f modelViewProjectionMatrix = frameData.projectionMatrix * frameData.viewMatrix * modelMatrix;
        math::Mat3f normalMatrix = (modelMatrix).toMat3().inverse().transpose();

        ObjectData objectData{
            .modelMatrix = modelMatrix,
            .modelViewProjectionMatrix = modelViewProjectionMatrix,
            .normalMatrix = math::Mat4f(normalMatrix)
        };

        if(!m_backend.update_uniform_buffer(m_object_uniform_buffer, std::span(reinterpret_cast<std::byte*>(&objectData), sizeof(ObjectData)))){
            spdlog::error("Failed to update uniform buffer");
            return false;
        }

        if(!m_backend.bind_uniform_buffer(m_object_uniform_buffer, 1)){
            spdlog::error("Failed to bind uniform buffer");
            return false;
        }


        if(!m_backend.activate_shader(batch)){
            spdlog::error("Failed to activate shader");
            return false;
        }
        // Material
        if(!m_backend.set_uniform(batch.shader_ref, Uniform<float>("albedo", batch.mesh.material->albedo))){
            spdlog::error("Failed to set albedo uniform");
            return false;
        }

        if(!m_backend.set_uniform(batch.shader_ref, Uniform<float>("roughness", batch.mesh.material->roughness))){
            spdlog::error("Failed to set roughness uniform");
            return false;
        }

        if(!m_backend.set_uniform(batch.shader_ref, Uniform<float>("metallic", batch.mesh.material->metallic))){
            spdlog::error("Failed to set metallic uniform");
            return false;
        }

        if(!m_backend.set_uniform(batch.shader_ref, Uniform<float>("emission", batch.mesh.material->emissive))){
            spdlog::error("Failed to set emission uniform");
            return false;
        }

        if(!m_backend.draw(batch)) [[unlikely]]{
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
    }

    if(!m_backend.unbind_uniform_buffer(1)){
        spdlog::error("Failed to bind uniform buffer");
        return false;
    }
    return true;
}
}
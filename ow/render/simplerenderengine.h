#pragma once

#include "ow/render/batchingStrategy.h"
#include "ow/render/framebuffer.hpp"
#include "ow/render/passes/forwardpass.h"
#include "ow/render/passes/postprocpass.h"
#include "ow/render/passes/renderpass.h"
#include "ow/render/renderengine.h"
#include "ow/render/texture.hpp"
#include "ow/render/uniformbuffer.h"


#include <memory>
#include <vector>
#include <unordered_map>

namespace ow::render {


class SimpleRenderEngine: public RenderEngine{
    public:
        explicit SimpleRenderEngine(const RenderBackend& backend);
        bool init() override;
        bool register_object(const cg::Object& object) override;
        bool prepare_render() override;
        bool set_exposure(float exposure);
        bool set_environment_map(const cg::Image& environmentMap);
        bool render(const math::Mat4f& viewMatrix, const math::Mat4f& projectionMatrix, const math::Vec3f& cameraPosition, int width, int height) override;
        [[nodiscard]] std::vector<DebugInfo> get_debug_info() const override;
        bool shutdown() override;

    private:
        std::vector<Batch> m_batches;
        Batch m_environmentMapBatch;
        Texture m_environmentMapTexture;
        Texture m_irradianceMapTexture;
        Texture m_prefilteredEnvMapTexture;
        Texture m_brdfLUTTexture;
        Framebuffer m_hdrColorBuffer;
        
        std::unique_ptr<ForwardPass> m_geometryPass;
        std::unique_ptr<PostProcPass> m_postprocPass;
        UniformBuffer m_frameUniformBuffer;

        std::shared_ptr<BatchingStrategy> m_batchingStrategy;
        float m_exposure = 0;

        int m_width = 0;
        int m_height = 0;

        std::unordered_map<std::string, DebugInfo> m_debugInfo;

};
}
#pragma once

#include "ow/render/passes/renderpass.h"
#include "ow/render/renderingbackend.h"
#include "ow/render/texture.hpp"

#include <optional>

namespace ow::render{
    class SpecularIBLPrePass: public RenderPass{
        public:
            SpecularIBLPrePass(const RenderBackend& backend, const Texture& environmentMap);
            bool execute(const FrameData& frameData) override;

            std::optional<Texture> prefilteredEnvMap() const;

            std::optional<Texture> brdfLUT() const;

        private:
            const RenderBackend& m_backend;
            Texture m_environmentMap;
            std::optional<Texture> m_prefilteredEnvMap;
            std::optional<Texture> m_brdflut;
    };
}
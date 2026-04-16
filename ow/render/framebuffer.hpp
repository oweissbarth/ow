#pragma once

#include "ow/render/texture.hpp"

#include <vector>
#include <optional>
#include <cstdint>

namespace ow::render {
    enum class AttachmentSourceKind{
        Owned,
        External
    };


    struct AttachmentSpec{
        Texture::StorageFormat format;
        bool sampleable;
        AttachmentSourceKind source = AttachmentSourceKind::Owned;
    };

    struct FramebufferSpec{
        unsigned int width;
        unsigned int height;
        std::vector<AttachmentSpec> color_attachments;
        std::optional<AttachmentSpec> depth_attachment;

    };

    struct Framebuffer{
        uint32_t framebuffer_ref;
        std::vector<Texture> color_attachments;
        std::optional<Texture> depth_attachment;
        uint32_t width;
        uint32_t height;
    };

};
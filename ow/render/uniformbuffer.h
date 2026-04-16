#pragma once

#include <cstdint>
#include <cstddef>


namespace ow::render{
    struct UniformBuffer{
        uint32_t buffer_ref;
        size_t size;
        size_t binding_point;
    };


}
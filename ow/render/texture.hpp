#pragma once

#include <cstdint>

namespace ow::render {


struct Texture {
enum class Format{
    RGBA16F,
    RGB16F
};

enum class Type{
    TEXTURE_CUBEMAP,
    TEXTURE_2D
};

enum class Parameter{
    MIN_FILTER,
    MAG_FILTER,
    WRAP_S,
    WRAP_T,
    WRAP_R
};

enum class ParameterValue{
    LINEAR,
    NEAREST,
    CLAMP_TO_EDGE,
};


Format format;
Type type;
uint32_t texture_ref;


};

}
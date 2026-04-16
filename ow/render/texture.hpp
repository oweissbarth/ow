#pragma once

#include <cstdint>

namespace ow::render {


struct Texture {
enum class StorageFormat{
    RGBA16F,
    RGB16F,
    DEPTH24
};

enum class Target{
    TEXTURE_CUBEMAP,
    TEXTURE_2D
};

enum class DataType{
    FLOAT,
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
    LINEAR_MIPMAP_LINEAR
};


StorageFormat format;
Target target;
DataType type;
uint32_t texture_ref;
std::size_t width;
std::size_t height;


};

}
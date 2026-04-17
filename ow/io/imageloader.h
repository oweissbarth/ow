#pragma once

#include "ow/cg/image.h"

namespace ow::io::ImageLoader {
cg::Image<cg::PixelF32> load(const std::string& path);
}
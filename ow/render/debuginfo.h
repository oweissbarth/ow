#pragma once

#include <any>
#include <string>

namespace ow::render {

struct DebugInfo {
  std::string name;
  std::any data;
};
};  // namespace ow::render
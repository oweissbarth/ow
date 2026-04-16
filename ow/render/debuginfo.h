#pragma once


#include <string>
#include <any>

namespace ow::render {

    struct DebugInfo{
        std::string name;
        std::any data;
    };
};
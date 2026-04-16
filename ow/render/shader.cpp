#include "shader.h"
#include "ow/utils/fileio.h"
#include <spdlog/spdlog.h>

namespace ow::render{
    Shader Shader::from_files(std::vector<std::string> vertex_shader, std::vector<std::string> fragment_shader) {
        std::string vertex_shader_str;
        std::string fragment_shader_str;

        for (const auto& path : vertex_shader) {
            spdlog::info("reading vertex shader from {}", path);
            const auto file_contents = utils::read_file(path);
            if(!file_contents.has_value()){
                spdlog::error("failed to read file {}", path);
                continue;
            }
            vertex_shader_str += file_contents.value() + "\n";
        }

        for (const auto& path : fragment_shader) {
            spdlog::info("reading fragment shader from {}", path);
            const auto file_contents = utils::read_file(path);
            if(!file_contents.has_value()){
                spdlog::error("failed to read file {}", path);
                continue;
            }
            fragment_shader_str += file_contents.value() + "\n";
        }

        return {vertex_shader_str, fragment_shader_str};
    }
}
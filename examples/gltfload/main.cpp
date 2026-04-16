#include "ow/io/gltf.h"
#include <memory>
#include <spdlog/spdlog.h>

using namespace ow;

int main(int argc, char** argv){
    if(argc != 2){
        spdlog::error("Usage: {} <path>", argv[0]);
        return 1;
    }
    auto scene = io::GLTFLoader::load(std::string(argv[1]));
}
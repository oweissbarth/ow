file(GLOB owexampleloadgltf_SRC
     "*.cpp"
)

find_package(spdlog REQUIRED)

add_executable(owexampleloadgltf ${owexampleloadgltf_SRC})
target_include_directories(owexampleloadgltf PUBLIC ${PROJECT_SOURCE_DIR}/)
target_link_libraries(owexampleloadgltf ow spdlog::spdlog)
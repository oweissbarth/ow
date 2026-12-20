set(CURRENT_TARGET owexampleviewer)

find_package(imgui REQUIRED)
find_package(SDL3 REQUIRED)
find_package(glad REQUIRED)
find_package(spdlog REQUIRED)

file(GLOB ${CURRENT_TARGET}_SRC
     "*.cpp"
)

list(APPEND ${CURRENT_TARGET}_SRC ../application/SDLWindowBackend.cpp)

add_executable(${CURRENT_TARGET} ${${CURRENT_TARGET}_SRC})
target_include_directories(${CURRENT_TARGET} PUBLIC ${PROJECT_SOURCE_DIR}/)
target_include_directories(${CURRENT_TARGET} PUBLIC ../imgui/bindings)
target_link_libraries(${CURRENT_TARGET} ow imguibindings imgui::imgui SDL3::SDL3 glad::glad spdlog::spdlog)
target_compile_definitions(${CURRENT_TARGET} PUBLIC IMGUI_IMPL_OPENGL_LOADER_GLAD)

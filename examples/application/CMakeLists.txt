set(CURRENT_TARGET windowbackends)

find_package(imgui REQUIRED)
find_package(SDL3 REQUIRED)
find_package(glad REQUIRED)
find_package(spdlog REQUIRED)

file(GLOB ${CURRENT_TARGET}_SRC
     "*.cpp"
)

add_library(${CURRENT_TARGET} ${${CURRENT_TARGET}_SRC})
target_include_directories(${CURRENT_TARGET} PUBLIC ${PROJECT_SOURCE_DIR}/)
target_include_directories(${CURRENT_TARGET} PUBLIC ../imgui/bindings)
target_link_libraries(${CURRENT_TARGET} imguibindings imgui::imgui SDL3::SDL3 glad::glad spdlog::spdlog)
target_compile_definitions(${CURRENT_TARGET} PUBLIC IMGUI_IMPL_OPENGL_LOADER_GLAD)

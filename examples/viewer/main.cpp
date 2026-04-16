#include "ow/cg/image.h"
#include "ow/cg/mesh.h"
#include "ow/cg/object.h"
#include "ow/interactive/camera_controller.h"
#include "ow/interactive/sdl2_input_handler.h"
#include "ow/io/gltf.h"
#include "ow/io/imageloader.h"
#include "ow/math/utils.h"
#include "ow/math/vec3.h"
#include "ow/render/openglrenderbackend.h"
#include "ow/render/quadrenderengine.h"
#include "ow/render/simplerenderengine.h"

#include "examples/application/SDLWindowBackend.hpp"

#include <GL/gl.h>
#include <memory>
#include <spdlog/spdlog.h>


#include <glad/gl.h>

#include <imgui.h>
#include "imgui_impl_opengl3.h"

using namespace ow;


int main(int argc, char** argv)
{
    if(argc != 3){
        spdlog::error("Usage: {} <path> <environment>", argv[0]);
        return 1;
    }

    SDLWindowBackend app;

    constexpr int screen_width = 1280;
    constexpr int screen_height = 720;

    if(!app.initialize_window(screen_width, screen_height)){
        spdlog::error("Failed to initialize window");
        return 1;
    }

    auto scene = io::GLTFLoader::load(std::string(argv[1]));

    const render::OpenGLRenderBackend backend{};
    if(!backend.init()){
        spdlog::error("Failed to initialize OpenGL backend");
        return 1;
    }
    render::SimpleRenderEngine engine(backend);

    render::QuadRenderEngine quad_engine(backend);

    for(const auto& object: scene->objects()){
        engine.register_object(*object);
    }

    auto environmentMap = io::ImageLoader::load(std::string(argv[2]));
    if(!engine.set_environment_map(environmentMap)){
        spdlog::error("failed to set environment map");
        return 1;
    }

    if(!quad_engine.set_image(environmentMap)){
        spdlog::error("failed to set quad image");
        return 1;
    }

    if(!engine.prepare_render()){
        spdlog::error("failed to prepare rendering");
        return 1;
    }

    if(!quad_engine.prepare_render()){
        spdlog::error("failed to prepare quad rendering");
        return 1;
    }

    WindowBackend::WindowSize size = app.get_window_size();
    if(!backend.setup_viewport(0, 0, size.width, size.height)){
        spdlog::error("Failed to setup viewport");
        return 1;
    }

    float aspect_ratio = static_cast<float>(size.width) / static_cast<float>(size.height);
    constexpr float fov_degrees = 45.0F;
    float fov_radians = math::radians(fov_degrees);
    
    constexpr float near_plane = 0.1F;
    constexpr float far_plane = 100.F;
    math::Mat4f viewMatrix  = math::Mat4f::identity();
    math::Mat4f projectionMatrix = math::Mat4f::perspective(fov_radians, aspect_ratio, near_plane, far_plane);
    auto controller = std::make_shared<interaction::TurntableCameraController>();

    interaction::SDL2InputHandler input_handler{};

    input_handler.register_listener(controller);

    float exposure = 0.F;
    bool should_quit = false;
    while (!should_quit)
    {
        glClearColor(0, 0, 0, 1);
        glClear(GL_COLOR_BUFFER_BIT);
        glEnable(GL_DEPTH_TEST);
        app.process_events();
        should_quit = app.should_quit();

        app.new_frame();

        interaction::View view = controller->view();

        viewMatrix = view.toMat4();
        auto invViewMatrix = viewMatrix.inverse();
        math::Vec3f camPos{};
        camPos.x = invViewMatrix(3, 0);
        camPos.y = invViewMatrix(3, 1);
        camPos.z = invViewMatrix(3, 2);

        engine.set_exposure(exposure);

        engine.render(viewMatrix, projectionMatrix, camPos, size.width, size.height);

        //quad_engine.render(viewMatrix, projectionMatrix, camPos);

        const auto debugInfo = engine.get_debug_info();

        // render your GUI
        ImGui::Begin("Demo window");
        ImGui::SliderFloat("Exposure", &exposure, -10, 10);

        ImGui::Separator();
        for(const auto& info: debugInfo){
            if(info.data.type() == typeid(float)){
                ImGui::Text("%s: %.2f ms", info.name.c_str(), std::any_cast<float>(info.data));
            }
            if(info.data.type() == typeid(render::Texture)){
                ImGui::Text("%s:", info.name.c_str());
                auto t = std::any_cast<render::Texture>(info.data);
                ImGui::Image(t.texture_ref, ImVec2(512, 512*3/4), ImVec2(0, 1), ImVec2(1, 0));
            }
        }
        ImGui::End();

        // Render dear imgui into screen
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        app.swap_buffers();
    }

    app.shutdown();

    return 0;
}

import os

from conan import ConanFile
from conan.errors import ConanInvalidConfiguration
from conan.tools.cmake import cmake_layout
from conan.tools.files import copy


class ImGuiExample(ConanFile):
    settings = "os", "compiler", "build_type", "arch"
    generators = "CMakeDeps", "CMakeToolchain"
    options = {
        "with_x11": [True, False],
        "with_wayland": [True, False],
    }
    default_options = {
        "with_x11": False,
        "with_wayland": True,
    }

    def config_options(self):
        # Window system backends only exist on Linux
        if self.settings.os != "Linux":
            del self.options.x11
            del self.options.wayland

    def requirements(self):
        self.requires("tinygltf/3.1.0")
        self.requires("pcg-cpp/cci.20220409")
        self.requires("glad/2.0.8")
        self.requires("sdl/3.4.16")
        self.requires("imgui/1.93.1")
        self.requires("catch2/3.16.1")
        self.requires("glm/1.0.3")
        self.requires("spdlog/1.17.0")
        self.requires("stb/cci.20261021", force=True)

        # Previous versions don't build with newer c++ standards
        self.requires("libiconv/1.19", override=True)

    def configure(self):
        if self.settings.os == "Linux" and not (self.options.with_x11 or self.options.with_wayland):
            raise ConanInvalidConfiguration("At least one of the options 'with_x11' and 'with_wayland' must be enabled")

        self.options["glad"].gl_profile = "core"
        self.options["glad"].gl_version = "4.6"
        self.options["glad"].spec = "gl"
        self.options["glad"].no_loader = False

        self.options["sdl"].pulse = False
        self.options["sdl"].alsa = False
        self.options["sdl"].opengles = False
        if self.settings.os == "Linux":
            x11 = bool(self.options.with_x11)
            self.options["sdl"].x11 = x11
            self.options["sdl"].wayland = bool(self.options.with_wayland)

            # Keep the transitive dependencies from pulling in X11 when it is disabled
            self.options["pulseaudio"].with_x11 = x11
            self.options["xkbcommon"].with_x11 = x11
            self.options["pango"].with_xft = x11
            self.options["cairo"].with_xcb = x11
            self.options["cairo"].with_xlib = x11
            self.options["cairo"].with_xlib_xrender = x11

    def generate(self):
        copy(self, "*SDL3*", os.path.join(self.dependencies["imgui"].package_folder,
            "res", "bindings"), os.path.join(self.source_folder, "examples/imgui/imgui/bindings"))
        copy(self, "*opengl3*", os.path.join(self.dependencies["imgui"].package_folder,
            "res", "bindings"), os.path.join(self.source_folder, "examples/imgui/imgui/bindings"))


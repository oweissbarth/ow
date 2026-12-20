file(GLOB owinteractive_SRC
     "*.cpp"
)

list(REMOVE_ITEM owinteractive_SRC sdl3_input_handler.cpp sdl3_input_handler.hpp)

add_library(owinteractive ${owinteractive_SRC})
target_include_directories(owinteractive PUBLIC ${PROJECT_SOURCE_DIR})
find_package(SDL3 REQUIRED)
target_link_libraries(owinteractive owmath glfw)

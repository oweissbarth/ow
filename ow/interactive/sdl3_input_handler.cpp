#include "sdl3_input_handler.h"
#include <SDL3/SDL_events.h>
#include <iostream>
#include "camera_controller.h"
#include "ow/interactive/camera_controller.h"

namespace ow::interaction {

bool MyEventFunction(void* userdata, SDL_Event* event) {
  auto handler = static_cast<SDL3InputHandler*>(userdata);
  switch (event->type) {
    case SDL_EVENT_MOUSE_MOTION:
      handler->setMousePosition(math::Vec2f(event->motion.x, event->motion.y));
      break;
    // Handle mouse wheel scroll
    case SDL_EVENT_MOUSE_WHEEL:
      handler->setMouseScroll(event->wheel.y);
      break;
    // Handle mouse button press
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
      switch (event->button.button) {
        case SDL_BUTTON_LEFT:
          handler->setMouseButton(MouseButton::LEFT);
          break;
        case SDL_BUTTON_RIGHT:
          handler->setMouseButton(MouseButton::RIGHT);
          break;
        case SDL_BUTTON_MIDDLE:
          handler->setMouseButton(MouseButton::MIDDLE);
          break;
        default:
          handler->setMouseButton(MouseButton::NONE);
          break;
      }
      break;
    // Handle mouse button release
    case SDL_EVENT_MOUSE_BUTTON_UP:
      handler->setMouseButton(MouseButton::NONE);
      break;
  };
  return true;
}

SDL3InputHandler::SDL3InputHandler() {
  SDL_AddEventWatch(MyEventFunction, this);
}

SDL3InputHandler::~SDL3InputHandler() {
  SDL_RemoveEventWatch(MyEventFunction, this);
}

void SDL3InputHandler::setMousePosition(math::Vec2f pos) {
  m_cur_pos = pos;
  for (auto& listener : m_listeners) {
    listener->mouseMoveEvent(MouseMoveEvent{pos, m_mouse_button, m_modifier});
  }
}

void SDL3InputHandler::setMouseScroll(float delta) {
  for (auto& listener : m_listeners) {
    listener->mouseScrollEvent(MouseScrollEvent{delta});
  }
}

void SDL3InputHandler::setMouseButton(MouseButton button) {
  m_mouse_button = button;
}

void SDL3InputHandler::register_listener(
    std::shared_ptr<CameraController> listener) {
  m_listeners.push_back(listener);
}

}  // namespace ow::interaction
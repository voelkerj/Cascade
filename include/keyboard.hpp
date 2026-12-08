#ifndef CASCADE_KEYBOARD_H
#define CASCADE_KEYBOARD_H

#include "system.hpp"
// #include "components.hpp"

namespace Cascade
{
  class Game;

  class Keyboard : public Cascade::System::System
  {
  public:
    using System::System;

    void Load() override {};
    void Update() override;
    void Cleanup() override {};

    bool WasPressed(const SDL_Scancode& key);
    bool WasReleased(const SDL_Scancode& key);
    bool IsHeld(const SDL_Scancode& key);

  private:
    SDL_Event m_events[32];
    int m_event_count{0};

    std::map<SDL_Scancode, bool> m_pressed_keys;
    std::map<SDL_Scancode, bool> m_released_keys;
    std::map<SDL_Scancode, bool> m_held_keys;

    void HandleKeyboardEvent(SDL_Event event);
  };
}

#endif
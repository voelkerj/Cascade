#ifndef CASCADE_KEYBOARD_H
#define CASCADE_KEYBOARD_H

#include <map>

#include "../external/entt/entt.hpp"
#include "../external/SDL/include/SDL3/SDL.h"

#include "components.hpp"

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

    std::map<SDL_Scancode, bool> m_pressed_keys;
    std::map<SDL_Scancode, bool> m_released_keys;
    std::map<SDL_Scancode, bool> m_held_keys;

    bool WasPressed(const SDL_Scancode& key);
    bool WasReleased(const SDL_Scancode& key);
    bool IsHeld(const SDL_Scancode& key);

  private:
    SDL_Event m_event;

    void HandleKeyboardEvent(SDL_Event event);
  };
  
  // class Keyboard
  // {
  // public:
  //   Keyboard() {};
  //   ~Keyboard() {};

  //   void StartFrame(entt::registry &registry, int screen_width, int screen_height);

  //   void HandleKeyboardEvent(SDL_Event event);
  //   void HandleMouseEvent(SDL_Event event, entt::registry &registry, int screen_width, int screen_height);
  //   bool MouseWithinUIElement(UIElement ui_element, int screen_width, int screen_height);

  //   void UpdateUIElements(entt::registry &registry, int screen_width, int screen_height);

  //   bool WasPressed(const SDL_Scancode &key);
  //   bool WasReleased(const SDL_Scancode &key);
  //   bool IsHeld(const SDL_Scancode &key);

  //   std::vector<float> GetMouseCoords();    

  // private:
  //   Cascade::Game &m_game;

  //   std::map<SDL_Scancode, bool> m_pressed_keys;
  //   std::map<SDL_Scancode, bool> m_released_keys;
  //   std::map<SDL_Scancode, bool> m_held_keys;
  // };
}

#endif
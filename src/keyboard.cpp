#include "../include/keyboard.hpp"
#include "../include/game.hpp"

void Cascade::Keyboard::Update()
{
  m_pressed_keys.clear();
  m_released_keys.clear();

  while (SDL_PollEvent(&m_event))
  {
    if (m_event.type == SDL_EVENT_KEY_DOWN || m_event.type == SDL_EVENT_KEY_UP)
    {
      HandleKeyboardEvent(m_event);
    }
  }
}

void Cascade::Keyboard::HandleKeyboardEvent(SDL_Event event)
{
  if (event.type == SDL_EVENT_KEY_DOWN) {
    m_pressed_keys[event.key.scancode] = true;
    m_held_keys[event.key.scancode]    = true;
  }
  if (event.type == SDL_EVENT_KEY_UP) {
    m_held_keys[event.key.scancode]     = false;
    m_released_keys[event.key.scancode] = true;
  }
}

bool Cascade::Keyboard::WasPressed(const SDL_Scancode& key)
{
  return m_pressed_keys[key];
}

bool Cascade::Keyboard::WasReleased(const SDL_Scancode& key)
{
  return m_released_keys[key];
}

bool Cascade::Keyboard::IsHeld(const SDL_Scancode& key)
{
  return m_held_keys[key];
}
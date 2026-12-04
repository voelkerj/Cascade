#include "../include/mouse.hpp"
#include "../include/events.hpp"
#include "../include/game.hpp"

void Cascade::Mouse::Load()
{
  m_game.GetSystem<Cascade::Events>("events")->AddEvent("left_click");
  m_game.GetSystem<Cascade::Events>("events")->AddEvent("right_click");
  m_game.GetSystem<Cascade::Events>("events")->AddEvent("middle_click");
}
void Cascade::Mouse::Update()
{
  SDL_GetMouseState(&m_mouse_coords[0], &m_mouse_coords[1]);

  while (SDL_PollEvent(&m_event))
  {
    if (m_event.type == SDL_EVENT_MOUSE_BUTTON_DOWN || m_event.type == SDL_EVENT_MOUSE_BUTTON_UP)
    {
      HandleMouseEvent(m_event);
    }
  }
}

void Cascade::Mouse::HandleMouseEvent(SDL_Event event)
{
  if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN)
  {
    if (event.button.button == SDL_BUTTON_LEFT)
    {
      m_left_down = true;
      m_last_down_ticks[0] = SDL_GetTicks();
    }
    if (event.button.button == SDL_BUTTON_MIDDLE)
    {
      m_middle_down = true;
      m_last_down_ticks[1] = SDL_GetTicks();
    }
    if (event.button.button == SDL_BUTTON_RIGHT)
    {
      m_right_down = true;
      m_last_down_ticks[2] = SDL_GetTicks();
    }
  }

  if (event.type == SDL_EVENT_MOUSE_BUTTON_UP)
  {
    if (event.button.button == SDL_BUTTON_LEFT)
    {
      m_left_down = false;
      m_current_ticks = SDL_GetTicks();

      if (m_last_down_ticks[0] - m_current_ticks >= m_click_delay[0])
      {
        m_game.GetSystem<Events>("events")->TriggerEvent("left_click");
      }
    }
    if (event.button.button == SDL_BUTTON_MIDDLE)
    {
      m_middle_down = false;
      m_current_ticks = SDL_GetTicks();

      if (m_last_down_ticks[1] - m_current_ticks >= m_click_delay[1])
      {
        m_game.GetSystem<Events>("events")->TriggerEvent("middle_click");
      }
    }
    if (event.button.button == SDL_BUTTON_RIGHT)
    {
      m_right_down = false;
      m_current_ticks = SDL_GetTicks();

      if (m_last_down_ticks[2] - m_current_ticks >= m_click_delay[2])
      {
        m_game.GetSystem<Events>("events")->TriggerEvent("right_click");
      }
    }
  }
}

std::vector<float> Cascade::Mouse::GetMouseCoords()
{
  return {m_mouse_coords[0], m_mouse_coords[1]};
}
 #include "../include/mouse.hpp"
#include "../include/events.hpp"
#include "../include/game.hpp"

void Cascade::Mouse::Load()
{
  m_game.GetSystem<Cascade::Events>()->AddEvent("left_click");
  m_game.GetSystem<Cascade::Events>()->AddEvent("right_click");
  m_game.GetSystem<Cascade::Events>()->AddEvent("middle_click");
}
void Cascade::Mouse::Update()
{
  // Resolve click events from last frame
  // The assumption is that if we got back here without anything resolving the click(s), 
  // then some empty space or invalid location not claimed by any system was clicked.
  // While events are allowed to persist unresolved for multiple frames, clicks are 
  // generally something that needs to be resolved right away.
  m_game.GetSystem<Events>()->ResolveEvent("left_click");
  m_game.GetSystem<Events>()->ResolveEvent("middle_click");
  m_game.GetSystem<Events>()->ResolveEvent("right_click");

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
    m_current_ticks = SDL_GetTicks();

    if (event.button.button == SDL_BUTTON_LEFT)
    {
      m_left_down = false;

      if (m_last_down_ticks[0] - m_current_ticks >= m_click_delay[0])
      {
        m_game.GetSystem<Events>()->TriggerEvent("left_click");
      }
    }
    if (event.button.button == SDL_BUTTON_MIDDLE)
    {
      m_middle_down = false;

      if (m_last_down_ticks[1] - m_current_ticks >= m_click_delay[1])
      {
        m_game.GetSystem<Events>()->TriggerEvent("middle_click");
      }
    }
    if (event.button.button == SDL_BUTTON_RIGHT)
    {
      m_right_down = false;

      if (m_last_down_ticks[2] - m_current_ticks >= m_click_delay[2])
      {
        m_game.GetSystem<Events>()->TriggerEvent("right_click");
      }
    }
  }
}

std::vector<float> Cascade::Mouse::GetMouseCoords()
{
  return {m_mouse_coords[0], m_mouse_coords[1]};
}
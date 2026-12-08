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

  SDL_PumpEvents();

  m_event_count = SDL_PeepEvents(m_events, (int)SDL_arraysize(m_events), SDL_GETEVENT, SDL_EVENT_MOUSE_BUTTON_DOWN, SDL_EVENT_MOUSE_BUTTON_UP);

  for (int event_idx = 0; event_idx < m_event_count; event_idx++)
  {
    HandleMouseEvent(m_events[event_idx]);
  }

  m_event_count = 0;
}

void Cascade::Mouse::HandleMouseEvent(SDL_Event event)
{
  if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN)
  {
    if (event.button.button == SDL_BUTTON_LEFT)
    {
      m_left_down = true;
    }

    if (event.button.button == SDL_BUTTON_MIDDLE)
    {
      m_middle_down = true;
    }

    if (event.button.button == SDL_BUTTON_RIGHT)
    {
      m_right_down = true;
    }
  }

  if (event.type == SDL_EVENT_MOUSE_BUTTON_UP)
  {
    if (event.button.button == SDL_BUTTON_LEFT)
    {
      m_left_down = false;
      m_game.GetSystem<Events>()->TriggerEvent("left_click");
    }

    if (event.button.button == SDL_BUTTON_MIDDLE)
    {
      m_middle_down = false;
      m_game.GetSystem<Events>()->TriggerEvent("middle_click");      
    }

    if (event.button.button == SDL_BUTTON_RIGHT)
    {
      m_right_down = false;
      m_game.GetSystem<Events>()->TriggerEvent("right_click");
    }
  }
}

std::vector<float> Cascade::Mouse::GetMouseCoords()
{
  return {m_mouse_coords[0], m_mouse_coords[1]};
}
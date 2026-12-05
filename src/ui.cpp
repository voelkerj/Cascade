#include "../include/ui.hpp"
#include "../include/mouse.hpp"
#include "../include/game.hpp"
#include "../include/events.hpp"
#include "../include/graphics.hpp"

void Cascade::UI::Update()
{
  auto view = m_game.GetRegistry().view<UIElement>();

  for (auto [entity, ui_element] : view.each())
  {
    if (MouseWithinUIElement(ui_element, m_game.GetSystem<Graphics>("graphics")->GetScreenWidth(), m_game.GetSystem<Graphics>("graphics")->GetScreenHeight()))
    {
      // Reset from previous frame
      ui_element.click_type[0] = false;
      ui_element.click_type[1] = false;
      ui_element.click_type[2] = false;

      // Hover is true
      ui_element.hover = true;

      // Check clicks
      if (!m_game.GetSystem<Events>("events")->IsResolved("left_click"))
      {
        ui_element.click_type[0] = true;
        m_game.GetSystem<Events>("events")->ResolveEvent("left_click");
      }

      if (!m_game.GetSystem<Events>("events")->IsResolved("middle_click"))
      {
        ui_element.click_type[1] = true;
        m_game.GetSystem<Events>("events")->ResolveEvent("middle_click");
      }

      if (!m_game.GetSystem<Events>("events")->IsResolved("right_click"))
      {
        ui_element.click_type[2] = true;
        m_game.GetSystem<Events>("events")->ResolveEvent("right_click");
      }
    }    
  }
}

bool Cascade::UI::MouseWithinUIElement(UIElement ui_element, int screen_width, int screen_height)
{
  std::vector<float> mouse_coords = m_game.GetSystem<Mouse>("mouse")->GetMouseCoords();

  if (!ui_element.use_WCS)
  {
    return (mouse_coords[0] >= ui_element.position[0] * screen_width - ui_element.size[0] / 2) &&
           (mouse_coords[0] <= ui_element.position[0] * screen_width + ui_element.size[0] / 2) &&
           (mouse_coords[1] >= ui_element.position[1] * screen_height - ui_element.size[1] / 2) &&
           (mouse_coords[1] <= ui_element.position[1] * screen_height + ui_element.size[1] / 2);
  }
  else
  {
    std::vector<float> point_WCS = {ui_element.position[0], ui_element.position[1]};
    std::vector<float> point_PCS = m_game.GetSystem<Graphics>("graphics")->WCS2PCS(point_WCS);
    std::vector<float> point_SDL = m_game.GetSystem<Graphics>("graphics")->PCS2SDL(point_PCS);

    return (mouse_coords[0] >= point_SDL[0]) &&
           (mouse_coords[0] <= point_SDL[0] + ui_element.size[0]) &&
           (mouse_coords[1] >= point_SDL[1]) &&
           (mouse_coords[1] <= point_SDL[1] + ui_element.size[1]);
  }
}

bool Cascade::UI::WasClicked(entt::entity entity, int mouse_button)
{
  UIElement& ui_element = m_game.GetRegistry().get<UIElement>(entity);
  return ui_element.click_type[mouse_button];
}

void Cascade::UI::SetHoverAnimation(entt::entity button, std::string animation_name)
{
  if (auto ui_element = m_game.GetRegistry().try_get<UIElement>(button))
  {
    ui_element->hover_animation = animation_name;
    return;
  }

  std::cerr << "Cannot set hover animation, not a UI element!\n";
  exit(1);
}

void Cascade::UI::SetClickAnimation(entt::entity button, std::string animation_name)
{
  if (auto ui_element = m_game.GetRegistry().try_get<UIElement>(button))
  {
    ui_element->click_animation = animation_name;
    return;
  }

  std::cerr << "Cannot set click animation, not a UI element!\n";
  exit(1);
}
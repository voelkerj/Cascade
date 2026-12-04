#ifndef CASCADE_UI_H
#define CASCADE_UI_H

#include "system.hpp"

namespace Cascade
{
  class UI : public Cascade::System::System
  {
  public:
    using System::System;

    void Load() override {};
    void Update() override;
    void Cleanup() override {};

    bool WasClicked(entt::entity, int mouse_button);
  
  private:
    bool MouseWithinUIElement(UIElement ui_element, int screen_width, int screen_height);
  };
}

#endif
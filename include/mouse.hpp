#ifndef CASCADE_MOUSE_H
#define CASCADE_MOUSE_H

#include "system.hpp"

namespace Cascade
{
  class Mouse : public Cascade::System::System
  {
  public:
    using System::System;

    void Load() override;
    void Update() override;
    void Cleanup() override {};

    std::vector<float> GetMouseCoords();

    private:
    void HandleMouseEvent(SDL_Event event);

    SDL_Event m_event;

    bool m_left_down{false};
    bool m_middle_down{false};
    bool m_right_down{false};

    float m_mouse_coords[2]; // SDL coordinate system

    unsigned int m_current_ticks;
    unsigned int m_last_down_ticks[3]{0, 0, 0}; // [ms], left, middle, right
    int m_click_delay[3]{1250, 1250, 1250}; // [ms], left, middle, right
    // unsigned int m_click_cooldown{150};
  };
}

#endif
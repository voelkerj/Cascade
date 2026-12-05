#ifndef CASCADE_SYSTEM_H
#define CASCADE_SYSTEM_H

// This file houses the base system class and some baked-in systems

#include "../external/entt/entt.hpp"
#include "../external/SDL/include/SDL3/SDL.h"
#include "../external/SDL_ttf/include/SDL3_ttf/SDL_ttf.h"
#include "../external/SDL_image/include/SDL3_image/SDL_image.h"

#include "components.hpp"

namespace Cascade
{
  class Game;
  
  class System
  {
  public:
    System() = delete;

    System(Cascade::Game &cascade) : m_game(cascade) {};
    virtual void Load() = 0;
    virtual void Update() = 0;
    virtual void Cleanup() = 0;

    int m_priority{0};

    protected:
    Cascade::Game &m_game;
  };

  struct Camera
  {
    // Unrotated World Coordinates X & Y of Camera's origin point (center of screen)
    std::vector<float> pos_uWCS{0, 0};
    float zoom{1}; // Camera zoom factor. Ratio of pixels per world unit.
  };

  // Shared, read-only animation definition
  struct Animation
  {
    int update_interval; // milliseconds
    std::vector<SDL_FRect> frames;
    std::string sprite_sheet;
    int offset[2]{0, 0};
  };
}

#endif
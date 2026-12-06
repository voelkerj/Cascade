#ifndef CASCADE_PHYSICS_HPP
#define CASCADE_PHYSICS_HPP

#include <bitset>

#include "system.hpp"
#include "hexmath.hpp"

namespace Cascade
{
  class Physics : public System
  {
  public:
    using System::System;

    void Load() override {};
    void Update() override {};
    void Cleanup() override {};

    void UpdateCollider(entt::entity entity);
    std::bitset<4> GetAABBCollisions(entt::entity entity_1);

    std::vector<HexMath::Hex> GetObstacleHexes(std::string tile_file, std::vector<int> obstacle_hexes);
  };
}

#endif
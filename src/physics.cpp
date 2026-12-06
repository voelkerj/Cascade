#include "../include/physics.hpp"
#include "../include/game.hpp"
#include "../include/graphics.hpp"

void Cascade::Physics::UpdateCollider(entt::entity entity)
{
  // Make sure this entity has a collider
  if (auto collider = m_game.GetRegistry().try_get<NonRotatingCollider>(entity))
  {
    // Make sure this entity has a state
    if (auto state = m_game.GetRegistry().try_get<State>(entity))
    {
      collider->X = state->X;
      collider->Y = state->Y;
    } else {
      std::cerr << "Requested entity does not have a state!\n";
      exit(1);
    }
  } else {
    std::cerr << "Requested entity does not have a collider!\n";
    exit(1);
  }
}

std::bitset<4> Cascade::Physics::GetAABBCollisions(entt::entity entity_1)
{  
  std::bitset<4> return_value{0000};
  // Make sure this entity has a collider
  if (auto collider_1 = m_game.GetRegistry().try_get<NonRotatingCollider>(entity_1))
  {
    UpdateCollider(entity_1);

    auto view = m_game.GetRegistry().view<NonRotatingCollider>();

    for (auto [entity_2, collider_2] : view.each())
    {
      if (entity_1 != entity_2)
      {
        if (collider_1->X - collider_1->width / 2  < (collider_2.X + collider_2.width / 2) &&   // C1 left wall is to the left of C2 right wall
            collider_1->X + collider_1->width / 2  > (collider_2.X - collider_2.width / 2) &&   // C1 right wall is to the right of C2 left wall
            collider_1->Y + collider_1->height / 2 > (collider_2.Y - collider_2.height / 2) && // C1 bottom wall is below C2 top wall
            collider_1->Y - collider_1->height / 2 < (collider_2.Y + collider_2.height / 2))   // C1 top wall is above C2 bottom wall
        {
          // Collision detected
          
          // Determine X and Y overlap
          float x_overlap = (collider_1->width / 2 + collider_2.width / 2) - std::abs(collider_1->X - collider_2.X);
          float y_overlap = (collider_1->height / 2 + collider_2.height / 2) - std::abs(collider_1->Y - collider_2.Y);

          State& state_1 = m_game.GetRegistry().get<State>(entity_1);

          if (x_overlap < y_overlap)
          {
            // Horizontal Collision
            if (!return_value[0] && collider_1->X > collider_2.X) // West Collision
            {

              return_value[0] = true;
              state_1.X = collider_2.X + collider_2.width / 2 + (collider_1->width / 2);

            } else if (!return_value[1]) { // East Collision

              return_value[1] = true;
              state_1.X = collider_2.X - collider_2.width / 2 - (collider_1->width / 2);

            }
          } else {
            // Vertical Collision
            if (!return_value[2] && collider_1->Y < collider_2.Y) // South Collision
            {

              return_value[2] = true;
              state_1.Y = collider_2.Y - collider_2.height / 2 - (collider_1->height / 2);
              
            } else if (!return_value[3]) { // North Collision

              return_value[3] = true;
              state_1.Y = collider_2.Y + collider_2.height / 2 + (collider_1->height / 2);
              
            }
          }
          UpdateCollider(entity_1);
        }
      }
    }
  } else {
    std::cerr << "Requested entity does not have a collider!\n";
    exit(1);
  }

  return return_value;
}

std::vector<HexMath::Hex> Cascade::Physics::GetObstacleHexes(std::string tile_file, std::vector<int> obstacle_hexes_types)
{
  std::vector<std::vector<int>> tiles = m_game.GetSystem<Graphics>("graphics")->ReadTileFile(tile_file);

  std::vector<HexMath::Hex> obstacle_hexes;

  std::vector<int> hex_coords{0, 0};

  for (int row = 0; row < tiles.size(); row++)
  {
    for (int col = 0; col < tiles[row].size(); col++)
    {
      // Check if this tile value is in the obstacle_hexes vector
      auto it = std::find(obstacle_hexes_types.begin(), obstacle_hexes_types.end(), tiles[row][col]);
      
      // If it is, add this hex to the obstacle hex coords vector
      if (it != obstacle_hexes_types.end())
      {
        // Get Axial Hex coords
        // row and column are "offset" coords
        hex_coords[0] = row;
        hex_coords[1] = col;
        HexMath::offset_oddr_to_axial(hex_coords);
        
        // Append axial coordinates to return vector
        obstacle_hexes.push_back({hex_coords[0], hex_coords[1]});
      }
    }
  }

  return obstacle_hexes;
}
#ifndef HEX_MATH_H
#define HEX_MATH_H

// (Most) functions adapted from: https://www.redblobgames.com/grids/hexagons/

#define SQRT_3 1.73205080757

#include <vector>
#include <cmath>
#include <algorithm>
#include <queue>

#include "geometry.hpp"

namespace HexMath
{
  inline const std::vector<std::vector<int>> axial_direction_vectors = {{1, 0}, {1, -1}, {0, -1}, {-1, 0}, {-1, 1}, {0, 1}};

  class Hex
  {
  public:
    Hex() {};

    Hex(int coord_1, int coord_2)
    {
      coords[0] = coord_1;
      coords[1] = coord_2;
    }

    // We need non-const so we can assign values
    inline int &operator[](int idx)
    {
      if (idx < 0 || idx > 1)
      {
        throw std::out_of_range("Hex index out of range");
      }
      return coords[idx];
    }

    // we need const so this works with the const functors below
    inline int const &operator[](int idx) const
    {
      if (idx < 0 || idx > 1)
      {
        throw std::out_of_range("Hex index out of range");
      }
      return coords[idx];
    }

    // Check if hexes are the same
    inline bool operator==(Hex const &compare_hex) const
    {
      if (compare_hex[0] == coords[0] && compare_hex[1] == coords[1])
      {
        return true;
      }
      return false;
    }

  private:
    int coords[2]{0, 0};
  };

  // This functor tells the unordered_map below how to hash a Hex object.
  // Since Hex is a custom class, the unordered_map will not know how to hash it.
  // Why am I using an unordered_map and not just a map? The unordered map is faster
  // because it will first store things in a bucket (hash) then use the standard ==
  // lookup to find the key within that bucket. Apparently, maps are O(log(n)) and
  // unordered_maps are O(1).
  struct HexHash
  {
    size_t operator()(Hex const &hex) const
    {
      // Our hash function for a hex is based on the only identifying information we
      // actually have: its q an r coordinates. We take the q coordinate and shift it
      // 32 bits, so now the first 32 bits are zeros. Then we inclusive OR it with the
      // r coordinate, which is in the bottom 32 bits. This effectively merges the two
      // 32 bit q and r values into a single 64 bit number.
      // Assumptions are that q and r are not larger than 32 bits and that we are
      // compiling a 64 bit executable.
      return ((size_t)hex[0] << 32 | (size_t)hex[1]);
    }
  };

  inline void cube_round(Hex &coords, const float q_in, const float r_in, const float s_in)
  {
    int q = round(q_in);
    int r = round(r_in);
    int s = round(s_in);

    float q_diff = abs(q - q_in);
    float r_diff = abs(r - r_in);
    float s_diff = abs(s - s_in);

    if (q_diff > r_diff && q_diff > s_diff)
      q = -r - s;
    else if (r_diff > s_diff)
      r = -q - s;
    else
      s = -q - r;

    coords[0] = q;
    coords[1] = r;
  }

  inline void offset_oddr_to_axial(std::vector<int> &coords)
  {
    // Convert offset coords to axial
    // coords input as [row, col]
    int parity = coords[0] & 1;
    int q = coords[1] - (coords[0] - parity) / 2.0;
    coords[1] = coords[0]; // r = row
    coords[0] = q;
    // coords re-written as [q, r]
  }

  inline void hex_corner_WCS(std::vector<float> &corner, std::vector<float> center, const float size, const int i)
  {
    // For "pointy" hex orientation
    float angle = (60.0 * i - 30.0) * (M_PI / 180.0);

    corner[0] = center[0] + size * cos(angle);
    corner[1] = center[1] + size * sin(angle);
  }

  inline void HEX2WCS(std::vector<float> &center, const float size, Hex hex)
  {
    // For axial coordinates, "pointy" hex orientation
    center[0] = (SQRT_3 * hex[0] + (SQRT_3 / 2.0) * hex[1]) * size;
    center[1] = -(1.5 * hex[1]) * size; // -1 becuase SDL is inverted from WCS
  }

  inline void WCS2HEX(Hex &coords, std::vector<float> WCS_coords, const float size)
  {
    WCS_coords[1] *= -1; // Because SDL is inverted from WCS

    // For "pointy" hex orientation
    float q = ((SQRT_3 / 3.0) * (WCS_coords[0] / size) - (1.0 / 3.0) * (WCS_coords[1] / size));
    float r = ((2.0 / 3.0) * (WCS_coords[1] / size));
    float s = -q - r;

    cube_round(coords, q, r, s);
  }

  inline int axial_distance(Hex start, Hex end)
  {
    // const int q1, const int r1, const int q2, const int r2
    // return (abs(q1 - q2) + abs(q1 + r1 - q2 - r2) + abs(r1 - r2)) / 2;
    return (abs(start[0] - end[0]) + abs(start[0] + start[1] - end[0] - end[1]) + abs(start[1] - end[1])) / 2;
  }

  inline std::vector<Hex> within_range(Hex &start, int range)
  {
    std::vector<Hex> hexes_in_range;
    Hex valid;

    for (int q = -range; q <= range; q++)
    {
      for (int r = std::max(-range, -q - range); r <= std::min(range, -q + range); r++)
      {
        if (!(q == 0 && r == 0))
        {
          valid[0] = start[0] + q;
          valid[1] = start[1] + r;
          hexes_in_range.push_back(valid);
        }
      }
    }
    return hexes_in_range;
  }

  inline std::vector<Hex> hex_reachable(Hex start, std::vector<Hex> obstacles, int range)
  {
    std::unordered_set<Hex, HexHash> obstacle_set(obstacles.begin(), obstacles.end());
    std::unordered_set<Hex, HexHash> visited{};
    visited.insert(start);

    std::vector<Hex> current_layer;
    std::vector<Hex> previous_layer;
    // std::vector<std::vector<Hex>> fringes(range + 1); // first dimension is outward layer number (steps away from start)
    // fringes[0].push_back(start);
    previous_layer.push_back(start);

    Hex neighbor;

    // for each radial outward layer
    for (int k = 1; k <= range; k++)
    {
      // for each hex in the previous layer
      for (int hex_idx = 0; hex_idx < previous_layer.size(); hex_idx++)
      {
        // for each of the six directions
        for (int direction = 0; direction < 6; direction++)
        {
          neighbor = Hex(previous_layer[hex_idx][0] + axial_direction_vectors[direction][0], previous_layer[hex_idx][1] + axial_direction_vectors[direction][1]);

          // if neighbor not blocked
          if (obstacle_set.find(neighbor) == obstacle_set.end())
          {
            // if neighbor not already in visited
            if (visited.find(neighbor) == visited.end())
            {
              visited.insert(neighbor);
              current_layer.push_back(neighbor);
            }
          }
        }
      }

      previous_layer = current_layer;
      current_layer.clear();
    }

    // Convert back to vector
    std::vector<Hex> result;
    result.reserve(visited.size());
    int idx = 0;
    for (const auto &hex : visited)
    {
      result.push_back(hex);
      idx++;
    }

    return result;
  }

  inline bool has_LOS(const Hex &source_hex, const Hex &target_hex, float size, std::vector<Hex> obstacles)
  {
    std::vector<float> source_WCS{0, 0};
    std::vector<float> target_WCS{0, 0};
    std::vector<float> obstacle_WCS{0, 0};
    std::vector<float> obstacle_c1_WCS{0, 0};
    std::vector<float> obstacle_c2_WCS{0, 0};

    HexMath::HEX2WCS(source_WCS, size, source_hex);
    HexMath::HEX2WCS(target_WCS, size, target_hex);

    // For each obstacle
    for (int hex_idx = 0; hex_idx < obstacles.size(); hex_idx++)
    {
      // Skip obstacles that are the source or target hex themselves;
      // the source->target line starts/ends at their centers, so it always
      // crosses their own perimeter and would falsely block.
      if (obstacles[hex_idx] == source_hex || obstacles[hex_idx] == target_hex)
      {
        continue;
      }

      // For each obstacle corner
      for (int obstacle_corner_idx = 0; obstacle_corner_idx < 6; obstacle_corner_idx++)
      {
        // Get index of next corner point
        int next_obstacle_corner_idx = obstacle_corner_idx + 1;
        if (next_obstacle_corner_idx > 5)
        {
          next_obstacle_corner_idx = 0;
        }

        HexMath::HEX2WCS(obstacle_WCS, size, obstacles[hex_idx]);

        // Get obstacle corner and next obstacle corner point
        HexMath::hex_corner_WCS(obstacle_c1_WCS, obstacle_WCS, size, obstacle_corner_idx);
        HexMath::hex_corner_WCS(obstacle_c2_WCS, obstacle_WCS, size, next_obstacle_corner_idx);

        if (Geometry::intersect(source_WCS, target_WCS, obstacle_c1_WCS, obstacle_c2_WCS))
        {
          return false;
        }
      }
    }
    return true;
  }

  class Node
  {
  public:
    Node(Hex hex_in, int g_in, float heuristic, Hex previous_in) : hex(hex_in), g(g_in), h(heuristic), previous(previous_in) {};

    float cost() const { return g + h; };

    Hex hex;
    int g;
    float h;
    Hex previous;
  };

  // This functor tells the priority_queue how to compare hexes
  struct NodeCompare
  {
    bool operator()(const Node &n1, const Node &n2)
    {
      return n1.cost() > n2.cost();
    }
  };

  inline std::vector<Hex> a_star_hex(Hex start, Hex goal, std::vector<Hex> obstacles, float hex_size)
  {
    Hex neighbor;
    std::priority_queue<Node, std::vector<Node>, NodeCompare> fringes;
    // We also store the fringes in a map since we can't search through a priority_queue.
    // We need to be able to see if a Hex is already in the queue so we don't duplicate it.
    std::unordered_map<Hex, float, HexHash> fringes_map;
    std::vector<Node> checked;

    bool found_path{false};
    int lowest_cost{0};
    int cheapest_idx{0};

    float h = axial_distance(start, goal);
    int g = 0;
    Node current_node(start, g, h, start);
    fringes.push(current_node);
    fringes_map[start] = g + h;

    while (!found_path)
    {
      current_node = fringes.top();
      fringes.pop();

      // copy to checked
      checked.push_back(current_node);

      // if it equals the goal
      if (current_node.hex == goal)
      {
        found_path = true;
      }
      else
      {
        // for each neighbor of current
        for (int direction = 0; direction < 6; direction++)
        {
          neighbor = Hex(current_node.hex[0] + axial_direction_vectors[direction][0], current_node.hex[1] + axial_direction_vectors[direction][1]);

          // if not obstacle
          if (std::find(obstacles.begin(), obstacles.end(), neighbor) == obstacles.end())
          {
            // Check if this we've already reached this hex with equal or better cost
            h = axial_distance(neighbor, goal);
            g = current_node.g + 1;

            if (fringes_map.contains(neighbor) && (g + h) >= fringes_map[neighbor])
            {
              continue;
            }

            // Othewise, add to fringes
            fringes.push({neighbor, g, h, current_node.hex});
            fringes_map[neighbor] = g + h;
          }
        }
      }
    }

    // Reconstruct path
    std::vector<Hex> path;
    path.push_back(current_node.hex); // goal

    while (true)
    {
      path.push_back(current_node.previous);

      if (current_node.previous == start)
      {
        break;
      }

      // set current_node to previous node
      int idx{0};
      for (idx = 0; idx < checked.size(); idx++)
      {
        if (checked[idx].hex == current_node.previous)
        {
          break;
        }
      }

      // set this as new current node
      current_node = checked[idx];
    }

    std::reverse(path.begin(), path.end());
    return path;
  }

  // Given a set of hexes, return a list of edges that form the border
  inline std::vector<std::vector<float>> hex_border(const std::vector<Hex> &hex_list, float hex_size)
  {
    std::vector<std::vector<float>> border;

    std::unordered_set<Hex, HexHash> hex_set(hex_list.begin(), hex_list.end()); // used for fast lookup

    Hex neighbor;
    std::vector<float> center{0, 0};
    std::vector<float> corner_1{0, 0};
    std::vector<float> corner_2{0, 0};

    for (const Hex &hex : hex_list)
    {
      HEX2WCS(center, hex_size, hex);

      // For each neighbor
      for (int direction = 0; direction < 6; direction++)
      {
        neighbor = Hex(hex[0] + axial_direction_vectors[direction][0], hex[1] + axial_direction_vectors[direction][1]);

        // if neighbor in hex_set, this is not a border edge, continue
        if (hex_set.find(neighbor) != hex_set.end())
        {
          continue;
        }

        // Get edge corners, add to border
        hex_corner_WCS(corner_1, center, hex_size, direction);

        if (direction < 6)
        {
          hex_corner_WCS(corner_2, center, hex_size, direction + 1);
        }
        else
        {
          hex_corner_WCS(corner_2, center, hex_size, 0);
        }
        border.push_back({corner_1[0], corner_1[1], corner_2[0], corner_2[1]});
      }
    }
    return border;
  }
};

#endif
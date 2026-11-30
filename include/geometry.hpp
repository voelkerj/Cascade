#ifndef CASCADE_GEOMETRY_H
#define CASCADE_GEOMETRY_H

#include <vector>

namespace Geometry
{
  inline int orientation(const std::vector<float> &p, const std::vector<float> &q, const std::vector<float> &r)
  {
    // Adapted from: https://www.geeksforgeeks.org/dsa/check-if-two-given-line-segments-intersect/
    // Returns 0 for collinear, 1 for Clockwise, 2 for Counterclockwise
    int value = (q[1] - p[1]) * (r[0] - q[0]) - (q[0] - p[0]) * (r[1] - q[1]);

    if (value > 0)
    {
      return 1;
    }
    
    if (value < 0)
    {
      return 2;
    }

    return 0;
  }

  inline bool on_segment(const std::vector<float> &p, const std::vector<float> &q, const std::vector<float> &r)
  {
    // Adapted from: https://www.geeksforgeeks.org/dsa/check-if-two-given-line-segments-intersect/
    return (q[0] <= std::max(p[0], r[0]) && q[0] >= std::min(p[0], r[0]) && q[1] <= std::max(p[1], r[1]) && q[1] >= std::min(p[1], r[1]));
  }

  inline bool intersect(const std::vector<float> &line_1_start, const std::vector<float> &line_1_end, const std::vector<float> &line_2_start, const std::vector<float> &line_2_end)
  {
    // Adapted from: https://www.geeksforgeeks.org/dsa/check-if-two-given-line-segments-intersect/
    // Get Four Orientations
    int o1 = orientation(line_1_start, line_1_end, line_2_start);
    int o2 = orientation(line_1_start, line_1_end, line_2_end);
    int o3 = orientation(line_2_start, line_2_end, line_1_start);
    int o4 = orientation(line_2_start, line_2_end, line_1_end);

    // General Case
    if (o1 != o2 && o3 != o4)
    {
      return true;
    }

    // Special Cases
    if (o1 == 0 && on_segment(line_1_start, line_2_start, line_1_end))
    {
      return true;
    }

    if (o2 == 0 && on_segment(line_1_start, line_2_end, line_1_end))
    {
      return true;
    }

    if (o3 == 0 && on_segment(line_2_start, line_1_start, line_2_end))
    {
      return true;
    }

    if (o4 == 0 && on_segment(line_2_start, line_1_end, line_2_end))
    {
      return true;
    }

    return false;
  }
}

#endif
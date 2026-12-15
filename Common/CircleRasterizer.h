#ifndef CircleRasterizer_h
#define CircleRasterizer_h

#include "Geometry.h"
#include "PointGrid.h"
#include <vector>

//! Radius (in grid units) at or below which a circle is treated as degenerate. A zero-radius
//! circle has no circumference, so no grid point can represent it.
constexpr double kMinimumRasterRadius = 1e-9;

//! Output of circle rasterization.
struct RasterizationResult
{
    //! Unique grid points representing the circle, ordered row by row.
    std::vector<GridIndex> points;
    //! Smallest distance from the circle center to a selected point (valid if points non-empty).
    double innerRadius = 0.0;
    //! Largest distance from the circle center to a selected point (valid if points non-empty).
    double outerRadius = 0.0;
};

//! Rasterize a circle onto a square grid using grid-intersect quantization.
//!
//! Selection criterion ("nearest neighbor" definition):
//!   Every grid line (each row y = j and each column x = i) that the continuous circle crosses
//!   defines crossing points on that line. Each crossing is mapped to the grid point on the same
//!   line that is nearest to it, i.e. the point whose cell (unit square) contains the crossing.
//!   The union of those points is the rasterized circle.
//!
//! Properties:
//!   - The center is never snapped: the circle is evaluated in continuous grid space.
//!   - Each selected point lies within 1/2 grid unit of a point on the circle, measured along a
//!     grid line, hence |distance(point, center) - radius| <= 1/2.
//!   - Using both rows and columns makes the result independent of the circle's octant: where
//!     the circle is steep the row crossings dominate, where it is flat the column crossings do.
//!     The resulting digital curve has no gaps (8-connected) wherever it lies inside the grid.
//!   - Crossings outside the grid (beyond the outer half cells) select nothing, so circles that
//!     extend past the grid are clipped rather than piling up points on the border.
//!   - A crossing exactly halfway between two points (x = k + 0.5) maps to the higher index.
//!
//! Complexity: O(min(r, n)) grid lines are visited, each in O(1), followed by sorting and
//! de-duplicating the O(min(r, n)) candidates: O(m log m) with m = min(r, n). It never scans all
//! n^2 grid points.
//!
//! \param circle           Circle in grid space.
//! \param pointsPerSide    Size n of the n x n grid.
//! \return                 The representative points with their inner and outer radii; empty if
//!                         the circle is degenerate, non-finite, or misses the grid.
RasterizationResult rasterizeCircle(const Circle& circle, int pointsPerSide);

#endif // CircleRasterizer_h

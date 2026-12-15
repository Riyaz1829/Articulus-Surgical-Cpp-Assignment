
#include "CircleRasterizer.h"
#include <algorithm>
#include <cmath>

namespace
{
    //! Which family of grid lines is being intersected with the circle.
    enum class LineFamily
    {
        Rows,       //!< Horizontal lines y = row.
        Columns     //!< Vertical lines x = column.
    };

    //! Intersect the circle with every line of one family and record, for each crossing, the
    //! grid point on that line whose cell contains the crossing.
    void collectCrossings(const Circle& circle, int pointsPerSide, LineFamily family,
                          std::vector<GridIndex>& candidates)
    {
        // "Across" is the coordinate that is constant along a line (y for rows, x for columns);
        // "along" is the coordinate that varies along it.
        const bool rows = (family == LineFamily::Rows);
        const double centerAcross = rows ? circle.center.y : circle.center.x;
        const double centerAlong = rows ? circle.center.x : circle.center.y;
        const double radius = circle.radius;
        const double lastIndex = pointsPerSide - 1.0;

        // Only lines within [center - r, center + r] meet the circle. Clamp in floating point
        // before converting so that circles far from the grid can never overflow an int.
        const double firstLine = std::max(0.0, std::ceil(centerAcross - radius));
        const double lastLine = std::min(lastIndex, std::floor(centerAcross + radius));
        if (firstLine > lastLine) {
            return;
        }

        // The cells of the points on a line cover [-0.5, n - 0.5) along it.
        const double alongLower = -0.5;
        const double alongUpper = pointsPerSide - 0.5;

        for (int line = static_cast<int>(firstLine); line <= static_cast<int>(lastLine); ++line) {
            const double offset = line - centerAcross;
            // Half chord length. Mathematically r^2 - offset^2 >= 0 for the lines visited; clamp
            // tiny negative values caused by rounding (tangent lines) to zero.
            const double halfChord = std::sqrt(std::max(0.0, radius * radius - offset * offset));
            const double crossings[] = { centerAlong - halfChord, centerAlong + halfChord };
            for (double along : crossings) {
                if (along < alongLower || along >= alongUpper) {
                    continue;   // Crossing lies beyond the grid: clipped.
                }
                const int nearest = static_cast<int>(std::floor(along + 0.5));
                candidates.push_back(rows ? GridIndex{ nearest, line } : GridIndex{ line, nearest });
            }
        }
    }
}

RasterizationResult rasterizeCircle(const Circle& circle, int pointsPerSide)
{
    RasterizationResult result;
    if (pointsPerSide <= 0 || !isFinite(circle.center) || !std::isfinite(circle.radius)
        || circle.radius <= kMinimumRasterRadius) {
        return result;
    }

    std::vector<GridIndex> candidates;
    collectCrossings(circle, pointsPerSide, LineFamily::Rows, candidates);
    collectCrossings(circle, pointsPerSide, LineFamily::Columns, candidates);

    // A point is usually hit by both a row and a column crossing (and tangent lines report the
    // same crossing twice): keep each point once.
    std::sort(candidates.begin(), candidates.end());
    candidates.erase(std::unique(candidates.begin(), candidates.end()), candidates.end());
    result.points = std::move(candidates);

    if (!result.points.empty()) {
        result.innerRadius = distance(toGridPosition(result.points.front()), circle.center);
        result.outerRadius = result.innerRadius;
        for (const GridIndex& point : result.points) {
            const double d = distance(toGridPosition(point), circle.center);
            result.innerRadius = std::min(result.innerRadius, d);
            result.outerRadius = std::max(result.outerRadius, d);
        }
    }
    return result;
}


#include "GridLayout.h"
#include <algorithm>

namespace
{
    //! Margin around the grid, measured in grid spacings.
    constexpr double kMarginInSpacings = 1.0;
    //! Spacing used when the window is degenerate (e.g. minimized to 0x0), to avoid dividing by 0.
    constexpr double kFallbackSpacing = 1.0;
}

GridLayout::GridLayout(double canvasWidth, double canvasHeight, int pointsPerSide)
: _origin()
, _spacing(kFallbackSpacing)
{
    const int intervals = std::max(pointsPerSide - 1, 0);
    // The square grid spans (pointsPerSide - 1) spacings plus a margin on both sides.
    const double spansPerSide = intervals + 2.0 * kMarginInSpacings;
    const double shortestSide = std::min(canvasWidth, canvasHeight);
    if (shortestSide > 0.0) {
        _spacing = shortestSide / spansPerSide;
    }
    const double gridExtent = intervals * _spacing;
    _origin = Vec2((canvasWidth - gridExtent) / 2.0, (canvasHeight - gridExtent) / 2.0);
}

Vec2 GridLayout::gridToCanvas(const Vec2& gridPosition) const
{
    return _origin + gridPosition * _spacing;
}

Vec2 GridLayout::canvasToGrid(const Vec2& canvasPosition) const
{
    return (canvasPosition - _origin) / _spacing;
}

double GridLayout::gridToCanvasLength(double gridLength) const
{
    return gridLength * _spacing;
}

double GridLayout::spacing() const
{
    return _spacing;
}

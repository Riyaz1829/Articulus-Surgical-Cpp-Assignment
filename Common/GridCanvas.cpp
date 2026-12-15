
#include "GridCanvas.h"
#include <algorithm>
#include <cstdlib>

namespace
{
    //! Grid point diameter as a fraction of the grid spacing (matches the reference mock-up).
    constexpr double kPointDiameterInSpacings = 0.4;
    //! Smallest grid point diameter in pixels, so points stay visible in tiny windows.
    constexpr double kMinPointDiameter = 3.0;
    //! Horizontal text indent in pixels.
    constexpr GLfloat kTextIndent = 8.0f;
    //! Distance from the vertical center of a text line to its baseline (12 pt font).
    constexpr GLfloat kTextBaselineOffset = 4.0f;
    //! Pixel-center offset for mouse coordinates.
    constexpr double kPixelCenter = 0.5;
    //! ASCII escape key.
    constexpr unsigned char kEscapeKey = 27;
}

GridCanvas::GridCanvas(int pointsPerSide)
: _grid(pointsPerSide)
{
}

GridLayout GridCanvas::layout() const
{
    return GridLayout(_width, _height, _grid.pointsPerSide());
}

Vec2 GridCanvas::mouseToGrid(int x, int y) const
{
    return layout().canvasToGrid(Vec2(x + kPixelCenter, y + kPixelCenter));
}

void GridCanvas::drawGridPoints()
{
    const GridLayout gridLayout = layout();
    const GLfloat diameter = static_cast<GLfloat>(
        std::max(gridLayout.spacing() * kPointDiameterInSpacings, kMinPointDiameter));
    for (int row = 0; row < _grid.pointsPerSide(); ++row) {
        for (int column = 0; column < _grid.pointsPerSide(); ++column) {
            const GridIndex index{ column, row };
            const Vec2 position = gridLayout.gridToCanvas(toGridPosition(index));
            const Color& color = _grid.isSelected(index)
                ? Palette::kSelectedPoint : Palette::kUnselectedPoint;
            drawPoint(static_cast<GLfloat>(position.x), static_cast<GLfloat>(position.y),
                      color, diameter);
        }
    }
}

void GridCanvas::drawGridCircle(const Circle& circle, const Color& color, GLfloat penWidth)
{
    const GridLayout gridLayout = layout();
    const Vec2 center = gridLayout.gridToCanvas(circle.center);
    drawCircle(static_cast<GLfloat>(center.x), static_cast<GLfloat>(center.y),
               static_cast<GLfloat>(gridLayout.gridToCanvasLength(circle.radius)), color, penWidth);
}

void GridCanvas::drawStatusText(const std::string& topLine, const std::string& bottomLine)
{
    // Center each line vertically in the margin between the window edge and the outermost
    // grid points.
    const GridLayout gridLayout = layout();
    const double lastIndex = _grid.pointsPerSide() - 1.0;
    const double gridTop = gridLayout.gridToCanvas(Vec2(0.0, 0.0)).y;
    const double gridBottom = gridLayout.gridToCanvas(Vec2(0.0, lastIndex)).y;
    const double pointRadius = gridLayout.spacing() * kPointDiameterInSpacings / 2.0;
    const double topCenter = (gridTop - pointRadius) / 2.0;
    const double bottomCenter = (gridBottom + pointRadius + _height) / 2.0;
    drawText(kTextIndent, static_cast<GLfloat>(topCenter) + kTextBaselineOffset, topLine,
             Palette::kText);
    drawText(kTextIndent, static_cast<GLfloat>(bottomCenter) + kTextBaselineOffset, bottomLine,
             Palette::kText);
}

void GridCanvas::exitOnEscape(unsigned char key)
{
    if (key == kEscapeKey) {
        std::exit(EXIT_SUCCESS);
    }
}

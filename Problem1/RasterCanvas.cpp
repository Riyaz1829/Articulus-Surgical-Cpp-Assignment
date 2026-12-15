
#include "RasterCanvas.h"
#include <iomanip>
#include <iostream>
#include <sstream>

namespace
{
    //! Decimal places used when displaying lengths.
    constexpr int kDisplayPrecision = 2;
    const char* const kInstructions = "Click and drag to draw a circle.  Esc: quit";
}

RasterCanvas::RasterCanvas()
: GridCanvas(kGridPointsPerSide)
, _state(State::Idle)
, _circle()
, _result()
{
}

void RasterCanvas::display()
{
    clear();
    // Circles first, then the points, so highlighted points stay visible on top of the pens.
    if (_state == State::Dragging) {
        drawGridCircle(_circle, Palette::kUserCircle, Pen::kThick);
    }
    else if (_state == State::Finished) {
        drawGridCircle(_circle, Palette::kUserCircle, Pen::kThick);
        if (!_result.points.empty()) {
            drawGridCircle(Circle{ _circle.center, _result.innerRadius }, Palette::kBoundCircle, Pen::kThin);
            drawGridCircle(Circle{ _circle.center, _result.outerRadius }, Palette::kBoundCircle, Pen::kThin);
        }
    }
    drawGridPoints();
    drawStatusText(kInstructions, statusLine());
    swapBuffers();
}

void RasterCanvas::onMouseButton(int button, int state, int x, int y)
{
    if (button != GLUT_LEFT_BUTTON) {
        return;
    }
    if (state == GLUT_DOWN) {
        beginCircle(x, y);
    }
    else if (state == GLUT_UP && _state == State::Dragging) {
        finishCircle(x, y);
    }
    refresh();
}

void RasterCanvas::onMouseMove(int x, int y)
{
    if (_state == State::Dragging) {
        updateRadius(x, y);
        refresh();
    }
}

void RasterCanvas::onKeyboard(unsigned char key, int /*x*/, int /*y*/)
{
    exitOnEscape(key);
}

void RasterCanvas::beginCircle(int x, int y)
{
    // A new circle returns the grid to its original state.
    _grid.clearSelection();
    _result = RasterizationResult();
    _circle.center = mouseToGrid(x, y);
    _circle.radius = 0.0;
    _state = State::Dragging;
}

void RasterCanvas::updateRadius(int x, int y)
{
    _circle.radius = distance(_circle.center, mouseToGrid(x, y));
}

void RasterCanvas::finishCircle(int x, int y)
{
    updateRadius(x, y);
    _result = rasterizeCircle(_circle, _grid.pointsPerSide());
    for (const GridIndex& point : _result.points) {
        _grid.setSelected(point, true);
    }
    _state = State::Finished;
    reportResult();
}

std::string RasterCanvas::statusLine() const
{
    std::ostringstream text;
    text << std::fixed << std::setprecision(kDisplayPrecision);
    switch (_state) {
    case State::Idle:
        text << "Grid units: spacing between neighboring points = 1.";
        break;
    case State::Dragging:
        text << "Radius " << _circle.radius << "  (release to rasterize)";
        break;
    case State::Finished:
        if (_circle.radius <= kMinimumRasterRadius) {
            text << "Zero radius: drag to define a circle.";
        }
        else if (_result.points.empty()) {
            text << "Radius " << _circle.radius << ": no grid point represents this circle.";
        }
        else {
            text << "Radius " << _circle.radius << "   inner " << _result.innerRadius
                 << "   outer " << _result.outerRadius << "   points " << _result.points.size();
        }
        break;
    }
    return text.str();
}

void RasterCanvas::reportResult() const
{
    std::cout << std::fixed << std::setprecision(4)
              << "Circle center (" << _circle.center.x << ", " << _circle.center.y
              << ") radius " << _circle.radius << " [grid units]: ";
    if (_result.points.empty()) {
        std::cout << "no representative grid points." << std::endl;
        return;
    }
    std::cout << _result.points.size() << " points, inner radius " << _result.innerRadius
              << ", outer radius " << _result.outerRadius << std::endl;
}

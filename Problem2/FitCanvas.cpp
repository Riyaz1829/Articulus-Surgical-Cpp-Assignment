
#include "FitCanvas.h"
#include <cctype>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace
{
    constexpr int kDisplayPrecision = 2;
    constexpr unsigned char kFitKey = 'g';
    constexpr unsigned char kClearKey = 'c';
    const char* const kInstructions = "Click: toggle point   G: fit circle   C: clear   Esc: quit";
    const char* const kIdleMessage = "Select points, then press G.";
    const char* const kStaleMessage = "Selection changed: press G to fit again.";
}

FitCanvas::FitCanvas()
: GridCanvas(kGridPointsPerSide)
, _hasFit(false)
, _fit()
, _message(kIdleMessage)
{
}

void FitCanvas::display()
{
    clear();
    if (_hasFit && _fit.status == CircleFitStatus::Success) {
        drawGridCircle(_fit.circle, Palette::kFittedCircle, Pen::kThick);
    }
    drawGridPoints();
    drawStatusText(kInstructions, _message);
    swapBuffers();
}

void FitCanvas::onMouseButton(int button, int state, int x, int y)
{
    if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
        togglePointAt(x, y);
        refresh();
    }
}

void FitCanvas::onKeyboard(unsigned char key, int /*x*/, int /*y*/)
{
    exitOnEscape(key);
    switch (std::tolower(key)) {
    case kFitKey:
        fitSelectedPoints();
        break;
    case kClearKey:
        clearAll();
        break;
    default:
        return;
    }
    refresh();
}

void FitCanvas::togglePointAt(int x, int y)
{
    GridIndex index;
    if (!_grid.findNearestPoint(mouseToGrid(x, y), index)) {
        return;     // Click outside the grid.
    }
    _grid.toggle(index);
    // A displayed fit no longer describes the selection: remove it rather than show stale data.
    if (_hasFit) {
        _hasFit = false;
        _message = kStaleMessage;
    }
}

void FitCanvas::fitSelectedPoints()
{
    _fit = fitCircle(_grid.selectedPositions());
    _hasFit = true;
    if (_fit.status == CircleFitStatus::Success) {
        std::ostringstream text;
        text << std::fixed << std::setprecision(kDisplayPrecision)
             << "Center (" << _fit.circle.center.x << ", " << _fit.circle.center.y << ")   radius "
             << _fit.circle.radius << "   RMS error " << _fit.rmsError;
        _message = text.str();
    }
    else {
        _message = describeFitStatus(_fit.status);
    }
    reportFit();
}

void FitCanvas::clearAll()
{
    _grid.clearSelection();
    _hasFit = false;
    _fit = CircleFitResult();
    _message = kIdleMessage;
}

void FitCanvas::reportFit() const
{
    std::cout << _grid.selectedCount() << " points selected: ";
    if (_fit.status != CircleFitStatus::Success) {
        std::cout << describeFitStatus(_fit.status) << std::endl;
        return;
    }
    std::cout << std::fixed << std::setprecision(4)
              << "center (" << _fit.circle.center.x << ", " << _fit.circle.center.y
              << "), radius " << _fit.circle.radius << ", RMS error " << _fit.rmsError
              << " [grid units], " << _fit.refinementSteps << " refinement steps" << std::endl;
}

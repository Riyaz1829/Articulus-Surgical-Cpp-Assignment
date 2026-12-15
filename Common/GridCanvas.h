#ifndef GridCanvas_h
#define GridCanvas_h

#include "Canvas.h"
#include "Geometry.h"
#include "GridLayout.h"
#include "PointGrid.h"
#include <string>

//! Colors shared by both programs.
namespace Palette
{
    constexpr Color kUnselectedPoint = { 190, 190, 190 };   //!< Gray grid point.
    constexpr Color kSelectedPoint = { 0, 0, 255 };         //!< Blue (highlighted) grid point.
    constexpr Color kUserCircle = { 0, 0, 150 };            //!< Dark blue user-specified circle.
    constexpr Color kBoundCircle = { 255, 0, 0 };           //!< Red inner/outer bound circles.
    constexpr Color kFittedCircle = { 220, 0, 0 };          //!< Red best-fit circle.
    constexpr Color kText = { 40, 40, 40 };                 //!< Status text.
}

//! Pen widths in pixels.
namespace Pen
{
    constexpr GLfloat kThick = 4.0f;
    constexpr GLfloat kThin = 1.3f;
}

//! GridCanvas is the common base of both programs: a canvas showing a square grid of points
//! that are gray when unselected and blue when selected, plus up to two lines of status text
//! (one in the top margin, one in the bottom margin).
//!
//! It owns the grid model (PointGrid) and converts between canvas and grid space through a
//! GridLayout recomputed from the current window size, so all derived-class geometry can be
//! expressed in grid units and survives window resizing unchanged.
class GridCanvas : public Canvas
{
public:
    //! Number of grid points along each side, as required by the assignment.
    static constexpr int kGridPointsPerSide = 20;
    //! Initial window width and height in pixels.
    static constexpr GLuint kInitialWindowSize = 520;

protected:
    //! \param pointsPerSide    Number of grid points along each side.
    explicit GridCanvas(int pointsPerSide);

    //! Mapping between canvas and grid space for the current window size.
    GridLayout layout() const;
    //! Convert a mouse position (integer pixel) to grid space, using the pixel's center.
    Vec2 mouseToGrid(int x, int y) const;
    //! Draw every grid point in the color corresponding to its selection state.
    void drawGridPoints();
    //! Draw a circle given in grid space.
    void drawGridCircle(const Circle& circle, const Color& color, GLfloat penWidth);
    //! Draw the status text: one line in the top margin and one in the bottom margin.
    void drawStatusText(const std::string& topLine, const std::string& bottomLine);
    //! Terminate the program if the key is ESC (common to all programs).
    void exitOnEscape(unsigned char key);

    PointGrid _grid;
};

#endif // GridCanvas_h

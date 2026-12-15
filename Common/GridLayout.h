#ifndef GridLayout_h
#define GridLayout_h

#include "Geometry.h"

//! GridLayout maps between the two logical spaces used by the programs:
//!
//! - Canvas space: continuous pixel coordinates, origin at the upper left corner of the window,
//!   X pointing right and Y pointing down (the convention of the Canvas class). The center of
//!   pixel (px, py) is at (px + 0.5, py + 0.5).
//! - Grid space: grid point (column, row) is located exactly at (column, row); one unit equals the
//!   spacing between neighboring grid points. X points right and Y points down.
//!
//! All geometry (circle centers, radii, fitted circles) lives in grid space, so it is independent
//! of the window size: resizing the window only changes this mapping, never the model.
//! The grid is centered in the window with a margin of one grid spacing on every side.
class GridLayout
{
public:
    //! \param canvasWidth      Canvas width in pixels.
    //! \param canvasHeight     Canvas height in pixels.
    //! \param pointsPerSide    Number of grid points along each side (must be >= 1).
    GridLayout(double canvasWidth, double canvasHeight, int pointsPerSide);

    //! Convert a grid-space position to canvas space.
    Vec2 gridToCanvas(const Vec2& gridPosition) const;
    //! Convert a canvas-space position to grid space.
    Vec2 canvasToGrid(const Vec2& canvasPosition) const;
    //! Convert a grid-space length (e.g. a radius) to pixels.
    double gridToCanvasLength(double gridLength) const;
    //! Distance between neighboring grid points in pixels.
    double spacing() const;

private:
    Vec2 _origin;       //!< Canvas position of grid point (0, 0).
    double _spacing;    //!< Pixels per grid unit.
};

#endif // GridLayout_h

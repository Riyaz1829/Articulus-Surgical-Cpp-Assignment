#ifndef RasterCanvas_h
#define RasterCanvas_h

#include "CircleRasterizer.h"
#include "GridCanvas.h"

//! Problem 1: interactive circle rasterization.
//!
//! - Left button down sets the circle center (anywhere; never snapped to the grid) and resets
//!   the grid to its original state.
//! - Dragging updates the radius and shows the circle being defined.
//! - Releasing the button rasterizes the circle: the representative grid points turn blue and
//!   three circles are shown: the user circle (thick blue) and the inner and outer circles
//!   through the nearest and farthest highlighted points (thin red).
class RasterCanvas : public GridCanvas
{
public:
    RasterCanvas();
    void display() override;
    void onKeyboard(unsigned char key, int x, int y) override;
    void onMouseButton(int button, int state, int x, int y) override;
    void onMouseMove(int x, int y) override;

private:
    //! Interaction state.
    enum class State
    {
        Idle,       //!< Nothing drawn yet.
        Dragging,   //!< Center fixed, radius following the mouse.
        Finished    //!< Circle rasterized and result displayed.
    };

    void beginCircle(int x, int y);
    void updateRadius(int x, int y);
    void finishCircle(int x, int y);
    //! Status text describing the current state.
    std::string statusLine() const;
    //! Print the rasterization result to the console.
    void reportResult() const;

    State _state;
    Circle _circle;                 //!< User circle in grid space.
    RasterizationResult _result;    //!< Valid in the Finished state.
};

#endif // RasterCanvas_h

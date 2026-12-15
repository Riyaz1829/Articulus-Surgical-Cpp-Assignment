#ifndef FitCanvas_h
#define FitCanvas_h

#include "CircleFitter.h"
#include "GridCanvas.h"
#include <string>

//! Problem 2: best-fit circle through user-selected grid points.
//!
//! - Left click toggles the nearest grid point between gray and blue.
//! - G / g fits a circle to the blue points and displays it.
//! - C / c returns the grid to its original state and removes the circle.
class FitCanvas : public GridCanvas
{
public:
    FitCanvas();
    void display() override;
    void onKeyboard(unsigned char key, int x, int y) override;
    void onMouseButton(int button, int state, int x, int y) override;

private:
    void togglePointAt(int x, int y);
    void fitSelectedPoints();
    void clearAll();
    //! Print the fit result to the console.
    void reportFit() const;

    bool _hasFit;               //!< True once G was pressed and the selection has not changed.
    CircleFitResult _fit;       //!< Last fit; displayed if _hasFit and successful.
    std::string _message;       //!< Status message shown at the bottom of the window.
};

#endif // FitCanvas_h

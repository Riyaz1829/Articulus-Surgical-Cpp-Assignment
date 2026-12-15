#include "FitCanvas.h"

//! Problem 2: best-fit circle.
int main(int argc, char** argv)
{
    // Initialize GLUT with command line arguments
    glutInit(&argc, argv);
    // Create the canvas; create() hands ownership to the Canvas singleton.
    FitCanvas* canvas = new FitCanvas();
    canvas->create(GridCanvas::kInitialWindowSize, GridCanvas::kInitialWindowSize,
                   "Problem 2 - Best-Fit Circle");
    // Run the GLUT event loop
    glutMainLoop();
    return 0;
}

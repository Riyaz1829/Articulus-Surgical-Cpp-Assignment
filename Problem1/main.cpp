#include "RasterCanvas.h"

//! Problem 1: circle rasterization.
int main(int argc, char** argv)
{
    // Initialize GLUT with command line arguments
    glutInit(&argc, argv);
    // Create the canvas; create() hands ownership to the Canvas singleton.
    RasterCanvas* canvas = new RasterCanvas();
    canvas->create(GridCanvas::kInitialWindowSize, GridCanvas::kInitialWindowSize,
                   "Problem 1 - Circle Rasterization");
    // Run the GLUT event loop
    glutMainLoop();
    return 0;
}

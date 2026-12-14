#include "MyCanvas.h"

namespace
{
    //! Initial window size in pixels. The window can be resized; the grid scales with it.
    const GLuint kWindowWidth = 600;
    const GLuint kWindowHeight = 600;
}

int main(int argc, char** argv)
{
    // Initialize GLUT with command line arguments
    glutInit(&argc, argv);
    // Create a canvas for the coding challenge
    MyCanvas* canvas = new MyCanvas();
    canvas->create(kWindowWidth, kWindowHeight, "Problem 1 - Circle Rasterization");
    // Run the GLUT event loop
    glutMainLoop();
    return 0;
}

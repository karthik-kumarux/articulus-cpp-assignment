#include "MyCanvas.h"

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
#ifdef ARTICULUS_RASTERIZATION
    articulus::MyCanvas canvas(articulus::Task::rasterize);
    const char* title = "Articulus | Circle Rasterization";
#else
    articulus::MyCanvas canvas(articulus::Task::fit);
    const char* title = "Articulus | Best-Fit Circle and Ellipse";
#endif
    constexpr unsigned width = 550;
    constexpr unsigned height = 560;
    canvas.create(width, height, title);
    glutMainLoop();
}

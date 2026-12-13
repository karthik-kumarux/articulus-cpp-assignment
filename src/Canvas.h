#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <cstdlib>
#include <windows.h>

#include "Geometry.h"
#include "glut.h"

#include <string>

namespace articulus {

struct Color {
    GLubyte red;
    GLubyte green;
    GLubyte blue;
};

// GLUT window and rendering utilities adapted from the supplied Canvas class.
class Canvas {
public:
    Canvas() = default;
    Canvas(const Canvas&) = delete;
    Canvas& operator=(const Canvas&) = delete;
    virtual ~Canvas() = default;

    void create(unsigned width, unsigned height, const char* title);
    void reshape(unsigned width, unsigned height);
    virtual void display() = 0;
    virtual void onKeyboard(unsigned char key) = 0;
    virtual void onMouseButton(int button, int state, int x, int y) = 0;
    virtual void onMouseMotion(int x, int y) = 0;

protected:
    unsigned width() const { return width_; }
    unsigned height() const { return height_; }

    void refresh();
    void clear();
    void swapBuffers();
    void drawPoint(Point position, double size, Color color);
    void drawCircle(Circle circle, Color color, double lineWidth);
    void drawEllipse(Ellipse ellipse, Color color, double lineWidth);
    void drawFooter(unsigned height, const std::string& text);

private:
    // The launcher creates one canvas per process. GLUT callbacks have no user data.
    static Canvas* active_;
    unsigned width_ = 1;
    unsigned height_ = 1;
};

}  // namespace articulus

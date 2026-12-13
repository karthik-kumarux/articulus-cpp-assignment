#include "Canvas.h"

#include <algorithm>
#include <cmath>

namespace articulus {
namespace {

constexpr double pi = 3.14159265358979323846;

void setColor(Color color)
{
    glColor3ub(color.red, color.green, color.blue);
}

}  // namespace

Canvas* Canvas::active_ = nullptr;

void Canvas::create(unsigned width, unsigned height, const char* title)
{
    active_ = this;
    glutInitWindowSize(static_cast<int>(width), static_cast<int>(height));
    glutInitDisplayMode(GLUT_RGBA | GLUT_DOUBLE);
    glutCreateWindow(title);
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_POINT_SMOOTH);
    glEnable(GL_LINE_SMOOTH);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);

    glutDisplayFunc([] { active_->display(); });
    glutReshapeFunc([](int w, int h) { active_->reshape(w, h); });
    glutKeyboardFunc([](unsigned char key, int, int) { active_->onKeyboard(key); });
    glutMouseFunc([](int button, int state, int x, int y) {
        active_->onMouseButton(button, state, x, y);
    });
    glutMotionFunc([](int x, int y) { active_->onMouseMotion(x, y); });
    reshape(width, height);
}

void Canvas::reshape(unsigned width, unsigned height)
{
    width_ = std::max(1u, width);
    height_ = std::max(1u, height);
    glViewport(0, 0, static_cast<GLsizei>(width_), static_cast<GLsizei>(height_));
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    // Match GLUT mouse coordinates, with the origin at the top left.
    glOrtho(0.0, width_, height_, 0.0, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    refresh();
}

void Canvas::refresh()
{
    glutPostRedisplay();
}

void Canvas::clear()
{
    glClear(GL_COLOR_BUFFER_BIT);
}

void Canvas::swapBuffers()
{
    glutSwapBuffers();
}

void Canvas::drawPoint(Point position, double size, Color color)
{
    glPointSize(static_cast<GLfloat>(size));
    setColor(color);
    glBegin(GL_POINTS);
    glVertex2d(position.x + 0.5, position.y + 0.5);
    glEnd();
}

void Canvas::drawCircle(Circle circle, Color color, double lineWidth)
{
    drawEllipse({circle.center, circle.radius, circle.radius, 0.0}, color, lineWidth);
}

void Canvas::drawEllipse(Ellipse ellipse, Color color, double lineWidth)
{
    if (ellipse.majorRadius <= 0.0 || ellipse.minorRadius <= 0.0) {
        return;
    }
    constexpr double maxSagittaPixels = 0.25;
    const double radius = std::max(ellipse.majorRadius, ellipse.minorRadius);
    const double idealSegments = std::ceil(pi * std::sqrt(radius / (2.0 * maxSagittaPixels)));
    const int segments = static_cast<int>(std::clamp(idealSegments, 32.0, 8192.0));
    const double c = std::cos(ellipse.angle);
    const double s = std::sin(ellipse.angle);

    glLineWidth(static_cast<GLfloat>(lineWidth));
    setColor(color);
    glBegin(GL_LINE_LOOP);
    for (int index = 0; index < segments; ++index) {
        const double t = (2.0 * pi * index) / segments;
        const double x = ellipse.majorRadius * std::cos(t);
        const double y = ellipse.minorRadius * std::sin(t);
        glVertex2d(ellipse.center.x + 0.5 + c * x - s * y,
                   ellipse.center.y + 0.5 + s * x + c * y);
    }
    glEnd();
}

void Canvas::drawFooter(unsigned height, const std::string& text)
{
    const double top = height_ - std::min(height_, height);
    setColor({248, 249, 251});
    glBegin(GL_QUADS);
    glVertex2d(0.0, top);
    glVertex2d(width_, top);
    glVertex2d(width_, height_);
    glVertex2d(0.0, height_);
    glEnd();

    glLineWidth(1.0f);
    setColor({219, 224, 232});
    glBegin(GL_LINES);
    glVertex2d(0.0, top + 0.5);
    glVertex2d(width_, top + 0.5);
    glEnd();

    setColor({49, 63, 80});
    glRasterPos2d(16.0, top + 23.0);
    for (const unsigned char character : text) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, character);
    }
}

}  // namespace articulus

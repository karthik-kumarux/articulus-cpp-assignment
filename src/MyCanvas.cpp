#include "MyCanvas.h"
#include "GridView.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <vector>

namespace articulus {
namespace {

constexpr Color gray{181, 186, 194};
constexpr Color blue{15, 67, 213};
constexpr Color red{213, 33, 50};
constexpr double blueStroke = 3.0;
constexpr double redStroke = 1.0;
constexpr char fitControls[] = "Click points  |  G: fit circle   E: fit ellipse   C: clear";

std::string fitMessage(FitStatus status, bool ellipse)
{
    switch (status) {
    case FitStatus::success:
        return ellipse ? "Ellipse fitted" : "Circle fitted";
    case FitStatus::tooFewPoints:
        return ellipse ? "Select at least 5 points to fit an ellipse"
                       : "Select at least 3 points to fit a circle";
    case FitStatus::degenerate:
        return ellipse ? "Choose points that define a single ellipse"
                       : "Select points from more than one line";
    case FitStatus::unstable:
        return "Fit is numerically unstable. Try a wider spread of points";
    }
    return {};
}

}  // namespace

void MyCanvas::display()
{
    const GridView view(width(), height());
    const auto toCanvas = [&](Circle circle) -> Circle {
        return {view.toCanvas(circle.center), view.toCanvasLength(circle.radius)};
    };
    clear();

    const double pointSize = std::clamp(view.toCanvasLength(0.34), 1.0, 8.0);
    const GridSelection& bluePoints = task_ == Task::rasterize ? raster_.points : selected_;
    for (std::size_t index = 0; index < gridPointCount; ++index) {
        drawPoint(view.toCanvas(gridPoint(index)), pointSize, bluePoints.test(index) ? blue : gray);
    }

    if (task_ == Task::rasterize && userCircle_.radius > 0.0) {
        drawCircle(toCanvas(userCircle_), blue, blueStroke);
        if (raster_.points.any()) {
            if (raster_.innerRadius > 0.0) {
                drawCircle(toCanvas({userCircle_.center, raster_.innerRadius}), red, redStroke);
            } else {
                drawPoint(view.toCanvas(userCircle_.center), redStroke, red);
            }
            drawCircle(toCanvas({userCircle_.center, raster_.outerRadius}), red, redStroke);
        }
    }
    if (fittedCircle_) {
        drawCircle(toCanvas(*fittedCircle_), blue, blueStroke);
    }
    if (fittedEllipse_) {
        const Ellipse& shape = *fittedEllipse_;
        drawEllipse({view.toCanvas(shape.center), view.toCanvasLength(shape.majorRadius),
                     view.toCanvasLength(shape.minorRadius), shape.angle}, blue, blueStroke);
    }

    drawFooter(GridView::footerHeight, footer());
    swapBuffers();
}

void MyCanvas::onMouseButton(int button, int state, int x, int y)
{
    if (button != GLUT_LEFT_BUTTON) {
        return;
    }
    const GridView view(width(), height());
    const Point canvasPoint{static_cast<double>(x), static_cast<double>(y)};

    if (task_ == Task::fit) {
        if (state == GLUT_DOWN) {
            const auto index = view.hitTest(canvasPoint);
            if (index) {
                selected_.flip(*index);
                resetFit();
                refresh();
            }
        }
        return;
    }

    const unsigned plotHeight = height() - std::min(height(), GridView::footerHeight);
    if (state == GLUT_DOWN && y >= 0 && static_cast<unsigned>(y) < plotHeight) {
        dragging_ = true;
        userCircle_ = {view.toGrid(canvasPoint), 0.0};
        raster_ = {};
        refresh();
    } else if (state == GLUT_UP && dragging_) {
        onMouseMotion(x, y);
        dragging_ = false;
        raster_ = rasterize(userCircle_);
        refresh();
    }
}

void MyCanvas::onMouseMotion(int x, int y)
{
    if (!dragging_) {
        return;
    }
    const GridView view(width(), height());
    const Point point = view.toGrid({static_cast<double>(x), static_cast<double>(y)});
    userCircle_.radius = std::hypot(point.x - userCircle_.center.x, point.y - userCircle_.center.y);
    refresh();
}

void MyCanvas::onKeyboard(unsigned char key)
{
    if (key == 27) {
        std::exit(EXIT_SUCCESS);
    }
    if (task_ != Task::fit) {
        return;
    }
    switch (key) {
    case 'c':
    case 'C':
        selected_.reset();
        resetFit();
        break;
    case 'g':
    case 'G':
        generateFit(false);
        break;
    case 'e':
    case 'E':
        generateFit(true);
        break;
    default:
        return;
    }
    refresh();
}

void MyCanvas::resetFit()
{
    fittedCircle_.reset();
    fittedEllipse_.reset();
    fitStatus_.clear();
}

void MyCanvas::generateFit(bool useEllipse)
{
    resetFit();
    std::vector<Point> points;
    points.reserve(selected_.count());
    for (std::size_t index = 0; index < gridPointCount; ++index) {
        if (selected_.test(index)) {
            points.push_back(gridPoint(index));
        }
    }

    if (useEllipse) {
        Ellipse ellipse;
        const FitStatus status = fitEllipse(points, ellipse);
        if (status == FitStatus::success) {
            fittedEllipse_ = ellipse;
        }
        fitStatus_ = fitMessage(status, true);
    } else {
        Circle circle;
        const FitStatus status = fitCircle(points, circle);
        if (status == FitStatus::success) {
            fittedCircle_ = circle;
        }
        fitStatus_ = fitMessage(status, false);
    }
}

std::string MyCanvas::footer() const
{
    if (task_ == Task::fit) {
        return fitStatus_.empty() ? fitControls : fitStatus_ + "  |  G: circle   E: ellipse   C: clear";
    }
    if (dragging_) {
        return "Release to highlight the grid points";
    }
    if (raster_.points.any()) {
        return std::to_string(raster_.points.count()) + " points highlighted  |  Drag to draw again";
    }
    if (userCircle_.radius > 0.0) {
        return "No grid points intersect this circle  |  Drag to draw again";
    }
    return "Left-click and drag to draw a circle";
}

}  // namespace articulus

#include "Geometry.h"
#include "GridView.h"

#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

using namespace articulus;
constexpr double pi = 3.14159265358979323846;

void check(bool condition, const char* message)
{
    if (!condition) {
        throw std::runtime_error(message);
    }
}

bool near(double a, double b, double tolerance = 1.0e-8)
{
    return std::abs(a - b) <= tolerance;
}

std::vector<Point> ellipseSamples(Ellipse ellipse, int count)
{
    const double c = std::cos(ellipse.angle);
    const double s = std::sin(ellipse.angle);
    std::vector<Point> result;
    for (int index = 0; index < count; ++index) {
        const double t = 0.2 + 2.0 * pi * index / count;
        const double u = ellipse.majorRadius * std::cos(t);
        const double v = ellipse.minorRadius * std::sin(t);
        result.push_back({ellipse.center.x + c * u - s * v, ellipse.center.y + s * u + c * v});
    }
    return result;
}

void testGrid()
{
    const Point fractional{3.125, 9.42};
    for (const auto& size : {Point{550, 560}, Point{770, 390}, Point{10, 10}}) {
        const GridView view(static_cast<unsigned>(size.x), static_cast<unsigned>(size.y));
        const Point restored = view.toGrid(view.toCanvas(fractional));
        check(near(restored.x, fractional.x) && near(restored.y, fractional.y),
              "Canvas transforms should round-trip fractional positions");
        for (std::size_t index = 0; index < gridPointCount; ++index) {
            check(view.hitTest(view.toCanvas(gridPoint(index))) == index, "Grid point did not hit itself");
        }
        check(!view.hitTest(view.toCanvas({9.5, 9.5})), "A gap should not select a point");
        check(!view.hitTest(view.toCanvas({-0.8, 0})), "A click beyond the grid should be ignored");
    }
}

void testRasterBounds()
{
    const Rasterization unit = rasterize({{9.0, 9.0}, 1.0});
    check(unit.points.count() == 8, "Unit circle should intersect the eight adjacent cells");
    check(!unit.points.test(9 * gridSide + 9), "Central cell has no unit-circle intersection");
    check(near(unit.innerRadius, 1.0) && near(unit.outerRadius, std::sqrt(2.0)),
          "Bounds should reach the nearest and farthest selected point centers");
    check(rasterize({{9, 9}, 0.5}).points.count() == 5, "Tangent cell intersections should include ties");
    check(rasterize({{9.23, 9.21}, 0.2}).points.count() == 1, "Sub-cell circle should select one point");
    check(rasterize({{9, 9}, 0}).points.none(), "A zero-radius click should leave an empty raster");
    check(rasterize({{-10, -10}, 1}).points.none(), "A circle can miss the whole grid");
    check(rasterize({{0, 0}, std::numeric_limits<double>::quiet_NaN()}).points.none(),
          "A non-finite radius should be ignored");
}

void testOffGridRaster()
{
    const Circle circle{{0.127, 4.319}, 4.836};
    GridSelection sampled;
    constexpr int sampleCount = 140000;
    for (int i = 0; i < sampleCount; ++i) {
        const double angle = 2.0 * pi * i / sampleCount;
        const long x = std::lround(circle.center.x + circle.radius * std::cos(angle));
        const long y = std::lround(circle.center.y + circle.radius * std::sin(angle));
        if (x >= 0 && x < gridSide && y >= 0 && y < gridSide) {
            sampled.set(y * gridSide + x);
        }
    }
    check(sampled == rasterize(circle).points, "Fractional edge circle should match nearest sampled cells");
}

void testCircleFit()
{
    Circle fitted;
    check(fitCircle({{1, 1}, {3, 3}}, fitted) == FitStatus::tooFewPoints, "Two points cannot define a circle");
    check(fitCircle({{1, 1}, {2, 2}, {3, 3}}, fitted) == FitStatus::degenerate, "Line must be rejected");
    check(fitCircle({{1, 1}, {1, 1}, {1, 1}}, fitted) == FitStatus::degenerate,
          "Coincident points must be rejected");
    check(fitCircle({{2, 3}, {6, 3}, {6, 7}}, fitted) == FitStatus::success, "Exact circle fit failed");
    check(near(fitted.center.x, 4) && near(fitted.center.y, 5) && near(fitted.radius, std::sqrt(8.0)),
          "Exact circle returned incorrect parameters");

    const Point center{8.7, 9.35};
    auto noisy = ellipseSamples({center, 5.2, 5.2, 0}, 18);
    for (auto& point : noisy) {
        point = {std::round(point.x), std::round(point.y)};
    }
    check(fitCircle(noisy, fitted) == FitStatus::success, "Noisy circle fit failed");
    check(near(fitted.center.x, center.x, 0.2) && near(fitted.center.y, center.y, 0.2)
          && near(fitted.radius, 5.2, 0.2), "Noisy circle fit is outside the expected tolerance");
    check(fitCircle({{0, 0}, {18, 19}, {17, 18}}, fitted) == FitStatus::success,
          "A non-collinear narrow arc should still fit");
    for (const Point point : {Point{0, 0}, Point{18, 19}, Point{17, 18}}) {
        check(near(std::hypot(point.x - fitted.center.x, point.y - fitted.center.y),
                   fitted.radius, 1.0e-5), "Narrow-arc circle must pass through its three points");
    }
}

void testEllipseFit()
{
    const Ellipse expected{{9.2, 10.35}, 6.1, 2.75, -0.58};
    Ellipse fitted;
    check(fitEllipse(ellipseSamples(expected, 4), fitted) == FitStatus::tooFewPoints,
          "Four points cannot define an ellipse");
    check(fitEllipse({{0, 0}, {1, 1}, {2, 2}, {3, 3}, {4, 4}}, fitted) == FitStatus::degenerate,
          "Line must be rejected for ellipse fitting");
    check(fitEllipse({{3, 3}, {5, 7}, {3, 3}, {8, 8}, {5, 7}}, fitted) == FitStatus::degenerate,
          "Repeated points can leave the conic underdetermined");
    check(fitEllipse(ellipseSamples(expected, 5), fitted) == FitStatus::success, "Exact ellipse fit failed");
    check(near(fitted.center.x, expected.center.x) && near(fitted.center.y, expected.center.y)
          && near(fitted.majorRadius, expected.majorRadius) && near(fitted.minorRadius, expected.minorRadius)
          && near(std::remainder(fitted.angle - expected.angle, pi), 0), "Exact ellipse parameters are incorrect");

    auto noisy = ellipseSamples(expected, 20);
    for (auto& point : noisy) {
        point = {std::round(point.x), std::round(point.y)};
    }
    check(fitEllipse(noisy, fitted) == FitStatus::success, "Noisy ellipse fit failed");
    check(near(fitted.center.x, expected.center.x, 0.25) && near(fitted.center.y, expected.center.y, 0.25)
          && near(fitted.majorRadius, expected.majorRadius, 0.35)
          && near(fitted.minorRadius, expected.minorRadius, 0.35)
          && near(std::remainder(fitted.angle - expected.angle, pi), 0.0, 0.1),
          "Noisy ellipse fit is outside the expected tolerance");
}

void testFullGrid()
{
    std::vector<Point> points;
    for (std::size_t i = 0; i < gridPointCount; ++i) {
        points.push_back(gridPoint(i));
    }
    Circle circle;
    Ellipse ellipse;
    check(fitCircle(points, circle) == FitStatus::success
          && near(circle.center.x, 9.5) && near(circle.center.y, 9.5), "Full-grid circle fit failed");
    check(fitEllipse(points, ellipse) == FitStatus::success
          && std::isfinite(ellipse.majorRadius) && ellipse.minorRadius > 0.0, "Full-grid ellipse fit failed");
}

}  // namespace

int main()
{
    try {
        testGrid();
        testRasterBounds();
        testOffGridRaster();
        testCircleFit();
        testEllipseFit();
        testFullGrid();
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
    std::cout << "PASS: coordinate mapping, hit testing, rasterization, circle fitting, ellipse fitting, full grid\n";
}

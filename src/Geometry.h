#pragma once

#include <bitset>
#include <cstddef>
#include <vector>

namespace articulus {

constexpr int gridSide = 20;
constexpr int gridPointCount = gridSide * gridSide;

struct Point {
    double x = 0.0;
    double y = 0.0;
};

struct Circle {
    Point center;
    double radius = 0.0;
};

struct Ellipse {
    Point center;
    double majorRadius = 0.0;
    double minorRadius = 0.0;
    double angle = 0.0;  // Radians, measured from the positive X axis.
};

using GridSelection = std::bitset<gridPointCount>;

constexpr Point gridPoint(std::size_t index)
{
    return {static_cast<double>(index % gridSide),
            static_cast<double>(index / gridSide)};
}

struct Rasterization {
    GridSelection points;
    double innerRadius = 0.0;
    double outerRadius = 0.0;
};

Rasterization rasterize(Circle circle);

enum class FitStatus { success, tooFewPoints, degenerate, unstable };

FitStatus fitCircle(const std::vector<Point>& points, Circle& circle);
FitStatus fitEllipse(const std::vector<Point>& points, Ellipse& ellipse);

}  // namespace articulus

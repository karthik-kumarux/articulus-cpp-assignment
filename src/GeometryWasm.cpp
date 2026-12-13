#include "Geometry.h"

#include <array>
#include <cstdint>

namespace {

std::array<std::uint8_t, articulus::gridPointCount> grid;
std::array<double, 5> shape;

}  // namespace

extern "C" {

std::uint8_t* grid_buffer()
{
    return grid.data();
}

double* shape_buffer()
{
    return shape.data();
}

int rasterize_grid(double x, double y, double radius)
{
    const auto result = articulus::rasterize({{x, y}, radius});
    for (std::size_t index = 0; index < grid.size(); ++index) {
        grid[index] = result.points.test(index) ? 1 : 0;
    }
    shape = {result.innerRadius, result.outerRadius};
    return static_cast<int>(result.points.count());
}

int fit_grid(int ellipse)
{
    using namespace articulus;
    std::vector<Point> points;
    points.reserve(grid.size());
    for (std::size_t index = 0; index < grid.size(); ++index) {
        if (grid[index]) {
            points.push_back(gridPoint(index));
        }
    }

    if (ellipse) {
        Ellipse result;
        const FitStatus status = fitEllipse(points, result);
        shape = {result.center.x, result.center.y, result.majorRadius,
                 result.minorRadius, result.angle};
        return static_cast<int>(status);
    }
    Circle result;
    const FitStatus status = fitCircle(points, result);
    shape = {result.center.x, result.center.y, result.radius, result.radius, 0.0};
    return static_cast<int>(status);
}

}  // extern "C"

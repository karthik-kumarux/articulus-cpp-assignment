#pragma once

#include "Geometry.h"
#include <algorithm>
#include <cmath>
#include <optional>

namespace articulus {

// Maps continuous grid coordinates to window pixels. A resize changes the view
// while leaving the circle and selection in the same logical coordinates.
class GridView {
public:
    static constexpr unsigned footerHeight = 38;

    GridView(unsigned width, unsigned height)
    {
        constexpr double margin = 18.0;
        const double plotHeight = std::max(1.0, static_cast<double>(height) - footerHeight);
        spacing_ = std::max(1.0, std::min(static_cast<double>(width), plotHeight)
                                      - 2.0 * margin) / (gridSide - 1);
        const double halfSpan = spacing_ * (gridSide - 1) / 2.0;
        origin_ = {0.5 * width - halfSpan, 0.5 * plotHeight - halfSpan};
    }

    Point toCanvas(Point grid) const
    {
        return {origin_.x + spacing_ * grid.x, origin_.y + spacing_ * grid.y};
    }

    Point toGrid(Point canvas) const
    {
        return {(canvas.x - origin_.x) / spacing_, (canvas.y - origin_.y) / spacing_};
    }

    double toCanvasLength(double gridLength) const { return spacing_ * gridLength; }

    std::optional<std::size_t> hitTest(Point canvas) const
    {
        const Point grid = toGrid(canvas);
        if (!(grid.x > -0.5 && grid.x < gridSide - 0.5
              && grid.y > -0.5 && grid.y < gridSide - 0.5)) {
            return std::nullopt;
        }
        const int column = static_cast<int>(std::lround(grid.x));
        const int row = static_cast<int>(std::lround(grid.y));

        const double distance = std::hypot(grid.x - column, grid.y - row) * spacing_;
        if (distance > std::min(9.0, spacing_ * 0.40)) {
            return std::nullopt;
        }
        return static_cast<std::size_t>(row * gridSide + column);
    }

private:
    Point origin_;
    double spacing_;
};

}  // namespace articulus

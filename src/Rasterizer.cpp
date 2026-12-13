#include "Geometry.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace articulus {

Rasterization rasterize(Circle circle)
{
    Rasterization result;
    if (!(circle.radius > 0.0) || !std::isfinite(circle.radius)
        || !std::isfinite(circle.center.x) || !std::isfinite(circle.center.y)) {
        return result;
    }

    constexpr double halfCell = 0.5;
    const double radiusSquared = circle.radius * circle.radius;
    double nearestSquared = std::numeric_limits<double>::infinity();
    double farthestSquared = 0.0;

    for (std::size_t index = 0; index < gridPointCount; ++index) {
        const Point point = gridPoint(index);
        const double dx = std::abs(point.x - circle.center.x);
        const double dy = std::abs(point.y - circle.center.y);

        // The circumference intersects a nearest-point cell exactly when its
        // radius lies between the distances to the closest and farthest cell points.
        const double nearX = std::max(0.0, dx - halfCell);
        const double nearY = std::max(0.0, dy - halfCell);
        const double farX = dx + halfCell;
        const double farY = dy + halfCell;
        const double minSquared = nearX * nearX + nearY * nearY;
        const double maxSquared = farX * farX + farY * farY;
        const double tolerance = 8.0 * std::numeric_limits<double>::epsilon()
                               * std::max(radiusSquared, maxSquared);
        if (radiusSquared < minSquared - tolerance || radiusSquared > maxSquared + tolerance) {
            continue;
        }

        result.points.set(index);
        const double distanceSquared = dx * dx + dy * dy;
        nearestSquared = std::min(nearestSquared, distanceSquared);
        farthestSquared = std::max(farthestSquared, distanceSquared);
    }

    if (result.points.any()) {
        result.innerRadius = std::sqrt(nearestSquared);
        result.outerRadius = std::sqrt(farthestSquared);
    }
    return result;
}

}  // namespace articulus

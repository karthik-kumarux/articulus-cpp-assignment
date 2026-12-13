#include "Geometry.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <limits>
#include <optional>

namespace articulus {
namespace {

constexpr double pi = 3.14159265358979323846;
constexpr double parameterLimit = 1.0e4;  // In normalized grid units.

template <std::size_t N>
using Parameters = std::array<double, N>;

template <std::size_t N>
class LeastSquares {
public:
    void add(const Parameters<N>& row, double target)
    {
        for (std::size_t i = 0; i < N; ++i) {
            right_[i] += row[i] * target;
            for (std::size_t j = 0; j < N; ++j) {
                matrix_[i][j] += row[i] * row[j];
            }
        }
    }

    bool solve(Parameters<N>& result, double damping = 0.0) const
    {
        auto matrix = matrix_;
        auto right = right_;
        double scale = 0.0;
        for (std::size_t i = 0; i < N; ++i) {
            matrix[i][i] += damping * std::max(matrix[i][i], 1.0);
            scale = std::max(scale, matrix[i][i]);
        }

        const double pivotTolerance = 64.0 * std::numeric_limits<double>::epsilon() * scale;
        for (std::size_t column = 0; column < N; ++column) {
            std::size_t pivot = column;
            for (std::size_t row = column + 1; row < N; ++row) {
                if (std::abs(matrix[row][column]) > std::abs(matrix[pivot][column])) {
                    pivot = row;
                }
            }
            if (std::abs(matrix[pivot][column]) <= pivotTolerance) {
                return false;
            }
            std::swap(matrix[column], matrix[pivot]);
            std::swap(right[column], right[pivot]);

            for (std::size_t row = column + 1; row < N; ++row) {
                const double multiplier = matrix[row][column] / matrix[column][column];
                for (std::size_t j = column + 1; j < N; ++j) {
                    matrix[row][j] -= multiplier * matrix[column][j];
                }
                right[row] -= multiplier * right[column];
            }
        }

        for (std::size_t i = N; i > 0; --i) {
            const std::size_t row = i - 1;
            for (std::size_t j = row + 1; j < N; ++j) {
                right[row] -= matrix[row][j] * result[j];
            }
            result[row] = right[row] / matrix[row][row];
        }
        return true;
    }

private:
    std::array<Parameters<N>, N> matrix_{};
    Parameters<N> right_{};
};

struct NormalizedPoints {
    explicit NormalizedPoints(const std::vector<Point>& input)
    {
        assert(!input.empty());
        const double count = static_cast<double>(input.size());
        for (const Point point : input) {
            mean.x += point.x / count;
            mean.y += point.y / count;
        }
        for (const Point point : input) {
            const double x = point.x - mean.x;
            const double y = point.y - mean.y;
            xx += x * x / count;
            xy += x * y / count;
            yy += y * y / count;
        }
        scale = std::sqrt(xx + yy);
        if (!std::isfinite(scale) || scale == 0.0) {
            return;
        }
        xx /= scale * scale;
        xy /= scale * scale;
        yy /= scale * scale;
        points.reserve(input.size());
        for (const Point point : input) {
            points.push_back({(point.x - mean.x) / scale, (point.y - mean.y) / scale});
        }
    }

    bool spansPlane() const { return !points.empty() && xx * yy - xy * xy > 1.0e-12; }

    Point denormalize(double x, double y) const
    {
        return {mean.x + scale * x, mean.y + scale * y};
    }

    std::vector<Point> points;
    Point mean;
    double scale = 0.0;
    double xx = 0.0;
    double xy = 0.0;
    double yy = 0.0;
};

template <std::size_t N>
struct Evaluation {
    void add(const Parameters<N>& derivative, double residual)
    {
        step.add(derivative, -residual);
        cost += residual * residual;
    }

    LeastSquares<N> step;
    double cost = 0.0;
};

// Damped Gauss-Newton with backtracking through the damping factor. Only accept
// steps that improve the actual sum of squared distances.
template <std::size_t N, typename Evaluate>
double refine(Parameters<N>& parameters, Evaluate evaluate)
{
    auto current = evaluate(parameters);
    if (!current) {
        return std::numeric_limits<double>::infinity();
    }

    double damping = 0.001;
    constexpr int iterationLimit = 80;
    for (int iteration = 0; iteration < iterationLimit && current->cost > 1.0e-22; ++iteration) {
        Parameters<N> delta{};
        if (!current->step.solve(delta, damping)) {
            break;
        }
        auto trial = parameters;
        for (std::size_t i = 0; i < N; ++i) {
            trial[i] += delta[i];
        }
        const auto next = evaluate(trial);
        if (next && next->cost < current->cost) {
            const double improvement = current->cost - next->cost;
            parameters = trial;
            current = next;
            damping = std::max(1.0e-10, damping * 0.25);
            if (improvement <= 1.0e-13 * current->cost) {
                break;
            }
        } else {
            damping *= 8.0;
            if (damping > 1.0e9) {
                break;
            }
        }
    }
    return current->cost;
}

bool validExtent(double x, double y, double radius)
{
    return std::hypot(x, y) < parameterLimit
           && radius > 1.0 / parameterLimit && radius < parameterLimit;
}

std::optional<Evaluation<3>> evaluateCircle(const std::vector<Point>& points,
                                            const Parameters<3>& parameters)
{
    const auto [x, y, radius] = parameters;
    if (!validExtent(x, y, radius)) {
        return std::nullopt;
    }

    Evaluation<3> evaluation;
    for (const Point point : points) {
        const double dx = x - point.x;
        const double dy = y - point.y;
        const double distance = std::hypot(dx, dy);
        const double inverse = distance > 1.0e-14 ? 1.0 / distance : 0.0;
        evaluation.add({dx * inverse, dy * inverse, -1.0}, distance - radius);
    }
    return evaluation;
}

// In a quadrant, the closest point lies on the ellipse normal through the
// input. For a >= b and y > 0, the constraint is monotone in s.
Point closestInQuadrant(double x, double y, double a, double b)
{
    const double axisDifference = (a - b) * (a + b);
    if (y < 1.0e-14) {
        if (a * x >= axisDifference) {
            return {a, 0.0};
        }
        const double unitX = a * x / axisDifference;
        return {a * unitX, b * std::sqrt(std::max(0.0, 1.0 - unitX * unitX))};
    }

    const double ax = a * x;
    const double by = b * y;
    double lower = by;
    double upper = std::hypot(ax, by);
    for (int iteration = 0; iteration < 52; ++iteration) {
        const double middle = std::sqrt(lower * upper);
        if (middle <= lower || middle >= upper) {
            break;
        }
        const double u = ax / (axisDifference + middle);
        const double v = by / middle;
        if (u * u + v * v > 1.0) {
            lower = middle;
        } else {
            upper = middle;
        }
    }
    const double s = (lower + upper) * 0.5;
    const double u = ax / (axisDifference + s);
    const double v = by / s;
    const double length = std::hypot(u, v);
    return {a * u / length, b * v / length};
}

Point closestOnEllipse(double x, double y, double a, double b)
{
    const double absX = std::abs(x);
    const double absY = std::abs(y);
    Point nearest;
    if (a >= b) {
        nearest = closestInQuadrant(absX, absY, a, b);
    } else {
        const Point swapped = closestInQuadrant(absY, absX, b, a);
        nearest = {swapped.y, swapped.x};
    }
    return {std::copysign(nearest.x, x), std::copysign(nearest.y, y)};
}

std::optional<Evaluation<5>> evaluateEllipse(const std::vector<Point>& points,
                                             const Parameters<5>& parameters)
{
    const auto [x, y, logA, logB, angle] = parameters;
    const double a = std::exp(logA);
    const double b = std::exp(logB);
    if (!validExtent(x, y, a) || !validExtent(x, y, b) || !std::isfinite(angle)) {
        return std::nullopt;
    }

    const double c = std::cos(angle);
    const double s = std::sin(angle);
    Evaluation<5> evaluation;
    for (const Point point : points) {
        const double dx = point.x - x;
        const double dy = point.y - y;
        const double u = c * dx + s * dy;
        const double v = -s * dx + c * dy;
        const Point nearest = closestOnEllipse(u, v, a, b);
        const double gradientX = nearest.x / (a * a);
        const double gradientY = nearest.y / (b * b);
        const double inverse = 1.0 / std::hypot(gradientX, gradientY);
        const double nx = gradientX * inverse;
        const double ny = gradientY * inverse;
        const double residual = nx * (u - nearest.x) + ny * (v - nearest.y);

        // The closest-point parameter moves tangentially during a fit step.
        // Only the normal projections of the five shape derivatives contribute.
        evaluation.add({-c * nx + s * ny, -s * nx - c * ny,
                        -nx * nearest.x, -ny * nearest.y,
                        nx * nearest.y - ny * nearest.x}, residual);
    }
    return evaluation;
}

std::optional<Parameters<5>> conicSeed(const Parameters<5>& coefficients)
{
    // The quadratic part has trace two. Its eigenvalues are 1 +/- spread.
    const auto [d, e, f, g, h] = coefficients;
    const double spread = std::hypot(d, e);
    const double determinant = 1.0 - spread * spread;
    if (spread >= 1.0 - 1.0e-12) {
        return std::nullopt;
    }

    const double x = -0.5 * ((1.0 - d) * f - e * g) / determinant;
    const double y = -0.5 * ((1.0 + d) * g - e * f) / determinant;
    const double height = -0.5 * (f * x + g * y) - h;
    if (height <= 0.0) {
        return std::nullopt;
    }
    return Parameters<5>{x, y, 0.5 * std::log(height / (1.0 - spread)),
                         0.5 * std::log(height / (1.0 + spread)),
                         0.5 * std::atan2(e, d) + pi / 2.0};
}

}  // namespace

FitStatus fitCircle(const std::vector<Point>& points, Circle& circle)
{
    if (points.size() < 3) {
        return FitStatus::tooFewPoints;
    }
    const NormalizedPoints data(points);
    if (!data.spansPlane()) {
        return FitStatus::degenerate;
    }

    LeastSquares<3> system;
    for (const Point point : data.points) {
        system.add({2.0 * point.x, 2.0 * point.y, 1.0},
                   point.x * point.x + point.y * point.y);
    }
    Parameters<3> parameters{};
    if (!system.solve(parameters)) {
        return FitStatus::degenerate;
    }
    parameters[2] = std::sqrt(parameters[2] + parameters[0] * parameters[0]
                                            + parameters[1] * parameters[1]);
    const double cost = refine(parameters, [&](const auto& shape) {
        return evaluateCircle(data.points, shape);
    });
    if (!std::isfinite(cost)) {
        return FitStatus::unstable;
    }
    circle = {data.denormalize(parameters[0], parameters[1]), data.scale * parameters[2]};
    return FitStatus::success;
}

FitStatus fitEllipse(const std::vector<Point>& points, Ellipse& ellipse)
{
    if (points.size() < 5) {
        return FitStatus::tooFewPoints;
    }
    const NormalizedPoints data(points);
    if (!data.spansPlane()) {
        return FitStatus::degenerate;
    }

    LeastSquares<5> system;
    for (const Point point : data.points) {
        const double x2 = point.x * point.x;
        const double y2 = point.y * point.y;
        system.add({x2 - y2, 2.0 * point.x * point.y, point.x, point.y, 1.0}, -x2 - y2);
    }
    Parameters<5> coefficients{};
    if (!system.solve(coefficients)) {
        return FitStatus::degenerate;
    }

    const auto evaluate = [&](const auto& shape) { return evaluateEllipse(data.points, shape); };
    const double spread = std::hypot(data.xx - data.yy, 2.0 * data.xy);
    // Start with the algebraic fit if it represents an ellipse, then try
    // the covariance seed as protection against convergence to a poor minimum.
    auto solution = conicSeed(coefficients);
    double bestCost = std::numeric_limits<double>::infinity();
    if (solution) {
        bestCost = refine(*solution, evaluate);
    }
    if (bestCost > 1.0e-18) {
        Parameters<5> covariance{0.0, 0.0, 0.5 * std::log1p(spread), 0.5 * std::log1p(-spread),
                                 0.5 * std::atan2(2.0 * data.xy, data.xx - data.yy)};
        const double covarianceCost = refine(covariance, evaluate);
        if (covarianceCost < bestCost) {
            solution = covariance;
            bestCost = covarianceCost;
        }
    }
    if (!solution || !std::isfinite(bestCost)) {
        return FitStatus::unstable;
    }

    auto [x, y, logA, logB, angle] = *solution;
    if (logB > logA) {
        std::swap(logA, logB);
        angle += pi / 2.0;
    }
    ellipse = {data.denormalize(x, y), data.scale * std::exp(logA),
               data.scale * std::exp(logB), std::remainder(angle, pi)};
    return FitStatus::success;
}

}  // namespace articulus

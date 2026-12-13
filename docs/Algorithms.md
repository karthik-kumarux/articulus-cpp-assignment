# Algorithms

## Grid coordinates

The point at column `i` and row `j` has logical coordinates `(i, j)`, with both indices ranging from 0 to 19. `GridView` applies one scale and a translation when drawing, and applies the inverse transformation when handling the mouse. The uniform scale preserves geometry in rectangular windows. Rasterization stores the inverse mouse position as a pair of doubles so a center can lie anywhere between dots. Point selection uses nearest-integer coordinates with a click tolerance and ignores clicks in the gaps.

## Circle rasterization

Each dot represents a square cell with edges half a grid unit from that dot's center. Every location in that cell has the dot as one of its nearest points on the grid. A circle selects the dot when its circumference intersects that cell. Shared boundaries can select both adjoining dots. The outer rows and columns use the same cell size, so the finite grid clips the rasterization.

For a dot with absolute offsets `dx` and `dy` from the circle center, the closest location within the cell has component distances `max(0, dx - 0.5)` and `max(0, dy - 0.5)`. The farthest corner has distances `dx + 0.5` and `dy + 0.5`. Squaring and adding each pair gives a minimum and maximum squared distance. The test is inclusive because the distance varies continuously across the square. A small floating-point tolerance preserves tangencies.

During the same pass, the algorithm tracks the minimum and maximum squared distances to the **centers of selected dots**. Their square roots give the red bounds, with the same center as the user circle. With an empty raster there are no bounds to draw. A click without movement clears the previous result and returns an empty raster. A bound of radius zero appears as a point at the center.

This pass takes one constant-cost test per dot, or **O(w × h)**, and needs only two square roots for nonempty bounds. The selection uses one bit per grid point. Clipping to the grid and fractional centers require no separate cases in the scan.

## Best-fit circle

The fitter translates the selected points to their centroid and scales by their root-mean-square distance from it. Centering and scaling keep the least-squares coefficients comparable. The normalized covariance determinant detects coincident or collinear points.

An initial circle is obtained by minimizing the algebraic error in `2a·x + 2b·y + q = x² + y²`. This is a three-variable linear least-squares system. Solving its normal equations with partial pivoting gives center `(a, b)` and radius `√(a² + b² + q)`.

The second stage minimizes the sum of squared **radial distances** `(hypot(x - a, y - b) - r)²`. The Jacobian of that signed residual gives a search direction for the center and radius. Damped Gauss–Newton raises the damping after a rejected step and lowers it after an accepted step. Every accepted step lowers the geometric error. The final center and radius are converted back to grid units.

The solver requires at least three noncollinear points. It accumulates fixed-size systems in one pass through the selection per iteration, so time is **O(k × n)** for `n` points and `k` iterations, with a fixed iteration cap.

## Best-fit ellipse

The extra-credit fit minimizes the squared **orthogonal distances** to a rotated ellipse. Its five parameters are the center, two log semiaxes, and the rotation. Log semiaxes keep the fitted radii positive during refinement.

Two initial shapes help with incomplete arcs and noisy selections. One comes from a conic with its quadratic trace fixed at two. Its five coefficients are fitted by linear least squares. If the quadratic part is positive definite and the conic has a real interior, its eigenvectors and eigenvalues give the axis directions and semiaxes. The other seed uses the centroid and covariance directions of the selected points. The solution with the lower geometric error is kept.

For each point, rotate it into the ellipse's local frame and reflect it into the first quadrant. With semiaxes `a ≥ b`, the closest boundary point lies on a normal through the input. For a point strictly above the local major axis, the constraint reduces to the monotone equation

```text
(a·x / (a² - b² + s))² + (b·y / s)² = 1
```

Positive `s` lies between `b·y` and `hypot(a·x, b·y)`. Bisection with a geometric midpoint handles a wide range of distances. A direct axis calculation handles points on the major axis, where there can be two equally close boundary points. The signed normal distance is the residual. Projecting each parameter derivative onto that normal supplies the Jacobian for the same damped least-squares solver used for circles.

The ellipse needs at least five points with independent conic constraints. Its time is **O(k × n × b)**, with fixed caps on the optimizer iterations and the closest-point solve. The normalized coordinates impose generous limits on center distance and radii to keep pathological fits renderable. For either curve, nonlinear refinement finds a local fit. Short or unevenly sampled arcs can give poorly determined centers or axes, and ordinary least squares is sensitive to outliers.

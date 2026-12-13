# Testing report

Both applications were compiled as Win32 GUI executables on Windows using LLVM-MinGW 20261202 with Clang 23.1.7. The build enables compiler warnings and treats them as errors. Both executables were launched independently with the supplied GLUT DLL. The Visual Studio 2022 solution is included for MSBuild users. Build execution was verified with LLVM-MinGW on this machine.

## Automated geometry checks

`build-llvm.ps1` builds and runs `tests/GeometryTests.cpp`. The checks use only the geometry and coordinate mapping code, so they run without an OpenGL window.

| Check | Observed result | Status |
| --- | --- | --- |
| Grid mapping and hit testing | Fractional coordinates round-tripped across square, rectangular, and very small views. All 400 dots could be hit at their centers, and gaps and off-grid clicks were ignored. | Pass |
| Raster cells and bounding circles | A unit circle centered on a grid point selected its eight neighbors with bounds of 1 and √2. Tangencies, sub-cell circles, zero radius, and circles missing the grid behaved as expected. | Pass |
| Fractional and clipped raster | The analytical raster matched nearest cells from 140,000 sample positions on a fractional circle intersecting the edge. | Pass |
| Circle fit | Recovered a known three-point circle and fit a narrow arc and rounded samples within the specified tolerances. Rejected insufficient, collinear, and coincident samples. | Pass |
| Ellipse fit | Recovered the center, axes, and angle of an exact rotated five-point ellipse. Fit rounded samples within the specified tolerances and rejected insufficient and underdetermined samples. | Pass |
| Full grid | Both fitting methods returned finite results for all 400 points. | Pass |

## Windows interaction checks

| Check | Observed result | Status |
| --- | --- | --- |
| Startup | Both programs opened one window with a gray 20 × 20 grid and a controls footer. | Pass |
| Drag preview | A temporary trace build recorded a rendered circle of positive radius while the mouse button was still held. The release displayed the raster and bounds. | Pass |
| Raster release | A drag starting between dots produced 48 blue dots, a thick blue original circle, and two thin red circles. | Pass |
| Redraw, resize, and reset | A second drag replaced the prior selection with a partly clipped 24-point raster. Maximizing preserved the circle and those 24 points. A click without a drag cleared the previous raster. | Pass |
| Selection editing | Clicking toggled a dot in both directions. A click between dots left the six-point selection intact. | Pass |
| Circle generation | **G** drew a fitted circle around the six selected points. Pressing **G** on an empty grid had already shown the minimum-point guidance. | Pass |
| Ellipse generation | **E** replaced the fitted circle with a rotated ellipse for the same six points. | Pass |
| Clear and close | **C** restored the fitting app's gray grid and removed the curve. **Esc** closed the rasterizer cleanly. | Pass |

[Initial raster grid](screenshots/01-initial-grid.jpg) · [Rasterized circle](screenshots/02-circle-rasterization.jpg) · [Initial fitting grid](screenshots/03-fitting-grid.jpg) · [Selected points](screenshots/04-selected-points.jpg) · [Best-fit circle](screenshots/05-best-fit-circle.jpg) · [Best-fit ellipse](screenshots/06-best-fit-ellipse.jpg)

## Browser version

The WebAssembly build uses the same C++ geometry. Browser checks in Chrome exercised the following behavior.

| Check | Observed result |
| --- | --- |
| Rasterization | An off-grid drag showed a blue preview, then highlighted points and both bounds on release. A new drag cleared the previous raster. |
| Circle and ellipse fitting | The circle shortcut rejected an empty selection. Both curve fits drew their results for the same six points. Clearing removed the fit and reset the dots. |
| Keyboard selection | Arrow keys moved the focus across the grid, and Space toggled the focused dot in both directions. |
| In-page video | **Demo** opened and played the 32-second recording. Closing the dialog paused the video and preserved the fitted ellipse. |
| Mobile layout and input | The page fit a 390-pixel viewport without horizontal scrolling. A touch drag produced the raster and bounds. |

# Articulus C++ assignment

Two C++17 Windows applications share a 20 × 20 grid and the supplied GLUT canvas. One rasterizes a circle drawn with the mouse. The other fits a circle or, for extra credit, a rotated ellipse to selected grid points.

## Preview

<table>
  <tr>
    <th>Circle rasterization</th>
    <th>Best-fit ellipse</th>
  </tr>
  <tr>
    <td><img src="docs/screenshots/02-circle-rasterization.jpg" width="340" alt="Blue raster points between two red circles"></td>
    <td><img src="docs/screenshots/06-best-fit-ellipse.jpg" width="340" alt="Blue rotated ellipse fitted to six selected grid points"></td>
  </tr>
</table>

### Interactive browser version

The browser version has **Rasterize** and **Best fit** modes on the same 20 × 20 grid. The **Demo** button plays the 32-second screen recording in a dialog on the page. The browser runs the same C++ geometry code as the desktop programs through WebAssembly.

For a local preview, start a static server from the repository root and open `http://localhost:8000`.

```powershell
python -m http.server 8000 --directory demo
```

For Vercel, use the repository root as **Root Directory**. [vercel.json](vercel.json) serves the `demo` directory as the site and redirects the previous `/demo/` URL to the home page. The WebAssembly module is included, so deployment requires no compilation.

Rebuild `demo/geometry.wasm` after changing the C++ geometry or its browser interface. Use Zig 0.15.2, or pass its executable path with `-Zig`.

```powershell
.\build-web.ps1
```

## Run and controls

Keep the supplied `glut32.dll` in the same directory as the executables.

| Application | Controls |
| --- | --- |
| `CircleRasterization.exe` | Left-click in the plot area and drag to preview a circle. Release to highlight the nearest points and display the original circle and the two red bounds. Start another drag to clear the previous result. |
| `BestFitCircle.exe` | Click dots to toggle their selection. Press **G** to fit a circle, **E** to fit an ellipse, and **C** to clear the selection and fitted curve. |

Press **Esc** to close either app. Both preserve the geometry and selection as the window changes size.

## Build on Windows

The solution targets 32-bit Windows to match the supplied GLUT binary. The only libraries used by the applications are the standard C++ and Windows libraries, OpenGL, and the GLUT files in `vendor/glut`.

### Visual Studio

1. Open `Articulus.sln` in Visual Studio 2022 with the Desktop development with C++ workload, the v143 tools, and a Windows SDK.
2. Select **Release** and **Win32**, then build the solution.
3. Launch either program from its project subdirectory under `build\vs-Win32\Release\`. The build copies `glut32.dll` beside each executable.

### LLVM-MinGW

Open PowerShell in the submission directory and run the command below. Provide the path to the 32-bit-targeting compiler from a Windows LLVM-MinGW UCRT distribution. The script builds both programs, copies the GLUT runtime, and builds and runs the geometry tests.

```powershell
.\build-llvm.ps1 -Compiler 'C:\path\to\llvm-mingw\bin\i686-w64-mingw32-clang++.exe'
```

The output directory is `build\llvm-win32\`. The test executable is `GeometryTests.exe`.

## Design and verification

- [Algorithm explanation](docs/Algorithms.md) covers nearest-point cells, circle bounds, fitting objectives, and numerical limits.
- [Testing report](docs/Testing.md) records the build, geometry checks, and Windows interaction tests.
- The starter's GLUT header, library, and runtime are included in `vendor/glut`.

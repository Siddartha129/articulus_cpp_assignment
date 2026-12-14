# Articulus C++ Assignment

Solutions to the Articulus Software Engineer (C++) assignment, built on the supplied Visual Studio 2013 GLUT skeleton.

| Problem | What it does | Folder |
|---|---|---|
| 1. Circle rasterization | Drag a circle over a 20x20 grid. On release, the grid points that best represent the circle turn blue, the original circle is drawn thick blue, and the inner and outer circles of the highlighted points are drawn thin red. | `Problem1_CircleRasterization` |
| 2. Best-fit circle | Click grid points to select or deselect them. **G** draws the circle that best fits the selected points, **C** resets the grid. | `Problem2_BestFitCircle` |

The extra-credit ellipse was not attempted.

## Requirements

- Windows with Visual Studio 2013 or newer (the projects use the `v120` toolset like the supplied skeleton; newer versions offer to retarget the projects on first open, accept that).
- Nothing else. The GLUT files supplied with the assignment (`glut.h`, `glut32.lib`, `glut32.dll`) are included in each project folder. No third-party libraries are used.

## Build and run

1. Open `Articulus.sln`.
2. Choose the **Debug** or **Release** configuration, platform **Win32** (the supplied `glut32.lib` is 32-bit).
3. Right-click **Problem1_CircleRasterization** or **Problem2_BestFitCircle**, choose *Set as Startup Project*, then press **F5**.

The solution contains three projects: the two applications, and `GeometryTests`, a console program that tests the geometry code (see Tests below).

If the build cannot find `glut32.dll` at run time, run from Visual Studio (the working directory is the project folder, which holds the DLL) or copy `glut32.dll` next to the `.exe`.

## Controls

**Problem 1**

| Input | Action |
|---|---|
| Left button down | Sets the circle centre at the exact mouse position (not snapped to a grid point) and resets the previous result |
| Drag | Updates the radius; the circle follows the mouse |
| Left button up | Highlights the nearest grid points and draws the original, inner and outer circles |
| ESC | Quit |

**Problem 2**

| Input | Action |
|---|---|
| Left click on a grid point | Toggles it between gray (unselected) and blue (selected) |
| G | Draws the best-fit circle through the selected points |
| C | Resets the grid and removes the circle |
| ESC | Quit |

The bottom line of the window shows the result (point count, radii, fitted circle) or the reason a circle cannot be fitted (fewer than three points, collinear points). The window can be resized and the grid scales with it.

## Project layout

```
Articulus.sln
Common/                 Code shared by both programs
  Canvas.h/.cpp           Supplied canvas, extended (see "Changes to the supplied code")
  GridConfig.h            Grid size, margins and other constants
  RenderStyle.h           Colours and pen widths
  GeometryUtils.h/.cpp    Point2D, Circle2D, distance, rounding helpers
  GridModel.h/.cpp        Selection state of the 400 points
  GridLayout.h/.cpp       Canvas space <-> grid space, picking the point under the mouse
  CircleRasterizer.h/.cpp Problem 1 algorithm
  CircleFitter.h/.cpp     Problem 2 algorithm
  LinearSolver.h/.cpp     Gaussian elimination with partial pivoting
Problem1_CircleRasterization/   main.cpp, MyCanvas.*, glut files, project file
Problem2_BestFitCircle/         main.cpp, MyCanvas.*, glut files, project file
Tests/                  Console tests of the geometry code
Documentation/          Algorithms.md, Testing_Report.md, Screenshots/
```

`MyCanvas` in each program only handles input, state and drawing. All geometry lives in classes that do not call OpenGL, which is why it can be tested on its own.

## Algorithms in short

Full explanations, equations and proofs are in [`Documentation/Algorithms.md`](Documentation/Algorithms.md).

- **Two coordinate spaces.** The mouse and drawing use canvas pixels; all geometry is done in grid space, where the point in column *c*, row *r* is at exactly (*c*, *r*). `GridLayout` converts between them. The circle centre is kept exactly as clicked.
- **Circle rasterization.** The circle is intersected with every grid column and every grid row. In each intersection the nearest grid point on that line is selected. Every selected point is provably within half a grid unit of the circle, the selected points form a closed ring without gaps, and the work is O(N) instead of testing all N x N points. The inner and outer circles use the smallest and largest distance from the centre to the selected points.
- **Best-fit circle.** An algebraic least-squares fit (a 3x3 system solved by Gaussian elimination with partial pivoting) gives a starting circle. It is then refined by minimising the true geometric distances with a damped Gauss-Newton iteration over the centre only (the best radius for a given centre is the mean distance). This matters for points on a short arc, where the algebraic fit is biased. Collinear, repeated and too few points are detected and reported instead of drawing a wrong circle.

## Tests

The geometry code has its own console tests (no OpenGL needed). In Visual Studio, set `GeometryTests` as the startup project and run it; it prints each check that fails and ends with a summary, exit code 0 meaning all passed. On Linux:

```
make -f Tools/linux.mk test
```

Results and the manual test table are in [`Documentation/Testing_Report.md`](Documentation/Testing_Report.md).

## Changes to the supplied code

`Canvas.h/.cpp` moved to `Common/` and gained:

- `onMouseMotion()` and its GLUT registration (`glutMotionFunc`), which the skeleton lacked. Without it a drag cannot update the radius.
- `drawPointF()` and `drawCircleF()`: floating-point positions, a pen width parameter, and (for circles) enough line segments to look smooth at any radius.
- `drawText()` for the help and status lines.

The original `drawPoint()` and `drawCircle()` are unchanged in behaviour. `main.cpp` and `MyCanvas` follow the skeleton's structure.

## Design decisions and limitations

- "Nearest points" has no single definition; the one used here and the reasons are in `Documentation/Algorithms.md`.
- A circle too small to come near any grid point (for example a click without dragging) highlights nothing; the status line says so.
- While dragging, the circle is shown as a thick blue circle. On release it stays, and the red circles and blue points appear.
- In Problem 2, changing the selection removes the old circle, because it no longer fits the selection. Press G again to fit.
- A nearly collinear selection gives a valid but very large circle; only the visible part is drawn.
- Development and automated checks were done on Linux (g++ and freeglut, headless). The Visual Studio solution was written to match the supplied project but still has to be built on Windows; see the status note in `Documentation/Testing_Report.md`.

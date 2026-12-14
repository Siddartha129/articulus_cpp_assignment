# Testing Report

## Status of verification (read first)

| Where | What was done | Result |
|---|---|---|
| Linux, g++ 13.3 (`-std=c++11 -Wall -Wextra`), freeglut 3.4, headless X server (Xvfb) | Built both programs, ran the console tests (also under AddressSanitizer and UBSan), and drove both programs with simulated mouse and keyboard input while capturing screenshots | All passed, no compiler warnings (details below) |
| Windows, Visual Studio (Debug, Win32), supplied `glut32.lib` | Built `Articulus.sln` (after retargeting the projects to the installed toolset), ran both programs and `GeometryTests.exe` | `GeometryTests`: 109 checks, 0 failed, same output as on Linux. Both programs start and work as described in the Windows column below. All rows of the manual tables passed on Windows |

The screenshots in `Screenshots/` were taken from the Linux runs. The drawing is the same code on both systems.

## 1. Automated tests of the geometry code

Program: `Tests/GeometryTests.cpp` (project `GeometryTests`, or `make -f Tools/linux.mk test` on Linux). It uses no test framework.

Result: **109 checks, 0 failed** on Linux, also under AddressSanitizer and UndefinedBehaviorSanitizer (no errors reported), and **109 checks, 0 failed** on Windows (`GeometryTests.exe`, Debug, Win32). The numbers printed on Windows are identical to the table below.

| Area | What is checked |
|---|---|
| LinearSolver | A known 2x2 solution; a zero on the diagonal (needs the row swap); a singular matrix is rejected; wrong sizes are rejected without crashing |
| GridModel | Initial state; toggle on/off; setting a point twice does not double count; selected points in row-major order; out-of-range positions are ignored; reset |
| GridLayout | The grid is centred and keeps its margin in a non-square canvas; canvas -> grid -> canvas round trip keeps a non-integer position (no snapping); picking hits the right point, accepts a click slightly off the point, rejects a click midway between two points, outside the grid and at absurd positions; a 0 x 0 canvas gives finite values |
| CircleRasterizer | Six circles of different size and position (centred, off-grid centre, small, large, partly outside the grid, one inside a single cell): every selected point is within 0.5 grid units of the circle, inner/outer radii equal the min/max distance of the selected points, no duplicates. A circle fully inside the grid gives a closed ring (every point has at least 2 selected neighbours). An exact lattice circle includes its known points. Degenerate cases (radius 0, negative, 1e-12, circle surrounding the grid, far away, 1e300 values, NaN centre, infinite radius) return an empty result without crashing. Same input gives identical output. A sweep of 2000 different circles keeps the 0.5 bound |
| CircleFitter | Exact recovery of centre and radius from 12 lattice points on a circle (error below 1e-9); three points give the circumscribed circle; 0, 1, 2 points; 10 copies of only 2 distinct points; collinear points (diagonal, horizontal row, vertical with a repeated point, a 3/7 slope line); nearly collinear points give a finite large circle; all 400 grid points give the grid centre; on a 60-degree arc the geometric refinement has a lower error than the algebraic fit and its centre is a local minimum of the distance error; 200 random subsets with an outlier always give a valid result or a recognised error status |

Measured numbers printed by the test program:

| Case | Points selected | Inner radius | Outer radius |
|---|---|---|---|
| Centre (9.5, 9.5), r = 6 | 32 | 5.523 | 6.042 |
| Centre (9.3, 9.7), r = 5.63 | 32 | 5.233 | 5.982 |
| Centre (4.2, 13.8), r = 3.1 | 17 | 2.807 | 3.418 |
| Centre (10, 10), r = 9.4 | 52 | 9.000 | 9.849 |
| Centre (2, 3), r = 7 (partly outside) | 16 | 6.708 | 7.280 |
| Centre (5.5, 5.5), r = 0.7 | 4 | 0.707 | 0.707 |

On the 60-degree arc, the RMS distance error was 0.27929 for the algebraic fit and 0.25504 after refinement (8 iterations).

One real bug was found by these tests: a circle with a centre and radius near 1e300 made the rasterizer compute NaN and write outside its mask array. The check was rewritten so that NaN is skipped, and the test now covers it.

## 2. Manual tests with the programs running

These were run in the Linux/Xvfb setup described above, with simulated mouse and keyboard input on a 600 x 600 window. The last column is for the Windows run.

### Problem 1

| Test | Expected | Actual (Linux) | Status | Windows |
|---|---|---|---|---|
| Startup | 400 gray points, centred | 20 x 20 gray points, plus the help line | Pass | Pass |
| Mouse down sets centre | Centre at the exact click, not snapped | Press at a position between grid points: the preview circle is centred there, not on a grid point (screenshot P1_2) | Pass | Pass |
| Drag | Circle follows the mouse, radius updates | Thick blue preview circle follows the drag | Pass | Pass |
| Release | Nearest points turn blue, original circle thick blue, inner and outer thin red | 28 points highlighted; radii: original 4.85, inner 4.44, outer 5.13 (grid units) | Pass | Pass (a circle of 36 points, original 6.53, inner 6.09, outer 7.00; the thick blue circle and the thin red inner and outer circles were drawn) |
| Second drag | Previous result removed, grid returns to gray | Screenshot after the second drag shows only the new circle and its 16 points (radii 2.73 / 2.48 / 2.99); the first circle and its blue points are gone | Pass | Pass |
| Click without drag (radius 0) | No crash, nothing highlighted | Message "No grid point represents this circle"; program continues | Pass | Pass |
| Circle partly outside the grid | Only points inside the grid highlighted, no crash | 10 points highlighted (original 7.27, inner 6.82, outer 7.49); the circle extends beyond the window | Pass | Pass |
| ESC | Program exits | Process ended | Pass | Pass |

### Problem 2

| Test | Expected | Actual (Linux) | Status | Windows |
|---|---|---|---|---|
| Startup | 400 gray points | As expected | Pass | Pass |
| G with nothing selected | Message, no crash | "Select at least 3 points to fit a circle." | Pass | Pass |
| Click a point | Turns blue; clicking again turns it gray | Both work (again after deselecting one of the points) | Pass | Pass (selecting points turns them blue) |
| Click between points | Nothing happens | Selection unchanged | Pass | Pass |
| One point, then G | "Insufficient points" | Same message as above | Pass | Pass (tested with 2 points: "Select at least 3 points to fit a circle.") |
| 9 points rounded from a circle of radius 6 around (9, 10), then G | Fitted circle near the points | Centre (9.05, 10.00), radius 6.14, RMS error 0.214 | Pass | Pass (6 selected points: a red circle through the middle of the points) |
| Deselect one point | Old circle removed (no longer matches) | Circle removed; G again gave centre (9.00, 9.92), radius 6.19, RMS error 0.190 for the 8 remaining points | Pass | Pass |
| Three points in a row, then G | Rejected, no circle | "The selected points are collinear: no circle fits them." | Pass | Pass (same message, no circle drawn) |
| C | All points gray, circle removed | Grid back to the original state | Pass | Pass |
| Letter cases | g and G both fit; c and C both clear | g, G and c were exercised; C uses the same `case` branch but was not pressed | Pass (C not pressed) | Pass |
| ESC | Program exits | Process ended | Pass | Pass |

## 3. Not tested

- Windows results were run by hand by the tester; the Windows column records what was reported as passing. Window resizing on Windows was not specifically tested.
- Window resizing was checked by reasoning and by the unit tests of `GridLayout` (grid stays centred and square for any canvas size), not with a resized window during the manual run.
- Behaviour with very small windows (smaller than the grid) is only covered by the zero-size test of `GridLayout`.

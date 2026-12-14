# Algorithm Explanation

This document explains the algorithms and design of both programs. File names refer to the `Common/` folder unless stated otherwise.

## 1. Structure

```
 MyCanvas (per program)      input events, application state, drawing calls
        |
        +-- GridLayout       canvas pixels <-> grid units, picks the point under the mouse
        +-- GridModel        which of the 400 points are selected
        +-- CircleRasterizer Problem 1 (pure geometry, no OpenGL)
        +-- CircleFitter     Problem 2 (pure geometry, no OpenGL)
                 \-- LinearSolver   Gaussian elimination
        +-- Canvas           supplied GLUT/OpenGL wrapper (extended)
```

The geometry classes never call OpenGL. They take and return plain numbers, so they can be unit tested (`Tests/GeometryTests.cpp`) and reused. Constants (grid size, margin, click radius, colours, pen widths) are defined once, in `GridConfig.h` and `RenderStyle.h`.

## 2. Two coordinate spaces

The assignment asks to keep the canvas and the grid separate.

- **Canvas space**: continuous pixels, origin top left, Y pointing down. Mouse positions and drawing use it.
- **Grid space**: units of one grid spacing; the point in column *c* and row *r* is at exactly (*c*, *r*), for *c*, *r* = 0..19.

`GridLayout::fitToCanvas(w, h)` computes the mapping from the window size: the grid side is `min(w, h) * (1 - 2 * margin)`, the spacing is that side divided by 19, and the grid is centred. The same scale is used on both axes, so a circle in grid space is a circle on screen. The mapping is

```
canvas = origin + grid * spacing          grid = (canvas - origin) / spacing
```

It is recomputed whenever the window is resized, so the grid, and any circle stored in grid space, resize with the window.

The mouse reports the index of a pixel; the application uses that pixel's centre (index + 0.5) as the position. The circle centre is converted to grid space as a floating-point number and is never rounded to a grid point.

## 3. Problem 1: circle rasterization

### 3.1 Radius from dragging

On button press the centre *C* is stored. While the button is down, each motion event sets the radius to the Euclidean distance from *C* to the mouse, `r = sqrt(dx^2 + dy^2)`, computed in grid space in floating point. The Canvas skeleton did not deliver motion events, so `onMouseMotion` and a `glutMotionFunc` callback were added.

### 3.2 What "nearest to the circle" means

The assignment leaves this open, so a definition was chosen and justified. Two obvious choices were rejected:

- *All points inside the circle*: wrong, that is a disc, not a circle.
- *All points with `| distance - r | < tolerance`*: needs a tolerance. A small one leaves gaps where the circle passes between points, a large one gives a thick band with several points per place.

**Chosen definition.** A circle crosses each grid column (the vertical line through the 20 points of a column) in at most two places. In each crossing, select the point of that column nearest to the crossing. Do the same for every grid row. The selection is the union.

For the column at x = *i*, with centre (*cx*, *cy*) and radius *r*:

```
offset   = i - cx
if |offset| <= r:
    halfChord = sqrt(r^2 - offset^2)
    for side in {-1, +1}:
        y = cy + side * halfChord         (the crossing)
        j = round(y)                       (nearest point of this column)
        if 0 <= j < 20:  select (i, j)
```

Rows are handled by the same code with the roles of x and y swapped (`CircleRasterizer::markNearestToCrossings` takes a flag for this, so the code exists once).

### 3.3 Why this is a good definition

**Every selected point is within half a grid unit of the circle.** Take a selected point (*i*, *j*) from a column scan, with crossing (*i*, *y\**) and |*j* - *y\** | <= 1/2. Let *d* be its distance from the centre. Because (*i* - *cx*)^2 + (*y\** - *cy*)^2 = *r*^2,

```
d^2 - r^2 = (j - cy)^2 - (y* - cy)^2 = (j - y*)(j + y* - 2cy)
| d - r | = |d^2 - r^2| / (d + r)
          = |j - y*| * |(j - cy) + (y* - cy)| / (d + r)
         <= |j - y*| * (|j - cy| + |y* - cy|) / (d + r)
         <= |j - y*|                       because |j - cy| <= d and |y* - cy| <= r
         <= 1/2
```

The same holds for row scans. The unit tests check this bound on 2000 circles.

**No gaps.** Scanning only columns would skip points where the circle is nearly vertical (consecutive columns would be several rows apart); scanning only rows would skip where it is nearly horizontal. Using both makes the selection a connected ring: for a circle fully inside the grid, every selected point has at least two selected neighbours (checked by a test).

**No tolerance parameter**, and the result is deterministic.

**Efficient.** The work is O(N) for an N x N grid (2 scans of N lines, 2 crossings each), instead of O(N^2) for testing every point. A mask array makes sure a point found by both scans is reported once.

### 3.4 Inner and outer circles

The assignment asks for "inner and outer circles for the set of highlighted points". Interpretation used: both circles share the original centre; the inner radius is the smallest and the outer radius the largest distance from the centre to a highlighted point. Together they form the thinnest ring around the centre that contains every highlighted point. Both are found in the same pass that collects the points, so no second loop is needed.

### 3.5 Edge cases

| Case | Behaviour |
|---|---|
| Radius 0 (click without drag), or tiny (< 1e-9) | Degenerate: nothing is highlighted, the status line says so |
| Circle inside one cell (e.g. r = 0.2) | Crosses no column or row at a grid line: nothing highlighted |
| Circle partly or completely outside the grid | Crossings that round outside 0..19 are skipped; only points inside the grid are highlighted. A circle entirely outside gives an empty result |
| Huge radius or centre, infinite or NaN values | The NaN-safe comparisons skip them. Found by the tests: an early version crashed on a centre of 1e300 |
| New press during or after a result | The grid, circle and result are cleared first |

## 4. Problem 2: best-fit circle

### 4.1 Selecting points

`GridLayout::findGridCell` finds the point under the mouse in constant time. Because the grid is regular, the nearest point is found by converting the click to grid space and rounding both coordinates, not by comparing against all 400 points. The click counts only if it lies within 0.4 grid spacings of that point, so clicks in the gaps select nothing. `GridModel::toggle` flips the state. G collects the selected points in grid space, so the fit works with exact integer coordinates.

### 4.2 Fitting method

"Best fit" is taken to mean minimising the sum of squared distances from the points to the circle,

```
minimise  F(a, b, r) = sum_i ( d_i - r )^2,    d_i = sqrt( (x_i - a)^2 + (y_i - b)^2 )
```

(a geometric fit). This is a nonlinear problem. The program solves it in two stages.

**Stage 0: normalisation.** Move the centroid to the origin and scale so that the RMS distance from it is 1. This keeps the numbers near 1 whatever the points are, which keeps the linear algebra well conditioned. The result is mapped back at the end.

**Stage 1: algebraic fit (Kasa).** A circle satisfies x^2 + y^2 + A x + B y + C = 0, with centre (-A/2, -B/2) and radius sqrt(A^2/4 + B^2/4 - C). Minimising the algebraic error sum (z_i + A x_i + B y_i + C)^2, where z = x^2 + y^2, is linear in (A, B, C). Setting the derivatives to zero gives the 3 x 3 normal equations

```
| Sxx Sxy Sx | | A |      | Sxz |
| Sxy Syy Sy | | B | = -  | Syz |
| Sx  Sy  n  | | C |      | Sz  |
```

where S.. are sums over the points. They are solved by Gaussian elimination with partial pivoting (`LinearSolver::solve`): for each column the row with the largest absolute entry becomes the pivot, which bounds the multipliers by 1 and also handles zeros on the diagonal. A pivot below `1e-12 * (largest matrix entry)` reports a singular system.

This is fast and exact when the points lie on a circle, but it is biased for points on a short arc (it favours smaller circles), so it is only the starting point.

**Stage 2: geometric refinement.** For a fixed centre (a, b) the best radius is simply the mean distance, `r = mean(d_i)`. Eliminating r leaves two unknowns, with residuals `f_i = d_i - mean(d)`. With u_i = (x_i - a)/d_i and v_i = (y_i - b)/d_i (the unit vector from the centre to the point), the derivatives of d_i are -u_i and -v_i, so the Jacobian rows are

```
J_i = ( mean(u) - u_i ,  mean(v) - v_i )
```

Each iteration solves the damped normal equations (Levenberg-Marquardt)

```
( J^T J + mu * diag(J^T J) ) delta = - J^T f
```

for the step delta, using the same solver (2 x 2). A step is accepted only if it lowers the sum of squared residuals; then mu is divided by 10 (towards Gauss-Newton). Otherwise mu is multiplied by 10 (towards a safe, short gradient step) and the step is retried. The loop stops when no step lowers the cost, the step is below 1e-12, the fit is exact, or after 100 iterations. In practice it takes under ten iterations. The damping keeps it stable for poorly distributed points where plain Gauss-Newton can diverge.

Each iteration costs O(n) and solves a 2 x 2 system, so the whole fit is O(n) with a small constant.

### 4.3 Invalid and degenerate input

| Input | Detection | Result |
|---|---|---|
| 0, 1 or 2 points | `size() < 3` | `FitTooFewPoints`, message shown |
| Many selected copies of fewer than 3 distinct points | Sort, then count points that differ by more than 1e-9 | `FitTooFewDistinctPoints` |
| Collinear points | Covariance matrix of the normalised points: the smaller eigenvalue relative to the larger one is below 1e-9 (computed as det / largest, to avoid cancellation) | `FitCollinear`, no circle drawn |
| Non-finite or non-positive radius at any stage | Checked on the algebraic result and the final result | `FitNumericalFailure` |
| Nearly collinear but valid | Passes the checks | Valid, very large circle; only the visible arc is drawn |

Exactly three non-collinear points give their circumscribed circle (the fit is exact and the refinement stops immediately).

### 4.4 Complexity

| Step | Cost |
|---|---|
| Select a point | O(1) |
| Collect selected points | O(400) |
| Normalise, algebraic sums | O(n) |
| Solve the 3 x 3 system | O(1) |
| Refinement | O(n) per iteration, at most 100 iterations |
| Count distinct points | O(n log n) for the sort |

n is at most 400, so every operation is immediate.

## 5. Drawing

- Points are drawn by the supplied OpenGL point primitive, circles as line loops.
- The supplied `drawCircle` takes integer centre and radius and has no pen width. `drawCircleF` takes floating-point values and a pen width, and restores the default width afterwards.
- The number of line segments follows from the radius so that the polygon stays within 0.25 pixels of the true circle (a chord spanning angle 2a is at most `r (1 - cos a)` from the arc), with a minimum of 72 and a maximum of 4096. A fixed 72 segments would look visibly angular for a very large circle such as the fit of nearly collinear points.
- Frame order: clear, grid points, circles, text, swap buffers. All state lives in the model objects, so nothing is lost on redraw or resize.

## 6. Assumptions and open points

- "Inner and outer circles": interpreted as in 3.4 (min and max distance of the highlighted points from the original centre).
- "Erase the circle" on release: the drag preview is replaced by the final drawing, in which the original circle remains visible in thick blue as the assignment requires.
- In Problem 2 the fitted circle is red and thick, so it is clearly separate from the blue selected points.
- Everything is single-threaded and event driven; no global variables are used. The only free functions are the GLUT callbacks required by its C API, which just forward to the canvas, as in the supplied code.

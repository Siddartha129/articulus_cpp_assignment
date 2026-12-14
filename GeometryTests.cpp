// Console tests for the geometry code shared by both applications (no OpenGL needed).
// Build and run: see README.md. Exit code 0 means every check passed.

#include <cmath>
#include <cstdlib>
#include <limits>
#include <cstdio>
#include <string>
#include <vector>
#include <algorithm>

#include "../Common/CircleFitter.h"
#include "../Common/CircleRasterizer.h"
#include "../Common/GridConfig.h"
#include "../Common/GridLayout.h"
#include "../Common/GridModel.h"
#include "../Common/LinearSolver.h"

namespace
{
    int g_checks = 0;
    int g_failures = 0;

    void check(bool condition, const char* description, int line)
    {
        ++g_checks;
        if (!condition) {
            ++g_failures;
            std::printf("  FAIL (line %d): %s\n", line, description);
        }
    }

#define CHECK(condition) check((condition), #condition, __LINE__)

    bool nearlyEqual(double a, double b, double tolerance)
    {
        return std::fabs(a - b) <= tolerance;
    }

    void beginTest(const char* name)
    {
        std::printf("%s\n", name);
    }

    const double kPi = 3.14159265358979323846;

    // ---------------------------------------------------------------- LinearSolver

    void testLinearSolver()
    {
        beginTest("LinearSolver");
        {
            // 2x + y = 5, x + 3y = 10  ->  x = 1, y = 3
            std::vector<double> a(4), b(2), x;
            a[0] = 2; a[1] = 1; a[2] = 1; a[3] = 3;
            b[0] = 5; b[1] = 10;
            CHECK(LinearSolver::solve(a, b, 2, x));
            CHECK(nearlyEqual(x[0], 1.0, 1e-12) && nearlyEqual(x[1], 3.0, 1e-12));
        }
        {
            // A zero on the diagonal needs a row swap (partial pivoting): y = 2, x = 3.
            std::vector<double> a(4), b(2), x;
            a[0] = 0; a[1] = 1; a[2] = 1; a[3] = 0;
            b[0] = 2; b[1] = 3;
            CHECK(LinearSolver::solve(a, b, 2, x));
            CHECK(nearlyEqual(x[0], 3.0, 1e-12) && nearlyEqual(x[1], 2.0, 1e-12));
        }
        {
            // Singular: second row is twice the first.
            std::vector<double> a(4), b(2), x;
            a[0] = 1; a[1] = 2; a[2] = 2; a[3] = 4;
            b[0] = 1; b[1] = 2;
            CHECK(!LinearSolver::solve(a, b, 2, x));
        }
        {
            // Invalid sizes are rejected, not crashed on.
            std::vector<double> a(3), b(2), x;
            CHECK(!LinearSolver::solve(a, b, 2, x));
        }
    }

    // ---------------------------------------------------------------- GridModel

    void testGridModel()
    {
        beginTest("GridModel");
        GridModel grid;
        CHECK(grid.size() == 20);
        CHECK(grid.selectedCount() == 0);
        CHECK(grid.toggle(3, 4) == true);
        CHECK(grid.isSelected(3, 4));
        CHECK(grid.selectedCount() == 1);
        CHECK(grid.toggle(3, 4) == false);
        CHECK(!grid.isSelected(3, 4));
        CHECK(grid.selectedCount() == 0);
        grid.setSelected(0, 0, true);
        grid.setSelected(0, 0, true);                   // setting twice must not double count
        grid.setSelected(19, 19, true);
        CHECK(grid.selectedCount() == 2);
        std::vector<Point2D> points = grid.selectedPoints();
        CHECK(points.size() == 2);
        CHECK(points[0].x == 0 && points[0].y == 0 && points[1].x == 19 && points[1].y == 19);
        // Out of range positions are ignored.
        grid.setSelected(-1, 5, true);
        grid.setSelected(20, 5, true);
        CHECK(grid.selectedCount() == 2);
        CHECK(!grid.isSelected(-1, 5));
        CHECK(grid.toggle(25, 25) == false);
        grid.reset();
        CHECK(grid.selectedCount() == 0);
        CHECK(grid.selectedPoints().empty());
    }

    // ---------------------------------------------------------------- GridLayout

    void testGridLayout()
    {
        beginTest("GridLayout");
        GridLayout layout;
        layout.fitToCanvas(600, 400);
        // Corner points are symmetric about the canvas centre.
        const Point2D first = layout.gridToCanvas(Point2D(0, 0));
        const Point2D last = layout.gridToCanvas(Point2D(19, 19));
        CHECK(nearlyEqual((first.x + last.x) * 0.5, 300.0, 1e-9));
        CHECK(nearlyEqual((first.y + last.y) * 0.5, 200.0, 1e-9));
        // The margin is respected: the grid fits in the smaller dimension.
        CHECK(nearlyEqual(last.y - first.y, 400.0 * (1.0 - 2.0 * GridConfig::kMarginFraction), 1e-9));
        CHECK(nearlyEqual(layout.spacing() * 19.0, last.x - first.x, 1e-9));
        // Round trip canvas -> grid -> canvas keeps the position (no snapping).
        const Point2D canvasPosition(123.4, 321.9);
        const Point2D back = layout.gridToCanvas(layout.canvasToGrid(canvasPosition));
        CHECK(nearlyEqual(back.x, canvasPosition.x, 1e-9) && nearlyEqual(back.y, canvasPosition.y, 1e-9));
        // Picking.
        GridCell cell;
        const Point2D p = layout.gridToCanvas(Point2D(7, 12));
        CHECK(layout.findGridCell(p, cell) && cell.column == 7 && cell.row == 12);
        CHECK(layout.findGridCell(Point2D(p.x + 0.3 * layout.spacing(), p.y), cell) && cell.column == 7);
        // Midway between two points: not close enough to either.
        CHECK(!layout.findGridCell(Point2D(p.x + 0.5 * layout.spacing(), p.y), cell));
        // Outside the grid, and absurd positions.
        CHECK(!layout.findGridCell(Point2D(-50, -50), cell));
        CHECK(!layout.findGridCell(Point2D(1e12, 1e12), cell));
        // A degenerate canvas must not divide by zero.
        layout.fitToCanvas(0, 0);
        const Point2D g = layout.canvasToGrid(Point2D(5, 5));
        CHECK(GeometryUtils::isFinite(g.x) && GeometryUtils::isFinite(g.y));
    }

    // ---------------------------------------------------------------- CircleRasterizer

    //! Counts the 8-neighbours of a cell that are in the selection.
    int neighbourCount(const RasterizedCircle& r, const GridCell& cell)
    {
        int count = 0;
        for (size_t i = 0; i < r.cells.size(); ++i) {
            const int dc = std::abs(r.cells[i].column - cell.column);
            const int dr = std::abs(r.cells[i].row - cell.row);
            if (dc <= 1 && dr <= 1 && (dc != 0 || dr != 0)) {
                ++count;
            }
        }
        return count;
    }

    void checkRasterization(const Circle2D& circle, const char* name)
    {
        CircleRasterizer rasterizer(GridConfig::kPointsPerSide);
        const RasterizedCircle r = rasterizer.rasterize(circle);
        std::printf("  %-28s -> %3d points, inner %.3f, outer %.3f\n", name,
                    static_cast<int>(r.cells.size()), r.innerRadius, r.outerRadius);
        CHECK(!r.empty());
        // Property 1: every selected point is within half a grid unit of the circle.
        bool allClose = true;
        double minDistance = 1e300, maxDistance = 0.0;
        for (size_t i = 0; i < r.cells.size(); ++i) {
            const double d = GeometryUtils::distance(circle.center, Point2D(r.cells[i].column, r.cells[i].row));
            allClose = allClose && std::fabs(d - circle.radius) <= 0.5 + 1e-9;
            minDistance = std::min(minDistance, d);
            maxDistance = std::max(maxDistance, d);
        }
        CHECK(allClose);
        // Property 2: inner/outer radii are exactly the extremes over the selected points.
        CHECK(nearlyEqual(r.innerRadius, minDistance, 1e-12));
        CHECK(nearlyEqual(r.outerRadius, maxDistance, 1e-12));
        CHECK(r.innerRadius <= r.outerRadius);
        // Property 3: no duplicates.
        bool unique = true;
        for (size_t i = 1; i < r.cells.size(); ++i) {
            unique = unique && (r.cells[i].row > r.cells[i - 1].row ||
                                (r.cells[i].row == r.cells[i - 1].row && r.cells[i].column > r.cells[i - 1].column));
        }
        CHECK(unique);
    }

    void testRasterizer()
    {
        beginTest("CircleRasterizer");
        CircleRasterizer rasterizer(GridConfig::kPointsPerSide);

        checkRasterization(Circle2D(Point2D(9.5, 9.5), 6.0), "centred, r = 6");
        checkRasterization(Circle2D(Point2D(9.3, 9.7), 5.63), "off-grid centre, r = 5.63");
        checkRasterization(Circle2D(Point2D(4.2, 13.8), 3.1), "small circle");
        checkRasterization(Circle2D(Point2D(10.0, 10.0), 9.4), "large circle, touches border");
        checkRasterization(Circle2D(Point2D(2.0, 3.0), 7.0), "partly outside the grid");
        checkRasterization(Circle2D(Point2D(5.5, 5.5), 0.7), "tiny circle in one cell");

        // A circle that lies completely inside the grid gives a closed ring: every point has at
        // least two selected neighbours, so there are no gaps and no dangling ends.
        {
            const RasterizedCircle r = rasterizer.rasterize(Circle2D(Point2D(9.3, 9.7), 6.4));
            bool closed = !r.empty();
            for (size_t i = 0; i < r.cells.size(); ++i) {
                closed = closed && neighbourCount(r, r.cells[i]) >= 2;
            }
            CHECK(closed);
        }
        // Exact lattice circle: radius 5 around (10, 10) passes through (15,10), (13,14), ...
        {
            const RasterizedCircle r = rasterizer.rasterize(Circle2D(Point2D(10.0, 10.0), 5.0));
            CHECK(nearlyEqual(r.innerRadius, 5.0, 1e-12) || r.innerRadius < 5.0);
            bool hasEast = false, hasNorth = false;
            for (size_t i = 0; i < r.cells.size(); ++i) {
                hasEast = hasEast || (r.cells[i].column == 15 && r.cells[i].row == 10);
                hasNorth = hasNorth || (r.cells[i].column == 10 && r.cells[i].row == 5);
            }
            CHECK(hasEast && hasNorth);
        }
        // Degenerate and safe cases: no crash, empty selection.
        CHECK(rasterizer.rasterize(Circle2D(Point2D(9.5, 9.5), 0.0)).empty());
        CHECK(rasterizer.rasterize(Circle2D(Point2D(9.5, 9.5), -3.0)).empty());
        CHECK(rasterizer.rasterize(Circle2D(Point2D(9.5, 9.5), 1e-12)).empty());
        CHECK(rasterizer.rasterize(Circle2D(Point2D(9.5, 9.5), 500.0)).empty());        // surrounds the grid
        CHECK(rasterizer.rasterize(Circle2D(Point2D(-30.0, -30.0), 3.0)).empty());      // far outside
        CHECK(rasterizer.rasterize(Circle2D(Point2D(1e300, 1e300), 1e300)).empty());
        const double notANumber = std::numeric_limits<double>::quiet_NaN();
        CHECK(rasterizer.rasterize(Circle2D(Point2D(notANumber, 1.0), 2.0)).empty());
        CHECK(rasterizer.rasterize(Circle2D(Point2D(1.0, 1.0), std::numeric_limits<double>::infinity())).empty());   // infinite radius
        // Resolution of the same circle is stable: running it twice gives identical results.
        {
            const Circle2D c(Point2D(8.1, 11.9), 5.2);
            const RasterizedCircle a = rasterizer.rasterize(c);
            const RasterizedCircle b = rasterizer.rasterize(c);
            bool same = a.cells.size() == b.cells.size();
            for (size_t i = 0; same && i < a.cells.size(); ++i) {
                same = a.cells[i].column == b.cells[i].column && a.cells[i].row == b.cells[i].row;
            }
            CHECK(same);
        }
        // Sweep: many random-looking circles keep the half-unit guarantee.
        {
            bool allClose = true;
            for (int i = 0; i < 2000; ++i) {
                const double cx = 3.0 + std::fmod(i * 0.7919, 13.0);
                const double cy = 3.0 + std::fmod(i * 1.3711, 13.0);
                const double radius = 0.3 + std::fmod(i * 0.3137, 12.0);
                const Circle2D c(Point2D(cx, cy), radius);
                const RasterizedCircle r = rasterizer.rasterize(c);
                for (size_t k = 0; k < r.cells.size(); ++k) {
                    const double d = GeometryUtils::distance(c.center, Point2D(r.cells[k].column, r.cells[k].row));
                    allClose = allClose && std::fabs(d - radius) <= 0.5 + 1e-9;
                }
            }
            CHECK(allClose);
        }
    }

    // ---------------------------------------------------------------- CircleFitter

    std::vector<Point2D> latticeCirclePoints()
    {
        // Integer points on the circle x^2 + y^2 = 25 around (10, 10): (+-5,0), (0,+-5), (+-3,+-4), (+-4,+-3).
        static const int offsets[12][2] = {
            { 5, 0 }, { -5, 0 }, { 0, 5 }, { 0, -5 }, { 3, 4 }, { 3, -4 },
            { -3, 4 }, { -3, -4 }, { 4, 3 }, { 4, -3 }, { -4, 3 }, { -4, -3 }
        };
        std::vector<Point2D> points;
        for (int i = 0; i < 12; ++i) {
            points.push_back(Point2D(10 + offsets[i][0], 10 + offsets[i][1]));
        }
        return points;
    }

    double sumSquaredDistanceError(const std::vector<Point2D>& points, double a, double b)
    {
        // Cost of the best radius for centre (a, b): sum (d_i - mean d)^2.
        std::vector<double> d(points.size());
        double mean = 0.0;
        for (size_t i = 0; i < points.size(); ++i) {
            d[i] = GeometryUtils::distance(points[i], Point2D(a, b));
            mean += d[i];
        }
        mean /= static_cast<double>(points.size());
        double cost = 0.0;
        for (size_t i = 0; i < points.size(); ++i) {
            cost += (d[i] - mean) * (d[i] - mean);
        }
        return cost;
    }

    void testFitter()
    {
        beginTest("CircleFitter");
        CircleFitter fitter;

        // Points exactly on a circle: the circle is recovered.
        {
            const CircleFitResult r = fitter.fit(latticeCirclePoints());
            CHECK(r.ok());
            CHECK(nearlyEqual(r.circle.center.x, 10.0, 1e-9) && nearlyEqual(r.circle.center.y, 10.0, 1e-9));
            CHECK(nearlyEqual(r.circle.radius, 5.0, 1e-9));
            CHECK(r.rmsError < 1e-9);
        }
        // Exactly three points: the circumscribed circle. (0,0), (4,0), (0,4) -> centre (2,2), r = sqrt(8).
        {
            std::vector<Point2D> p;
            p.push_back(Point2D(0, 0));
            p.push_back(Point2D(4, 0));
            p.push_back(Point2D(0, 4));
            const CircleFitResult r = fitter.fit(p);
            CHECK(r.ok());
            CHECK(nearlyEqual(r.circle.center.x, 2.0, 1e-9) && nearlyEqual(r.circle.center.y, 2.0, 1e-9));
            CHECK(nearlyEqual(r.circle.radius, std::sqrt(8.0), 1e-9));
        }
        // Too few points.
        {
            std::vector<Point2D> p;
            CHECK(fitter.fit(p).status == FitTooFewPoints);
            p.push_back(Point2D(1, 1));
            CHECK(fitter.fit(p).status == FitTooFewPoints);
            p.push_back(Point2D(2, 5));
            CHECK(fitter.fit(p).status == FitTooFewPoints);
        }
        // Repeated points: five copies of two points are still only two distinct points.
        {
            std::vector<Point2D> p;
            for (int i = 0; i < 5; ++i) {
                p.push_back(Point2D(3, 3));
                p.push_back(Point2D(7, 1));
            }
            CHECK(fitter.fit(p).status == FitTooFewDistinctPoints);
        }
        // Collinear points: diagonal, horizontal, vertical, and with a repeated point.
        {
            std::vector<Point2D> diagonal;
            diagonal.push_back(Point2D(0, 0));
            diagonal.push_back(Point2D(1, 1));
            diagonal.push_back(Point2D(2, 2));
            CHECK(fitter.fit(diagonal).status == FitCollinear);

            std::vector<Point2D> row;
            for (int i = 0; i < 20; ++i) {
                row.push_back(Point2D(i, 7));
            }
            CHECK(fitter.fit(row).status == FitCollinear);

            std::vector<Point2D> column;
            column.push_back(Point2D(4, 0));
            column.push_back(Point2D(4, 9));
            column.push_back(Point2D(4, 19));
            column.push_back(Point2D(4, 9));
            CHECK(fitter.fit(column).status == FitCollinear);

            std::vector<Point2D> steep;                  // slope 3/7 line, exactly representable
            steep.push_back(Point2D(0, 0));
            steep.push_back(Point2D(7, 3));
            steep.push_back(Point2D(14, 6));
            steep.push_back(Point2D(0, 0));
            CHECK(fitter.fit(steep).status == FitCollinear);
        }
        // Nearly collinear but valid: gives a finite, very large circle, never garbage.
        {
            std::vector<Point2D> p;
            p.push_back(Point2D(0, 0));
            p.push_back(Point2D(10, 1));
            p.push_back(Point2D(19, 0));
            const CircleFitResult r = fitter.fit(p);
            CHECK(r.ok());
            CHECK(GeometryUtils::isFinite(r.circle.radius) && r.circle.radius > 20.0);
            CHECK(r.rmsError < 1e-6);
        }
        // Fit all 400 points of the grid: symmetric, so the centre is the grid centre.
        {
            std::vector<Point2D> p;
            for (int row = 0; row < 20; ++row) {
                for (int column = 0; column < 20; ++column) {
                    p.push_back(Point2D(column, row));
                }
            }
            const CircleFitResult r = fitter.fit(p);
            CHECK(r.ok());
            CHECK(nearlyEqual(r.circle.center.x, 9.5, 1e-6) && nearlyEqual(r.circle.center.y, 9.5, 1e-6));
        }
        // A noisy short arc: the geometric refinement must be a true minimum of the distance
        // error and must be at least as good as the algebraic fit, which is biased on arcs.
        {
            std::vector<Point2D> arc;
            for (int i = 0; i <= 10; ++i) {
                const double angle = kPi / 6.0 + i * (kPi / 3.0) / 10.0;     // a 60 degree arc
                arc.push_back(Point2D(GeometryUtils::roundToNearestInt(6.0 + 9.0 * std::cos(angle)),
                                      GeometryUtils::roundToNearestInt(14.0 - 9.0 * std::sin(angle))));
            }
            const CircleFitResult refined = CircleFitter(true).fit(arc);
            const CircleFitResult algebraic = CircleFitter(false).fit(arc);
            CHECK(refined.ok() && algebraic.ok());
            std::printf("  60-degree arc: algebraic rms %.5f, geometric rms %.5f (%d iterations)\n",
                        algebraic.rmsError, refined.rmsError, refined.iterations);
            CHECK(refined.rmsError <= algebraic.rmsError + 1e-12);
            // Local optimality: moving the centre a little in any direction cannot lower the cost.
            const double a = refined.circle.center.x;
            const double b = refined.circle.center.y;
            const double best = sumSquaredDistanceError(arc, a, b);
            bool isMinimum = true;
            const double eps = 1e-4;
            for (int dx = -1; dx <= 1; ++dx) {
                for (int dy = -1; dy <= 1; ++dy) {
                    isMinimum = isMinimum && sumSquaredDistanceError(arc, a + dx * eps, b + dy * eps) >= best - 1e-12;
                }
            }
            CHECK(isMinimum);
            CHECK(refined.iterations > 0 && refined.iterations < 100);
        }
        // Random subsets of the lattice circle plus one outlier: always finite and valid.
        {
            bool allValid = true;
            std::vector<Point2D> base = latticeCirclePoints();
            for (int i = 0; i < 200; ++i) {
                std::vector<Point2D> p;
                for (size_t k = 0; k < base.size(); ++k) {
                    if (((i * 7 + k * 13) % 5) != 0) {
                        p.push_back(base[k]);
                    }
                }
                p.push_back(Point2D(i % 20, (i * 3) % 20));
                const CircleFitResult r = fitter.fit(p);
                if (r.ok()) {
                    allValid = allValid && GeometryUtils::isFinite(r.circle.radius) && r.circle.radius > 0.0
                                        && GeometryUtils::isFinite(r.rmsError);
                } else {
                    allValid = allValid && (r.status == FitCollinear || r.status == FitTooFewPoints
                                            || r.status == FitTooFewDistinctPoints);
                }
            }
            CHECK(allValid);
        }
        // Status descriptions exist for every status.
        CHECK(std::string(CircleFitter::describe(FitOk)).size() > 0);
        CHECK(std::string(CircleFitter::describe(FitCollinear)).size() > 0);
    }
}

int main()
{
    testLinearSolver();
    testGridModel();
    testGridLayout();
    testRasterizer();
    testFitter();
    std::printf("\n%d checks, %d failed\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}

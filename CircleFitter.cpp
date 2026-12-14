#include "CircleFitter.h"
#include "LinearSolver.h"
#include <algorithm>
#include <cmath>

namespace
{
    //! A circle needs at least three points.
    const size_t kMinPoints = 3;
    //! Two points closer than this (in input units) count as the same point.
    const double kSamePointTolerance = 1e-9;
    //! Points are collinear when the smaller eigenvalue of their covariance, relative to the
    //! larger one, is below this value.
    const double kCollinearTolerance = 1e-9;
    //! Upper limit of refinement iterations; the iteration normally converges in under ten.
    const int kMaxIterations = 100;
    //! Refinement stops when the centre moves by less than this (in normalised units).
    const double kStepTolerance = 1e-12;
    //! Refinement stops when the squared residuals drop below this (an exact fit).
    const double kExactCost = 1e-28;
    //! Starting and limiting values of the Levenberg-Marquardt damping factor.
    const double kInitialDamping = 1e-3;
    const double kMinDamping = 1e-12;
    const double kMaxDamping = 1e12;

    bool lessByXThenY(const Point2D& a, const Point2D& b)
    {
        return a.x < b.x || (a.x == b.x && a.y < b.y);
    }

    //! Number of different points in the set (points closer than kSamePointTolerance are the same).
    size_t countDistinctPoints(std::vector<Point2D> points)
    {
        std::sort(points.begin(), points.end(), lessByXThenY);
        size_t distinct = 0;
        for (size_t i = 0; i < points.size(); ++i) {
            bool isNew = true;
            // Sorted by x: only the immediately preceding points can be within tolerance in x.
            for (size_t j = i; j-- > 0 && points[i].x - points[j].x <= kSamePointTolerance;) {
                if (std::fabs(points[i].y - points[j].y) <= kSamePointTolerance) {
                    isNew = false;
                    break;
                }
            }
            if (isNew) {
                ++distinct;
            }
        }
        return distinct;
    }

    //! Moves the centroid to the origin and scales so that the RMS distance from it is 1.
    //! Returns false when all points coincide (scale would be zero).
    bool normalise(const std::vector<Point2D>& points, std::vector<Point2D>& normalised,
                   Point2D& centroid, double& scale)
    {
        const double n = static_cast<double>(points.size());
        double sumX = 0.0;
        double sumY = 0.0;
        for (size_t i = 0; i < points.size(); ++i) {
            sumX += points[i].x;
            sumY += points[i].y;
        }
        centroid = Point2D(sumX / n, sumY / n);

        double sumSquares = 0.0;
        for (size_t i = 0; i < points.size(); ++i) {
            const double dx = points[i].x - centroid.x;
            const double dy = points[i].y - centroid.y;
            sumSquares += dx * dx + dy * dy;
        }
        scale = std::sqrt(sumSquares / n);
        if (!(scale > 0.0) || !GeometryUtils::isFinite(scale)) {
            return false;
        }
        normalised.resize(points.size());
        for (size_t i = 0; i < points.size(); ++i) {
            normalised[i] = Point2D((points[i].x - centroid.x) / scale, (points[i].y - centroid.y) / scale);
        }
        return true;
    }

    //! True when the (normalised) points are on a line or so close to it that no useful circle exists.
    //! Uses the eigenvalues of the 2x2 covariance matrix: for collinear points one is zero.
    bool areCollinear(const std::vector<Point2D>& points)
    {
        const double n = static_cast<double>(points.size());
        double sxx = 0.0;
        double sxy = 0.0;
        double syy = 0.0;
        for (size_t i = 0; i < points.size(); ++i) {
            sxx += points[i].x * points[i].x;
            sxy += points[i].x * points[i].y;
            syy += points[i].y * points[i].y;
        }
        sxx /= n;
        sxy /= n;
        syy /= n;
        const double trace = sxx + syy;
        const double determinant = sxx * syy - sxy * sxy;
        const double discriminant = std::sqrt(std::max(0.0, trace * trace - 4.0 * determinant));
        const double largest = 0.5 * (trace + discriminant);
        // The smaller eigenvalue is computed as determinant / largest: the textbook formula
        // (trace - discriminant) / 2 would lose all precision to cancellation exactly when it matters.
        const double smallest = determinant / largest;
        return smallest < kCollinearTolerance * largest;
    }

    //! Algebraic (Kasa) least-squares fit of x^2 + y^2 + A x + B y + C = 0.
    //! Minimises sum (x^2 + y^2 + A x + B y + C)^2, which gives the 3x3 normal equations
    //!   | sxx sxy sx | |A|     | sxz |
    //!   | sxy syy sy | |B| = - | syz |
    //!   | sx  sy  n  | |C|     | sz  |
    //! with z = x^2 + y^2 and s.. the sums over all points.
    bool fitAlgebraic(const std::vector<Point2D>& points, Circle2D& circle)
    {
        double sx = 0.0, sy = 0.0, sxx = 0.0, sxy = 0.0, syy = 0.0, sxz = 0.0, syz = 0.0, sz = 0.0;
        for (size_t i = 0; i < points.size(); ++i) {
            const double x = points[i].x;
            const double y = points[i].y;
            const double z = x * x + y * y;
            sx += x;
            sy += y;
            sxx += x * x;
            sxy += x * y;
            syy += y * y;
            sxz += x * z;
            syz += y * z;
            sz += z;
        }
        std::vector<double> matrix(9);
        matrix[0] = sxx; matrix[1] = sxy; matrix[2] = sx;
        matrix[3] = sxy; matrix[4] = syy; matrix[5] = sy;
        matrix[6] = sx;  matrix[7] = sy;  matrix[8] = static_cast<double>(points.size());
        std::vector<double> rhs(3);
        rhs[0] = -sxz;
        rhs[1] = -syz;
        rhs[2] = -sz;

        std::vector<double> coefficients;
        if (!LinearSolver::solve(matrix, rhs, 3, coefficients)) {
            return false;
        }
        const double a = -0.5 * coefficients[0];
        const double b = -0.5 * coefficients[1];
        const double radiusSquared = a * a + b * b - coefficients[2];
        if (!(radiusSquared > 0.0) || !GeometryUtils::isFinite(radiusSquared)) {
            return false;
        }
        circle = Circle2D(Point2D(a, b), std::sqrt(radiusSquared));
        return true;
    }

    //! Residuals of the points for a trial centre, with the radius chosen optimally for that centre.
    struct Residuals
    {
        std::vector<double> f;      //!< f_i = d_i - meanDistance
        std::vector<double> u;      //!< (x_i - a) / d_i, the x component of the unit vector centre -> point
        std::vector<double> v;      //!< (y_i - b) / d_i
        double meanDistance;        //!< The optimal radius for this centre.
        double cost;                //!< sum of f_i^2
    };

    //! Fills in the residuals for centre (a, b). Returns false if a point lies on the centre,
    //! where the direction is undefined.
    bool evaluate(const std::vector<Point2D>& points, double a, double b, Residuals& r)
    {
        const size_t n = points.size();
        r.f.resize(n);
        r.u.resize(n);
        r.v.resize(n);
        double sumDistance = 0.0;
        for (size_t i = 0; i < n; ++i) {
            const double dx = points[i].x - a;
            const double dy = points[i].y - b;
            const double d = std::sqrt(dx * dx + dy * dy);
            if (!(d > 1e-12)) {
                return false;
            }
            r.u[i] = dx / d;
            r.v[i] = dy / d;
            r.f[i] = d;             // temporarily the distance
            sumDistance += d;
        }
        r.meanDistance = sumDistance / static_cast<double>(n);
        r.cost = 0.0;
        for (size_t i = 0; i < n; ++i) {
            r.f[i] -= r.meanDistance;
            r.cost += r.f[i] * r.f[i];
        }
        return GeometryUtils::isFinite(r.cost);
    }

    //! Geometric least squares: minimise sum (d_i - r)^2 over centre (a, b) and radius r.
    //! For a fixed centre the best radius is the mean distance, so only (a, b) are iterated.
    //! Each step solves the damped normal equations (J^T J + mu diag(J^T J)) delta = -J^T f,
    //! where J_i = (ubar - u_i, vbar - v_i) is the Jacobian of the residual f_i with respect to (a, b).
    //! A step is accepted only if it lowers the cost; otherwise the damping is raised and
    //! the step retried. That makes the method robust even for poorly distributed points.
    //! Returns the number of iterations performed. The circle is updated in place.
    int refineGeometrically(const std::vector<Point2D>& points, Circle2D& circle)
    {
        double a = circle.center.x;
        double b = circle.center.y;
        Residuals current;
        if (!evaluate(points, a, b, current)) {
            return 0;
        }
        const double n = static_cast<double>(points.size());
        double damping = kInitialDamping;
        int iterations = 0;

        while (iterations < kMaxIterations && current.cost > kExactCost) {
            ++iterations;
            double ubar = 0.0;
            double vbar = 0.0;
            for (size_t i = 0; i < points.size(); ++i) {
                ubar += current.u[i];
                vbar += current.v[i];
            }
            ubar /= n;
            vbar /= n;

            double j11 = 0.0, j12 = 0.0, j22 = 0.0, g1 = 0.0, g2 = 0.0;
            for (size_t i = 0; i < points.size(); ++i) {
                const double ji1 = ubar - current.u[i];
                const double ji2 = vbar - current.v[i];
                j11 += ji1 * ji1;
                j12 += ji1 * ji2;
                j22 += ji2 * ji2;
                g1 += ji1 * current.f[i];
                g2 += ji2 * current.f[i];
            }

            bool improved = false;
            double stepLength = 0.0;
            Residuals trial;
            while (!improved && damping <= kMaxDamping) {
                std::vector<double> matrix(4);
                matrix[0] = j11 * (1.0 + damping);
                matrix[1] = j12;
                matrix[2] = j12;
                matrix[3] = j22 * (1.0 + damping);
                std::vector<double> rhs(2);
                rhs[0] = -g1;
                rhs[1] = -g2;
                std::vector<double> delta;
                if (LinearSolver::solve(matrix, rhs, 2, delta)
                    && evaluate(points, a + delta[0], b + delta[1], trial)
                    && trial.cost < current.cost) {
                    a += delta[0];
                    b += delta[1];
                    stepLength = std::sqrt(delta[0] * delta[0] + delta[1] * delta[1]);
                    current = trial;
                    damping = std::max(damping * 0.1, kMinDamping);
                    improved = true;
                } else {
                    damping *= 10.0;
                }
            }
            if (!improved || stepLength < kStepTolerance) {
                break;      // converged: no step lowers the cost any more, or the step is negligible
            }
        }
        circle = Circle2D(Point2D(a, b), current.meanDistance);
        return iterations;
    }

    //! Root-mean-square of (distance to centre - radius) over the points.
    double rmsDistanceError(const std::vector<Point2D>& points, const Circle2D& circle)
    {
        double sum = 0.0;
        for (size_t i = 0; i < points.size(); ++i) {
            const double e = GeometryUtils::distance(points[i], circle.center) - circle.radius;
            sum += e * e;
        }
        return std::sqrt(sum / static_cast<double>(points.size()));
    }
}

CircleFitter::CircleFitter(bool refineGeometrically)
: _refineGeometrically(refineGeometrically)
{
}

CircleFitResult CircleFitter::fit(const std::vector<Point2D>& points) const
{
    CircleFitResult result;
    if (points.size() < kMinPoints) {
        result.status = FitTooFewPoints;
        return result;
    }
    if (countDistinctPoints(points) < kMinPoints) {
        result.status = FitTooFewDistinctPoints;
        return result;
    }

    std::vector<Point2D> normalised;
    Point2D centroid;
    double scale = 0.0;
    if (!normalise(points, normalised, centroid, scale)) {
        result.status = FitTooFewDistinctPoints;
        return result;
    }
    if (areCollinear(normalised)) {
        result.status = FitCollinear;
        return result;
    }

    Circle2D circle;
    if (!fitAlgebraic(normalised, circle)) {
        result.status = FitNumericalFailure;
        return result;
    }
    int iterations = 0;
    if (_refineGeometrically) {
        iterations = refineGeometrically(normalised, circle);
    }
    const double normalisedError = rmsDistanceError(normalised, circle);

    // Undo the normalisation.
    const Circle2D fitted(Point2D(centroid.x + scale * circle.center.x, centroid.y + scale * circle.center.y),
                          scale * circle.radius);
    const double error = scale * normalisedError;
    if (!GeometryUtils::isFinite(fitted.center.x) || !GeometryUtils::isFinite(fitted.center.y)
        || !GeometryUtils::isFinite(fitted.radius) || !(fitted.radius > 0.0)
        || !GeometryUtils::isFinite(error)) {
        result.status = FitNumericalFailure;
        return result;
    }
    result.status = FitOk;
    result.circle = fitted;
    result.rmsError = error;
    result.iterations = iterations;
    return result;
}

const char* CircleFitter::describe(FitStatus status)
{
    switch (status) {
    case FitOk:                     return "Circle fitted.";
    case FitTooFewPoints:           return "Select at least 3 points to fit a circle.";
    case FitTooFewDistinctPoints:   return "Select at least 3 different points to fit a circle.";
    case FitCollinear:              return "The selected points are collinear: no circle fits them.";
    case FitNumericalFailure:       return "The fit is numerically unstable for these points.";
    }
    return "Unknown fit status.";
}

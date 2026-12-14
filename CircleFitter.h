#ifndef CircleFitter_h
#define CircleFitter_h

#include <cstddef>
#include <vector>
#include "GeometryUtils.h"

//! Outcome of a circle fit.
enum FitStatus
{
    FitOk,                      //!< A valid circle was found.
    FitTooFewPoints,            //!< Fewer than three points were given.
    FitTooFewDistinctPoints,    //!< Three or more points were given, but fewer than three differ.
    FitCollinear,               //!< The points lie on a straight line: no finite circle fits.
    FitNumericalFailure         //!< The computation produced a non-finite or non-positive radius.
};

//! Result of CircleFitter::fit().
struct CircleFitResult
{
    FitStatus status;       //!< Check this first; the other fields are only valid for FitOk.
    Circle2D circle;        //!< The fitted circle, in the coordinates of the input points.
    double rmsError;        //!< Root-mean-square distance of the points from the circle.
    int iterations;         //!< Refinement iterations that were run (0 for the algebraic fit alone).

    CircleFitResult() : status(FitNumericalFailure), circle(), rmsError(0.0), iterations(0) {}

    bool ok() const { return status == FitOk; }
};

//! CircleFitter computes the circle that best fits a set of points. It performs no drawing.
//!
//! Method (details and equations in Documentation/Algorithms.md):
//!  1. Translate and scale the points so that their centroid is at the origin and their RMS
//!     distance from it is 1. This keeps all later numbers well conditioned.
//!  2. Reject degenerate input (too few distinct points, collinear points).
//!  3. Algebraic least squares (Kasa): fit x^2 + y^2 + A x + B y + C = 0 by solving a 3x3 linear
//!     system with Gaussian elimination and partial pivoting. This is fast and gives a good start.
//!  4. Geometric refinement: minimise the sum of squared *distances* of the points to the circle
//!     (the true "best fit"), with a damped Gauss-Newton (Levenberg-Marquardt) iteration. The radius
//!     is eliminated analytically (it is the mean distance to the centre), so only the centre
//!     is iterated: two unknowns, a 2x2 system per iteration, O(n) work per iteration.
//!  5. Map the result back to the original coordinates.
class CircleFitter
{
public:
    //! \param refineGeometrically  When false only the algebraic fit of step 3 is returned
    //!                             (useful to compare the two methods).
    explicit CircleFitter(bool refineGeometrically = true);

    //! Fits a circle to the points. Points may repeat; a repeated point counts with its multiplicity.
    CircleFitResult fit(const std::vector<Point2D>& points) const;

    //! Human readable text for a status value, suitable for showing to the user.
    static const char* describe(FitStatus status);

private:
    bool _refineGeometrically;
};

#endif // CircleFitter_h

#ifndef LinearSolver_h
#define LinearSolver_h

#include <cstddef>
#include <vector>

//! Small dense linear-system solver used by the circle fitter.
namespace LinearSolver
{
    //! Solves A x = b for a square system by Gaussian elimination with partial pivoting.
    //!
    //! Partial pivoting picks, in every column, the remaining row with the largest absolute
    //! entry as pivot. That keeps the multipliers at most 1 in magnitude and prevents the
    //! rounding errors from growing, and it also handles a zero on the diagonal.
    //!
    //! \param a            The n x n matrix in row-major order (n*n values). Passed by value
    //!                     because the elimination works in place on a copy.
    //! \param b            The right-hand side (n values). Passed by value for the same reason.
    //! \param n            System size.
    //! \param x            Receives the solution (n values) when the function returns true.
    //! \param tolerance    A pivot whose magnitude is below tolerance * (largest entry of A) makes
    //!                     the system numerically singular.
    //! \return             False if the system is (numerically) singular or the input is invalid.
    bool solve(std::vector<double> a, std::vector<double> b, int n, std::vector<double>& x,
               double tolerance = 1e-12);
}

#endif // LinearSolver_h

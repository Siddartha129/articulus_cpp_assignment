#include "LinearSolver.h"
#include <algorithm>
#include <cmath>

namespace LinearSolver
{
    bool solve(std::vector<double> a, std::vector<double> b, int n, std::vector<double>& x,
               double tolerance)
    {
        const size_t size = static_cast<size_t>(n);
        if (n <= 0 || a.size() != size * size || b.size() != size) {
            return false;
        }

        // The scale of the matrix defines what "a very small pivot" means.
        double largestEntry = 0.0;
        for (size_t i = 0; i < a.size(); ++i) {
            largestEntry = std::max(largestEntry, std::fabs(a[i]));
        }
        if (largestEntry == 0.0) {
            return false;
        }
        const double minimumPivot = tolerance * largestEntry;

        // Forward elimination.
        for (size_t column = 0; column < size; ++column) {
            // Partial pivoting: find the row with the largest entry in this column.
            size_t pivotRow = column;
            for (size_t row = column + 1; row < size; ++row) {
                if (std::fabs(a[row * size + column]) > std::fabs(a[pivotRow * size + column])) {
                    pivotRow = row;
                }
            }
            if (std::fabs(a[pivotRow * size + column]) < minimumPivot) {
                return false;
            }
            if (pivotRow != column) {
                for (size_t k = 0; k < size; ++k) {
                    std::swap(a[column * size + k], a[pivotRow * size + k]);
                }
                std::swap(b[column], b[pivotRow]);
            }
            // Remove this column from all rows below the pivot.
            for (size_t row = column + 1; row < size; ++row) {
                const double factor = a[row * size + column] / a[column * size + column];
                for (size_t k = column; k < size; ++k) {
                    a[row * size + k] -= factor * a[column * size + k];
                }
                b[row] -= factor * b[column];
            }
        }

        // Back substitution, from the last unknown to the first.
        x.assign(size, 0.0);
        for (size_t i = size; i-- > 0;) {
            double sum = b[i];
            for (size_t k = i + 1; k < size; ++k) {
                sum -= a[i * size + k] * x[k];
            }
            x[i] = sum / a[i * size + i];
        }
        return true;
    }
}

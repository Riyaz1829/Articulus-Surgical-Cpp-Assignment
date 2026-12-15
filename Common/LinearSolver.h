#ifndef LinearSolver_h
#define LinearSolver_h

#include <array>
#include <cmath>
#include <cstddef>
#include <utility>

//! \file LinearSolver.h
//! Small dense linear system solver (Gaussian elimination with partial pivoting).
//! Used by the circle fitter for its 3x3 normal equations; written from scratch because the
//! assignment forbids third-party libraries.

template <std::size_t N>
using Matrix = std::array<std::array<double, N>, N>;

template <std::size_t N>
using Vector = std::array<double, N>;

//! Relative pivot threshold below which a matrix is considered numerically singular.
constexpr double kSingularPivotTolerance = 1e-12;

//! Solve A x = b for x.
//! Partial pivoting (choosing the largest available pivot in each column) keeps the elimination
//! backward stable for the small, well-scaled systems used here. A pivot smaller than
//! kSingularPivotTolerance times the largest matrix entry is treated as zero, so singular or
//! nearly singular systems are reported instead of producing huge, meaningless solutions.
//! \param a        Coefficient matrix (taken by value; it is destroyed during elimination).
//! \param b        Right-hand side (taken by value).
//! \param x        Receives the solution on success; unchanged on failure.
//! \return         True on success, false if the matrix is singular or the input is not finite.
template <std::size_t N>
bool solveLinearSystem(Matrix<N> a, Vector<N> b, Vector<N>& x)
{
    double largestEntry = 0.0;
    for (const auto& row : a) {
        for (double value : row) {
            if (!std::isfinite(value)) {
                return false;
            }
            largestEntry = std::fmax(largestEntry, std::fabs(value));
        }
    }
    if (largestEntry == 0.0) {
        return false;
    }
    const double pivotThreshold = kSingularPivotTolerance * largestEntry;

    // Forward elimination to upper triangular form.
    for (std::size_t col = 0; col < N; ++col) {
        std::size_t pivotRow = col;
        for (std::size_t row = col + 1; row < N; ++row) {
            if (std::fabs(a[row][col]) > std::fabs(a[pivotRow][col])) {
                pivotRow = row;
            }
        }
        if (std::fabs(a[pivotRow][col]) <= pivotThreshold) {
            return false;
        }
        std::swap(a[col], a[pivotRow]);
        std::swap(b[col], b[pivotRow]);
        for (std::size_t row = col + 1; row < N; ++row) {
            const double factor = a[row][col] / a[col][col];
            for (std::size_t k = col; k < N; ++k) {
                a[row][k] -= factor * a[col][k];
            }
            b[row] -= factor * b[col];
        }
    }

    // Back substitution.
    Vector<N> solution{};
    for (std::size_t i = N; i-- > 0;) {
        double sum = b[i];
        for (std::size_t k = i + 1; k < N; ++k) {
            sum -= a[i][k] * solution[k];
        }
        solution[i] = sum / a[i][i];
        if (!std::isfinite(solution[i])) {
            return false;
        }
    }
    x = solution;
    return true;
}

#endif // LinearSolver_h

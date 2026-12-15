#ifndef CircleFitter_h
#define CircleFitter_h

#include "Geometry.h"
#include <vector>

//! Outcome of a circle fit.
enum class CircleFitStatus
{
    Success,            //!< A valid circle was found.
    TooFewPoints,       //!< Fewer than three distinct points: infinitely many circles fit.
    Collinear,          //!< All points lie on one straight line: no finite circle fits.
    NumericalFailure    //!< The equations were singular or produced a non-finite/invalid circle.
};

//! Result of a circle fit.
struct CircleFitResult
{
    CircleFitStatus status = CircleFitStatus::NumericalFailure;
    //! The fitted circle (valid only when status == Success).
    Circle circle;
    //! Root-mean-square geometric error sqrt(mean((|p - c| - r)^2)) of the fitted circle.
    double rmsError = 0.0;
    //! Number of accepted geometric refinement steps (0 for a purely algebraic fit).
    int refinementSteps = 0;
};

//! Human readable explanation of a fit status, suitable for display to the user.
const char* describeFitStatus(CircleFitStatus status);

//! Algebraic least-squares circle fit (Kasa method).
//!
//! Writing the circle as x^2 + y^2 + D x + E y + F = 0 makes the residual
//! x_i^2 + y_i^2 + D x_i + E y_i + F linear in (D, E, F). Minimizing the sum of its squares gives
//! the 3x3 normal equations
//!   [Sxx Sxy Sx] [D]     [Sxz]
//!   [Sxy Syy Sy] [E] = - [Syz] ,   z_i = x_i^2 + y_i^2,
//!   [Sx  Sy  n ] [F]     [Sz ]
//! solved by Gaussian elimination with partial pivoting. Then
//!   center = (-D/2, -E/2),   radius = sqrt(D^2/4 + E^2/4 - F).
//! The points are first translated to their centroid and scaled to unit RMS distance, which
//! keeps the normal equations well conditioned regardless of where the points are.
//! Duplicate points are kept (they act as repeated observations) but at least three distinct,
//! non-collinear points are required.
CircleFitResult fitCircleAlgebraic(const std::vector<Vec2>& points);

//! Best-fit circle in the geometric least-squares sense: minimizes sum((|p_i - c| - r)^2), the
//! sum of squared distances from the points to the circle.
//!
//! Starts from the algebraic fit (which is exact for points on a circle, but biased toward
//! smaller circles for short or noisy arcs) and refines it with Levenberg-Marquardt iterations.
//! A step is accepted only if it reduces the geometric error, so the result is never worse than
//! the algebraic fit.
CircleFitResult fitCircle(const std::vector<Vec2>& points);

#endif // CircleFitter_h


#include "CircleFitter.h"
#include "LinearSolver.h"
#include <algorithm>
#include <cmath>
#include <cstddef>

namespace
{
    //! A circle is determined by three distinct, non-collinear points.
    constexpr std::size_t kMinimumDistinctPoints = 3;
    //! Smallest eigenvalue of the normalized point covariance below which the points are treated
    //! as collinear. After normalization the eigenvalues sum to 1, so this is a relative measure.
    constexpr double kCollinearityTolerance = 1e-10;

    // Levenberg-Marquardt parameters.
    constexpr int kMaxRefinementIterations = 100;
    constexpr double kInitialDamping = 1e-3;
    constexpr double kDampingFactor = 10.0;
    constexpr double kMinimumDamping = 1e-12;
    constexpr double kMaximumDamping = 1e12;
    //! Relative step length at which the iteration is considered converged.
    constexpr double kStepTolerance = 1e-12;
    //! Mean squared residual (normalized units) below which the fit is already exact.
    constexpr double kExactFitTolerance = 1e-28;
    //! Distance below which a point is considered to coincide with the circle center, where the
    //! direction of the residual gradient is undefined.
    constexpr double kCoincidentDistance = 1e-15;

    //! Points translated to their centroid and scaled to unit root-mean-square distance.
    struct NormalizedPoints
    {
        std::vector<Vec2> points;
        Vec2 centroid;
        double scale = 1.0;
    };

    //! Circle parameters (center x, center y, radius) in normalized coordinates.
    using CircleParameters = Vector<3>;

    std::size_t countDistinctPoints(std::vector<Vec2> points)
    {
        const auto lexicographicLess = [](const Vec2& a, const Vec2& b) {
            return a.x != b.x ? a.x < b.x : a.y < b.y;
        };
        const auto equal = [](const Vec2& a, const Vec2& b) { return a.x == b.x && a.y == b.y; };
        std::sort(points.begin(), points.end(), lexicographicLess);
        return static_cast<std::size_t>(
            std::unique(points.begin(), points.end(), equal) - points.begin());
    }

    NormalizedPoints normalize(const std::vector<Vec2>& points)
    {
        NormalizedPoints result;
        const double count = static_cast<double>(points.size());
        for (const Vec2& p : points) {
            result.centroid = result.centroid + p;
        }
        result.centroid = result.centroid / count;
        double sumSquaredDistance = 0.0;
        for (const Vec2& p : points) {
            const Vec2 d = p - result.centroid;
            sumSquaredDistance += d.x * d.x + d.y * d.y;
        }
        result.scale = std::sqrt(sumSquaredDistance / count);
        result.points.reserve(points.size());
        for (const Vec2& p : points) {
            result.points.push_back((p - result.centroid) / result.scale);
        }
        return result;
    }

    //! Smallest eigenvalue of the covariance matrix of centered points. It is the mean squared
    //! distance of the points from their best-fit line, so it is ~0 exactly when they are collinear.
    double smallestCovarianceEigenvalue(const std::vector<Vec2>& centeredPoints)
    {
        double sxx = 0.0;
        double syy = 0.0;
        double sxy = 0.0;
        for (const Vec2& p : centeredPoints) {
            sxx += p.x * p.x;
            syy += p.y * p.y;
            sxy += p.x * p.y;
        }
        const double count = static_cast<double>(centeredPoints.size());
        sxx /= count;
        syy /= count;
        sxy /= count;
        const double halfTrace = 0.5 * (sxx + syy);
        const double halfGap = std::hypot(0.5 * (sxx - syy), sxy);
        const double largest = halfTrace + halfGap;
        // lambdaMin = det / lambdaMax avoids the cancellation in halfTrace - halfGap.
        return largest > 0.0 ? (sxx * syy - sxy * sxy) / largest : 0.0;
    }

    //! Sum of squared geometric residuals (|p - c| - r)^2.
    double geometricCost(const std::vector<Vec2>& points, const CircleParameters& circle)
    {
        const Vec2 center(circle[0], circle[1]);
        double cost = 0.0;
        for (const Vec2& p : points) {
            const double residual = distance(p, center) - circle[2];
            cost += residual * residual;
        }
        return cost;
    }

    //! Validate the input and normalize it. Returns Success if a circle fit can be attempted.
    CircleFitStatus prepare(const std::vector<Vec2>& points, NormalizedPoints& normalized)
    {
        for (const Vec2& p : points) {
            if (!isFinite(p)) {
                return CircleFitStatus::NumericalFailure;
            }
        }
        if (countDistinctPoints(points) < kMinimumDistinctPoints) {
            return CircleFitStatus::TooFewPoints;
        }
        normalized = normalize(points);
        if (!(normalized.scale > 0.0) || !std::isfinite(normalized.scale)) {
            return CircleFitStatus::NumericalFailure;
        }
        if (smallestCovarianceEigenvalue(normalized.points) < kCollinearityTolerance) {
            return CircleFitStatus::Collinear;
        }
        return CircleFitStatus::Success;
    }

    //! Kasa fit on normalized points (see fitCircleAlgebraic in the header for the derivation).
    bool solveAlgebraic(const std::vector<Vec2>& points, CircleParameters& circle)
    {
        Matrix<3> normal{};
        Vector<3> rhs{};
        for (const Vec2& p : points) {
            const double z = p.x * p.x + p.y * p.y;
            const double row[3] = { p.x, p.y, 1.0 };
            for (int i = 0; i < 3; ++i) {
                for (int j = 0; j < 3; ++j) {
                    normal[i][j] += row[i] * row[j];
                }
                rhs[i] -= row[i] * z;
            }
        }
        Vector<3> def{};
        if (!solveLinearSystem(normal, rhs, def)) {
            return false;
        }
        const double a = -0.5 * def[0];
        const double b = -0.5 * def[1];
        const double radiusSquared = a * a + b * b - def[2];
        if (!(radiusSquared > 0.0) || !std::isfinite(radiusSquared)) {
            return false;
        }
        circle = { a, b, std::sqrt(radiusSquared) };
        return true;
    }

    //! Levenberg-Marquardt minimization of the geometric cost, starting from 'circle'.
    //! Residual r_i = |p_i - c| - r, Jacobian row J_i = [(cx - x_i)/d_i, (cy - y_i)/d_i, -1].
    //! Each iteration solves (J^T J + lambda diag(J^T J)) delta = -J^T r.
    //! \return Number of accepted steps.
    int refineGeometric(const std::vector<Vec2>& points, CircleParameters& circle)
    {
        const double count = static_cast<double>(points.size());
        double cost = geometricCost(points, circle);
        double damping = kInitialDamping;
        int acceptedSteps = 0;

        for (int iteration = 0; iteration < kMaxRefinementIterations; ++iteration) {
            if (cost / count <= kExactFitTolerance) {
                break;
            }
            Matrix<3> jtj{};
            Vector<3> jtr{};
            const Vec2 center(circle[0], circle[1]);
            for (const Vec2& p : points) {
                const Vec2 offset = center - p;
                const double d = length(offset);
                const double residual = d - circle[2];
                const double jacobian[3] = {
                    d > kCoincidentDistance ? offset.x / d : 0.0,
                    d > kCoincidentDistance ? offset.y / d : 0.0,
                    -1.0
                };
                for (int i = 0; i < 3; ++i) {
                    for (int j = 0; j < 3; ++j) {
                        jtj[i][j] += jacobian[i] * jacobian[j];
                    }
                    jtr[i] += jacobian[i] * residual;
                }
            }

            // Increase the damping until a step reduces the cost (or give up).
            bool improved = false;
            bool converged = false;
            while (!improved && damping <= kMaximumDamping) {
                Matrix<3> lhs = jtj;
                Vector<3> rhs{};
                for (int i = 0; i < 3; ++i) {
                    lhs[i][i] *= 1.0 + damping;
                    rhs[i] = -jtr[i];
                }
                Vector<3> step{};
                if (solveLinearSystem(lhs, rhs, step)) {
                    const CircleParameters candidate = {
                        circle[0] + step[0], circle[1] + step[1], circle[2] + step[2] };
                    const double candidateCost = geometricCost(points, candidate);
                    if (candidate[2] > 0.0 && std::isfinite(candidateCost) && candidateCost < cost) {
                        const double stepLength = std::sqrt(
                            step[0] * step[0] + step[1] * step[1] + step[2] * step[2]);
                        const double parameterLength = std::sqrt(
                            circle[0] * circle[0] + circle[1] * circle[1] + circle[2] * circle[2]);
                        converged = stepLength <= kStepTolerance * (1.0 + parameterLength);
                        circle = candidate;
                        cost = candidateCost;
                        damping = std::max(damping / kDampingFactor, kMinimumDamping);
                        ++acceptedSteps;
                        improved = true;
                        break;
                    }
                }
                damping *= kDampingFactor;
            }
            if (!improved || converged) {
                break;
            }
        }
        return acceptedSteps;
    }

    //! Convert a normalized-space solution back to the caller's coordinates.
    CircleFitResult makeResult(const NormalizedPoints& normalized, const CircleParameters& circle,
                               int refinementSteps)
    {
        CircleFitResult result;
        result.circle.center = normalized.centroid + Vec2(circle[0], circle[1]) * normalized.scale;
        result.circle.radius = circle[2] * normalized.scale;
        const double count = static_cast<double>(normalized.points.size());
        result.rmsError = std::sqrt(geometricCost(normalized.points, circle) / count)
            * normalized.scale;
        result.refinementSteps = refinementSteps;
        const bool valid = isFinite(result.circle.center) && std::isfinite(result.circle.radius)
            && result.circle.radius > 0.0 && std::isfinite(result.rmsError);
        result.status = valid ? CircleFitStatus::Success : CircleFitStatus::NumericalFailure;
        return result;
    }

    CircleFitResult fit(const std::vector<Vec2>& points, bool refine)
    {
        CircleFitResult failure;
        NormalizedPoints normalized;
        failure.status = prepare(points, normalized);
        if (failure.status != CircleFitStatus::Success) {
            return failure;
        }
        CircleParameters circle{};
        if (!solveAlgebraic(normalized.points, circle)) {
            failure.status = CircleFitStatus::NumericalFailure;
            return failure;
        }
        const int steps = refine ? refineGeometric(normalized.points, circle) : 0;
        return makeResult(normalized, circle, steps);
    }
}

const char* describeFitStatus(CircleFitStatus status)
{
    switch (status) {
    case CircleFitStatus::Success:
        return "Best-fit circle found.";
    case CircleFitStatus::TooFewPoints:
        return "Select at least 3 distinct points to fit a circle.";
    case CircleFitStatus::Collinear:
        return "The selected points are collinear: no circle fits them.";
    case CircleFitStatus::NumericalFailure:
        return "The circle could not be computed reliably for these points.";
    }
    return "Unknown fit status.";
}

CircleFitResult fitCircleAlgebraic(const std::vector<Vec2>& points)
{
    return fit(points, false);
}

CircleFitResult fitCircle(const std::vector<Vec2>& points)
{
    return fit(points, true);
}

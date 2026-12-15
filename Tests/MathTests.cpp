//! Automated tests for the GUI-independent modules: linear solver, grid model, coordinate
//! mapping, circle rasterization and circle fitting. Returns 0 if every check passes.

#include "CircleFitter.h"
#include "CircleRasterizer.h"
#include "GridLayout.h"
#include "LinearSolver.h"
#include "PointGrid.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace
{
    int gChecks = 0;
    int gFailures = 0;

    void check(bool condition, const std::string& description)
    {
        ++gChecks;
        if (!condition) {
            ++gFailures;
            std::cout << "  FAILED: " << description << std::endl;
        }
    }

    bool near(double a, double b, double tolerance)
    {
        return std::fabs(a - b) <= tolerance;
    }

    std::string describe(const Circle& c)
    {
        std::ostringstream s;
        s << "circle(" << c.center.x << ", " << c.center.y << "; r=" << c.radius << ")";
        return s.str();
    }

    constexpr int kGrid = 20;

    // ------------------------------------------------------------------ linear solver

    void testLinearSolver()
    {
        std::cout << "Linear solver" << std::endl;
        // Needs pivoting: a[0][0] == 0.
        Matrix<3> a = { { { 0, 2, 1 }, { 1, 1, 1 }, { 2, 1, 3 } } };
        Vector<3> expected = { 1.0, -2.0, 3.0 };
        Vector<3> b{};
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j) {
                b[i] += a[i][j] * expected[j];
            }
        }
        Vector<3> x{};
        check(solveLinearSystem(a, b, x), "solves a regular system requiring pivoting");
        for (int i = 0; i < 3; ++i) {
            check(near(x[i], expected[i], 1e-12), "solution component matches");
        }
        Matrix<3> singular = { { { 1, 2, 3 }, { 2, 4, 6 }, { 1, 0, 1 } } };
        check(!solveLinearSystem(singular, b, x), "rejects a singular system");
        Matrix<3> zero{};
        check(!solveLinearSystem(zero, b, x), "rejects the zero matrix");
        Matrix<3> withNan = a;
        withNan[1][1] = std::nan("");
        check(!solveLinearSystem(withNan, b, x), "rejects non-finite input");
    }

    // ------------------------------------------------------------------ grid model / layout

    void testPointGridAndLayout()
    {
        std::cout << "Point grid and layout" << std::endl;
        PointGrid grid(kGrid);
        check(grid.selectedCount() == 0, "grid starts unselected");
        grid.toggle(GridIndex{ 3, 4 });
        check(grid.isSelected(GridIndex{ 3, 4 }) && grid.selectedCount() == 1, "toggle selects");
        grid.toggle(GridIndex{ 3, 4 });
        check(!grid.isSelected(GridIndex{ 3, 4 }), "second toggle deselects");
        grid.setSelected(GridIndex{ -1, 0 }, true);
        grid.setSelected(GridIndex{ 0, kGrid }, true);
        check(grid.selectedCount() == 0, "out-of-range indices are ignored");
        grid.setSelected(GridIndex{ 1, 2 }, true);
        grid.setSelected(GridIndex{ 5, 0 }, true);
        const std::vector<Vec2> positions = grid.selectedPositions();
        check(positions.size() == 2 && positions[0].x == 5 && positions[0].y == 0
              && positions[1].x == 1 && positions[1].y == 2, "selected positions row by row");
        grid.clearSelection();
        check(grid.selectedCount() == 0, "clear returns to original state");

        GridIndex index;
        check(grid.findNearestPoint(Vec2(2.49, 7.51), index) && index.column == 2 && index.row == 8,
              "nearest point picking");
        check(grid.findNearestPoint(Vec2(-0.5, 19.49), index) && index.column == 0 && index.row == 19,
              "picking at the outer cell edges");
        check(!grid.findNearestPoint(Vec2(-0.51, 3.0), index), "picking left of the grid fails");
        check(!grid.findNearestPoint(Vec2(3.0, 19.5), index), "picking below the grid fails");
        check(!grid.findNearestPoint(Vec2(std::nan(""), 3.0), index), "picking NaN fails");

        const GridLayout square(520, 520, kGrid);
        check(near(square.spacing(), 520.0 / 21.0, 1e-12), "spacing leaves one-spacing margins");
        check(near(square.gridToCanvas(Vec2(0, 0)).x, square.spacing(), 1e-9), "first point at margin");
        check(near(square.gridToCanvas(Vec2(19, 19)).y, 520 - square.spacing(), 1e-9),
              "last point at margin");
        const GridLayout wide(800, 400, kGrid);
        const Vec2 centerPoint = wide.gridToCanvas(Vec2(9.5, 9.5));
        check(near(centerPoint.x, 400, 1e-9) && near(centerPoint.y, 200, 1e-9),
              "grid centered in a non-square window");
        const Vec2 p(123.25, 77.5);
        const Vec2 roundTrip = wide.gridToCanvas(wide.canvasToGrid(p));
        check(near(roundTrip.x, p.x, 1e-9) && near(roundTrip.y, p.y, 1e-9), "canvas/grid round trip");
        const GridLayout degenerate(0, 0, kGrid);
        check(std::isfinite(degenerate.canvasToGrid(Vec2(1, 1)).x), "0x0 window does not divide by 0");
    }

    // ------------------------------------------------------------------ rasterization

    //! Independent brute-force reference: test every grid point against every grid line.
    std::set<GridIndex> rasterizeReference(const Circle& c, int n)
    {
        std::set<GridIndex> result;
        if (!(c.radius > kMinimumRasterRadius)) {
            return result;
        }
        for (int j = 0; j < n; ++j) {
            for (int i = 0; i < n; ++i) {
                // Row j crossings near point i, and column i crossings near point j.
                const double dy = j - c.center.y;
                const double dx = i - c.center.x;
                bool hit = false;
                if (std::fabs(dy) <= c.radius) {
                    const double h = std::sqrt(std::max(0.0, c.radius * c.radius - dy * dy));
                    for (double x : { c.center.x - h, c.center.x + h }) {
                        hit = hit || (x >= i - 0.5 && x < i + 0.5);
                    }
                }
                if (std::fabs(dx) <= c.radius) {
                    const double h = std::sqrt(std::max(0.0, c.radius * c.radius - dx * dx));
                    for (double y : { c.center.y - h, c.center.y + h }) {
                        hit = hit || (y >= j - 0.5 && y < j + 0.5);
                    }
                }
                if (hit) {
                    result.insert(GridIndex{ i, j });
                }
            }
        }
        return result;
    }

    //! True if the points form a single 8-connected component.
    bool isEightConnected(const std::vector<GridIndex>& points)
    {
        if (points.empty()) {
            return true;
        }
        std::set<GridIndex> remaining(points.begin(), points.end());
        std::vector<GridIndex> stack = { *remaining.begin() };
        remaining.erase(remaining.begin());
        while (!stack.empty()) {
            const GridIndex p = stack.back();
            stack.pop_back();
            for (int dr = -1; dr <= 1; ++dr) {
                for (int dc = -1; dc <= 1; ++dc) {
                    const auto it = remaining.find(GridIndex{ p.column + dc, p.row + dr });
                    if (it != remaining.end()) {
                        stack.push_back(*it);
                        remaining.erase(it);
                    }
                }
            }
        }
        return remaining.empty();
    }

    void checkRasterInvariants(const Circle& c, const RasterizationResult& r)
    {
        const std::string name = describe(c);
        const std::set<GridIndex> reference = rasterizeReference(c, kGrid);
        check(std::set<GridIndex>(r.points.begin(), r.points.end()) == reference,
              name + ": matches brute-force reference");
        check(std::is_sorted(r.points.begin(), r.points.end())
              && std::adjacent_find(r.points.begin(), r.points.end()) == r.points.end(),
              name + ": points sorted and unique");
        double inner = 1e300;
        double outer = -1.0;
        for (const GridIndex& p : r.points) {
            const double d = distance(toGridPosition(p), c.center);
            check(std::fabs(d - c.radius) <= 0.5 + 1e-9, name + ": point within 1/2 of circle");
            check(p.column >= 0 && p.column < kGrid && p.row >= 0 && p.row < kGrid,
                  name + ": point inside grid");
            inner = std::min(inner, d);
            outer = std::max(outer, d);
        }
        if (!r.points.empty()) {
            check(near(r.innerRadius, inner, 1e-12) && near(r.outerRadius, outer, 1e-12),
                  name + ": inner/outer radii are min/max point distances");
            check(r.innerRadius <= c.radius + 0.5 && r.outerRadius >= c.radius - 0.5,
                  name + ": bounds bracket the radius within 1/2");
        }
    }

    void testRasterization()
    {
        std::cout << "Circle rasterization" << std::endl;

        // Zero / degenerate radius.
        check(rasterizeCircle(Circle{ Vec2(5, 5), 0.0 }, kGrid).points.empty(), "zero radius is empty");
        check(rasterizeCircle(Circle{ Vec2(5, 5), -2.0 }, kGrid).points.empty(), "negative radius is empty");
        check(rasterizeCircle(Circle{ Vec2(std::nan(""), 5), 2.0 }, kGrid).points.empty(), "NaN center is empty");
        check(rasterizeCircle(Circle{ Vec2(5, 5), 1e300 }, kGrid).points.empty(),
              "enormous circle around the grid selects nothing");
        check(rasterizeCircle(Circle{ Vec2(-50, -50), 10 }, kGrid).points.empty(), "circle off the grid is empty");

        // Tiny circle between grid points touches no grid line: empty, but valid.
        const RasterizationResult tiny = rasterizeCircle(Circle{ Vec2(4.5, 4.5), 0.2 }, kGrid);
        check(tiny.points.empty(), "tiny circle between grid lines is empty");

        // Small circle around a grid point: exactly its 4 neighbors.
        const Circle small{ Vec2(7, 7), 1.0 };
        const RasterizationResult smallResult = rasterizeCircle(small, kGrid);
        checkRasterInvariants(small, smallResult);
        check(smallResult.points.size() == 4, "r=1 around a grid point selects its 4 neighbors");
        check(near(smallResult.innerRadius, 1.0, 1e-12) && near(smallResult.outerRadius, 1.0, 1e-12),
              "r=1 around a grid point has inner = outer = 1");

        // Symmetric circle: result invariant under the symmetries of the square.
        const Circle symmetric{ Vec2(9.5, 9.5), 7.3 };
        const RasterizationResult sym = rasterizeCircle(symmetric, kGrid);
        checkRasterInvariants(symmetric, sym);
        const std::set<GridIndex> symSet(sym.points.begin(), sym.points.end());
        bool mirrored = true;
        for (const GridIndex& p : sym.points) {
            mirrored = mirrored && symSet.count(GridIndex{ 19 - p.column, p.row })
                && symSet.count(GridIndex{ p.column, 19 - p.row })
                && symSet.count(GridIndex{ p.row, p.column });
        }
        check(mirrored, "circle centered on the grid is symmetric (mirror and diagonal)");
        check(isEightConnected(sym.points), "symmetric circle is 8-connected");

        // Large circle clipped by the grid boundary, and circle near the boundary.
        const Circle large{ Vec2(9.5, 9.5), 12.0 };
        checkRasterInvariants(large, rasterizeCircle(large, kGrid));
        check(!rasterizeCircle(large, kGrid).points.empty(), "large clipped circle still selects corner arcs");
        const Circle edge{ Vec2(0.3, 10.2), 4.6 };
        checkRasterInvariants(edge, rasterizeCircle(edge, kGrid));

        // Reference mock-up geometry: center ~(12.49, 8.41), radius ~6.2 grid units.
        const Circle mockup{ Vec2(12.49, 8.41), 6.2 };
        const RasterizationResult mock = rasterizeCircle(mockup, kGrid);
        checkRasterInvariants(mockup, mock);
        check(isEightConnected(mock.points), "mock-up circle is 8-connected");
        std::cout << "  mock-up circle: " << mock.points.size() << " points, inner "
                  << mock.innerRadius << ", outer " << mock.outerRadius << std::endl;

        // Randomized: arbitrary centers and radii, including partial and fully clipped circles.
        std::mt19937 rng(12345);
        std::uniform_real_distribution<double> centerDist(-5.0, 24.0);
        std::uniform_real_distribution<double> radiusDist(0.0, 15.0);
        int connectedChecked = 0;
        const int failuresBefore = gFailures;
        for (int trial = 0; trial < 5000; ++trial) {
            const Circle c{ Vec2(centerDist(rng), centerDist(rng)), radiusDist(rng) };
            const RasterizationResult r = rasterizeCircle(c, kGrid);
            checkRasterInvariants(c, r);
            // Circles whose cells lie fully inside the grid must form a closed, gap-free curve.
            const double margin = c.radius + 1.0;
            if (c.radius >= 1.0 && c.center.x - margin >= 0 && c.center.x + margin <= 19
                && c.center.y - margin >= 0 && c.center.y + margin <= 19) {
                ++connectedChecked;
                check(isEightConnected(r.points), describe(c) + ": 8-connected");
            }
        }
        std::cout << "  5000 random circles (" << connectedChecked << " checked for connectivity), "
                  << (gFailures - failuresBefore) << " failures" << std::endl;

        // Dedicated gap-free sweep: random circles whose cells all lie inside the grid.
        const int sweepFailuresBefore = gFailures;
        std::uniform_real_distribution<double> unit(0.0, 1.0);
        const int sweepCount = 20000;
        for (int trial = 0; trial < sweepCount; ++trial) {
            const double radius = 0.5 + unit(rng) * 8.0;
            const double margin = radius + 1.0;
            const double span = 19.0 - 2.0 * margin;
            const Circle c{ Vec2(margin + unit(rng) * span, margin + unit(rng) * span), radius };
            check(isEightConnected(rasterizeCircle(c, kGrid).points), describe(c) + ": 8-connected");
        }
        std::cout << "  " << sweepCount << " interior circles (r 0.5..8.5) checked for 8-connectivity, "
                  << (gFailures - sweepFailuresBefore) << " failures" << std::endl;
    }

    // ------------------------------------------------------------------ circle fitting

    std::vector<Vec2> pointsOnCircle(const Circle& c, double startAngle, double endAngle, int count)
    {
        std::vector<Vec2> points;
        for (int i = 0; i < count; ++i) {
            const double t = startAngle + (endAngle - startAngle) * i / (count - 1);
            points.push_back(c.center + Vec2(std::cos(t), std::sin(t)) * c.radius);
        }
        return points;
    }

    void checkFit(const std::vector<Vec2>& points, const Circle& expected, double tolerance,
                  const std::string& name)
    {
        const CircleFitResult fit = fitCircle(points);
        check(fit.status == CircleFitStatus::Success, name + ": succeeds");
        check(near(fit.circle.center.x, expected.center.x, tolerance)
              && near(fit.circle.center.y, expected.center.y, tolerance)
              && near(fit.circle.radius, expected.radius, tolerance),
              name + ": recovers " + describe(expected) + " got " + describe(fit.circle));
    }

    void testCircleFitting()
    {
        std::cout << "Circle fitting" << std::endl;
        const Circle reference{ Vec2(9.3, 8.7), 6.4 };

        checkFit(pointsOnCircle(reference, 0.0, 2.0 * kPi * 2 / 3, 3), reference, 1e-9, "3 exact points");
        checkFit(pointsOnCircle(reference, 0.0, 2.0 * kPi, 40), reference, 1e-9, "40 exact points");
        checkFit(pointsOnCircle(reference, 0.3, 1.1, 6), reference, 1e-7, "short exact arc");
        const Circle far{ Vec2(1.0e4, -2.0e4), 3.0 };
        checkFit(pointsOnCircle(far, 0.0, 6.0, 12), far, 1e-6, "circle far from the origin");

        // Unevenly distributed points: dense on one side, sparse on the other.
        std::vector<Vec2> uneven = pointsOnCircle(reference, 0.0, 0.8, 15);
        const std::vector<Vec2> sparse = pointsOnCircle(reference, 2.5, 4.5, 3);
        uneven.insert(uneven.end(), sparse.begin(), sparse.end());
        checkFit(uneven, reference, 1e-9, "unevenly distributed exact points");

        // Grid-quantized points (what the user actually clicks): geometric fit beats Kasa.
        const RasterizationResult raster = rasterizeCircle(Circle{ Vec2(9.4, 10.1), 6.3 }, kGrid);
        std::vector<Vec2> quantized;
        for (const GridIndex& p : raster.points) {
            quantized.push_back(toGridPosition(p));
        }
        const CircleFitResult geometric = fitCircle(quantized);
        const CircleFitResult algebraic = fitCircleAlgebraic(quantized);
        check(geometric.status == CircleFitStatus::Success && algebraic.status == CircleFitStatus::Success,
              "quantized points fit");
        check(geometric.rmsError <= algebraic.rmsError + 1e-12, "geometric refinement never increases error");
        check(near(geometric.circle.center.x, 9.4, 0.15) && near(geometric.circle.center.y, 10.1, 0.15)
              && near(geometric.circle.radius, 6.3, 0.15), "quantized fit close to the true circle");
        check(geometric.rmsError < 0.5, "quantized fit RMS error below half a grid unit");

        // Noisy partial arc: Kasa is biased toward a smaller radius; refinement must not be worse.
        std::mt19937 rng(7);
        std::normal_distribution<double> noise(0.0, 0.05);
        std::vector<Vec2> noisyArc = pointsOnCircle(reference, 0.0, 1.2, 30);
        for (Vec2& p : noisyArc) {
            p = p + Vec2(noise(rng), noise(rng));
        }
        const CircleFitResult noisyGeo = fitCircle(noisyArc);
        const CircleFitResult noisyAlg = fitCircleAlgebraic(noisyArc);
        check(noisyGeo.status == CircleFitStatus::Success, "noisy arc fits");
        check(noisyGeo.rmsError <= noisyAlg.rmsError + 1e-12, "noisy arc: refinement reduces error");
        std::cout << "  noisy arc: algebraic r=" << noisyAlg.circle.radius << " rms=" << noisyAlg.rmsError
                  << ", geometric r=" << noisyGeo.circle.radius << " rms=" << noisyGeo.rmsError
                  << " (" << noisyGeo.refinementSteps << " steps), true r=" << reference.radius << std::endl;

        // Degenerate input.
        check(fitCircle({}).status == CircleFitStatus::TooFewPoints, "no points");
        check(fitCircle({ Vec2(1, 1) }).status == CircleFitStatus::TooFewPoints, "one point");
        check(fitCircle({ Vec2(1, 1), Vec2(4, 2) }).status == CircleFitStatus::TooFewPoints, "two points");
        check(fitCircle({ Vec2(1, 1), Vec2(1, 1), Vec2(4, 2), Vec2(4, 2) }).status
              == CircleFitStatus::TooFewPoints, "duplicates of two points");
        check(fitCircle({ Vec2(0, 0), Vec2(1, 1), Vec2(2, 2), Vec2(5, 5) }).status
              == CircleFitStatus::Collinear, "diagonal collinear points");
        check(fitCircle({ Vec2(3, 0), Vec2(3, 7), Vec2(3, 19) }).status
              == CircleFitStatus::Collinear, "vertical collinear points");
        check(fitCircle({ Vec2(0, 2), Vec2(1, 1), Vec2(1, 1), Vec2(2, 0) }).status
              == CircleFitStatus::Collinear, "collinear points with a duplicate");
        check(fitCircle({ Vec2(0, 0), Vec2(1, std::nan("")), Vec2(2, 5) }).status
              == CircleFitStatus::NumericalFailure, "non-finite input");

        // Duplicates do not prevent a fit when 3 distinct points exist.
        const std::vector<Vec2> withDuplicates = { Vec2(0, 0), Vec2(0, 0), Vec2(4, 0), Vec2(0, 4) };
        const CircleFitResult dup = fitCircle(withDuplicates);
        check(dup.status == CircleFitStatus::Success && near(dup.circle.center.x, 2, 1e-9)
              && near(dup.circle.center.y, 2, 1e-9) && near(dup.circle.radius, std::sqrt(8.0), 1e-9),
              "duplicate point with 3 distinct points");

        // Nearly collinear grid points (extreme case on a 20x20 grid): huge but finite circle.
        const CircleFitResult nearlyCollinear = fitCircle({ Vec2(0, 0), Vec2(10, 0), Vec2(19, 1) });
        check(nearlyCollinear.status == CircleFitStatus::Success
              && std::isfinite(nearlyCollinear.circle.radius) && nearlyCollinear.circle.radius > 19,
              "nearly collinear grid points give a large finite circle");
        check(near(distance(Vec2(19, 1), nearlyCollinear.circle.center), nearlyCollinear.circle.radius, 1e-7),
              "nearly collinear circle passes through the points");
        std::cout << "  nearly collinear (0,0),(10,0),(19,1): r=" << nearlyCollinear.circle.radius << std::endl;
    }
}

int main()
{
    testLinearSolver();
    testPointGridAndLayout();
    testRasterization();
    testCircleFitting();
    std::cout << std::endl << (gChecks - gFailures) << " / " << gChecks << " checks passed" << std::endl;
    return gFailures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}

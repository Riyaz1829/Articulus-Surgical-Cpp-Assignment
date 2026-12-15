# Articulus Surgical — C++ Software Engineer Assignment

Two interactive OpenGL/GLUT programs, built on the supplied `Canvas` skeleton:

| Program | What it does |
|---|---|
| **Problem1** — Circle Rasterization | Click and drag to define a circle. On release, the grid points that best represent the circle turn blue, and the circle is shown with its inner and outer bounding circles. |
| **Problem2** — Best-Fit Circle | Click grid points to toggle them. Press **G** to show the least-squares best-fit circle and **C** to clear. |

A third console program, **Tests**, tests the geometry and numerical code automatically, with no window.

---

## 1. Building and running

**Requirements**
- Windows 10/11
- Visual Studio 2022 (Community or Build Tools) with the **Desktop development with C++** workload. This provides the MSVC v143 toolset and the Windows 10/11 SDK (`GL/gl.h`, `GL/glu.h`, `opengl32.lib`, `glu32.lib`).
- No third-party libraries. GLUT 3.7 (`glut.h`, `glut32.lib`, `glut32.dll`) came with the skeleton and is in `Common/`.

**The platform must be Win32 (x86).** The supplied `glut32.lib` and `glut32.dll` are 32-bit, so there is no x64 configuration.

**From Visual Studio:** open `ArticulusAssignment.sln`, choose `Debug|x86` or `Release|x86`, set *Problem1* or *Problem2* as the startup project and press F5.

**From a Developer Command Prompt:**
```bat
msbuild ArticulusAssignment.sln /p:Configuration=Release /p:Platform=x86
bin\Release\Tests.exe
bin\Release\Problem1.exe
bin\Release\Problem2.exe
```
The executables go to `bin\<Configuration>\`. A post-build step copies `glut32.dll` there, so the programs also start by double-clicking. Intermediate files go to `build\`.

**Controls**

| | Problem 1 | Problem 2 |
|---|---|---|
| Left button down | Set the circle center and reset the grid | Toggle the nearest grid point (gray ⇄ blue) |
| Drag (left button) | Set the radius (the circle follows the mouse) | — |
| Left button up | Rasterize: highlight points, draw 3 circles | — |
| `G` / `g` | — | Fit and display the best-fit circle |
| `C` / `c` | — | Clear the selection and the circle |
| `Esc` | Quit | Quit |

Both programs print results to the console window as well as to the status line inside the window. All lengths are in **grid units**, where the distance between neighboring points is 1.

---

## 2. Project structure

```
ArticulusAssignment.sln
Common/                     shared code (one copy, used by all three projects)
  Canvas.h/.cpp             the supplied skeleton, extended (see §3)
  GridCanvas.h/.cpp         base canvas: grid drawing, status text, mouse→grid conversion
  GridLayout.h/.cpp         canvas-space ⇄ grid-space mapping (pure math)
  PointGrid.h/.cpp          grid model: per-point selection state (pure)
  Geometry.h                Vec2, Circle
  CircleRasterizer.h/.cpp   Problem 1 algorithm (pure)
  CircleFitter.h/.cpp       Problem 2 algorithm (pure)
  LinearSolver.h            Gaussian elimination with partial pivoting (pure)
  Common.props, Glut.props  shared MSBuild settings (compiler flags; GLUT link + DLL copy)
  glut.h, glut32.lib, glut32.dll
Problem1/  main.cpp, RasterCanvas.h/.cpp   (Problem 1 user interface)
Problem2/  main.cpp, FitCanvas.h/.cpp      (Problem 2 user interface)
Tests/     MathTests.cpp                   (automated tests for the pure modules)
docs/      screenshots, test log
```

**Layering.** The algorithms (`CircleRasterizer`, `CircleFitter`, `LinearSolver`, `PointGrid`, `GridLayout`) contain no OpenGL or GLUT code. That keeps them independently testable, and the `Tests` project links only these files. Only `Canvas`, `GridCanvas` and the two application canvases touch OpenGL.

**Naming conventions** (following the skeleton): types `PascalCase`; functions and variables `camelCase`; data members `_camelCase`; compile-time constants `kPascalCase`; static singleton accessors `PascalCase` as in the skeleton. There are no mutable globals. The only global state is the skeleton's `Canvas` singleton, which GLUT's C callbacks require.

---

## 3. Changes to the supplied skeleton

`Canvas` was extended rather than replaced. Its original public and protected interface is unchanged.

- **Mouse drag:** a new virtual `onMouseMove(x, y)` connected to `glutMotionFunc`. The starter did not register motion events, so dragging was impossible.
- **Floating-point primitives:** `drawPoint(x, y, color, diameter)`, `drawCircle(x, y, radius, color, penWidth)` and `drawText(...)`. Geometry is never rounded to whole pixels, so circle centers are never snapped.
- **Thick pens:** many OpenGL drivers cap smooth line widths at 1 px. Pens wider than 1.5 px are therefore drawn as a filled ring with anti-aliased edges, which looks the same on every driver. The number of polygon segments grows with the radius, so large circles stay smooth.
- **Y-flip fix:** the starter mapped canvas row `y` to OpenGL `height - y + 0.5`, which is one pixel below the pixel center. The correct value is `height - y - 0.5`. The integer overloads now forward to the float ones with the right offset.
- `<cstdlib>` is included before `glut.h`. GLUT 3.7 re-declares `exit()`, and current MSVC reports error C2381 if the C runtime's declaration comes after it.
- `GLUT_NO_WARNING_DISABLE` is defined so `glut.h` does not globally silence conversion warnings. The code compiles cleanly at `/W4` with those warnings turned on.
- The project now targets the VS2022 toolset (v143), C++17 and the latest Windows SDK. The original targeted VS2013 (v120).

---

## 4. Coordinate spaces

There are two logical spaces, kept separate as the assignment asks:

- **Canvas space:** pixels, origin at the top left, Y down (the `Canvas` convention). Pixel `(px, py)` has its center at `(px + 0.5, py + 0.5)`.
- **Grid space:** grid point *(column, row)* lies exactly at *(column, row)*, and 1 unit equals the grid spacing.

`GridLayout` maps between the two. It is recomputed from the current window size, with spacing `s = min(width, height) / (n + 1)` (one spacing of margin on each side) and the grid centered in the window. All model geometry (user circles, fitted circles, selections) is stored in grid space. **Resizing the window rescales the drawing without changing the model, and the circle center is never snapped to a grid point.**

---

## 5. Problem 1 — Circle rasterization

### 5.1 Which grid points represent the circle

The assignment asks what it means for a point to be the *nearest neighbor* of the circle. A first idea is "all points whose distance from the circumference is less than *t*". That needs an arbitrary tolerance *t*: too small and the result has gaps, too large and the band is too thick.

This solution uses **grid-intersect quantization** instead, a standard way of turning a continuous curve into grid points. The circle is sampled where it actually crosses the grid's own lines:

> For every horizontal grid line *y = j* and every vertical grid line *x = i* that the circle crosses, each crossing point is replaced by **the grid point on that same line nearest to it**. Equivalently, it is replaced by the point whose cell (the unit square centered on it) contains the crossing. The rasterized circle is the union of these points.

For row *j*, the crossings solve (x − cx)² + (j − cy)² = r²:

  x = cx ± √(r² − (j − cy)²),   for every j with |j − cy| ≤ r,

and the selected column is `floor(x + 0.5)`. Columns are handled the same way with x and y swapped.

**Why this is a good definition**
- **No tolerance parameter.** The only length involved is the grid's own spacing.
- **Accuracy bound.** A selected point lies at most ½ grid unit from a point on the circle, measured along a grid line. By the triangle inequality, **| ‖p − c‖ − r | ≤ ½** for every selected point.
- **Same behavior in every direction.** Where the circle runs steeply (near its left and right extremes), each row crosses it once per side. Where it runs flat (near its top and bottom), the columns do. Using both families keeps the curve continuous in all eight octants without the octant case analysis that Bresenham-style algorithms need. Near 45° a row and a column can pick different but adjacent points, which gives the occasional pairs of points visible in the reference mock-up.
- **No gaps.** For circles whose cells lie inside the grid, the selected points form one 8-connected closed curve. This is checked automatically on thousands of random circles (§7).
- **Sub-pixel exact.** The center and radius are continuous values and nothing is rounded except the final choice of the nearest point on each line.

**Inner and outer circles.** These are the smallest and largest distances from the true center to the selected points, so the red circles pass through the nearest and farthest highlighted points. By the bound above, *r − ½ ≤ inner ≤ outer ≤ r + ½*.

### 5.2 Edge cases

| Case | Behavior |
|---|---|
| Click without drag (radius 0) | A zero-radius circle has no circumference, so nothing is highlighted. The status line says *"Zero radius: drag to define a circle."* |
| Tiny circle that crosses no grid line | No points are selected. The user circle is still drawn and the status line says that no grid point represents it. |
| Circle partly outside the grid | Crossings outside the grid's cells are dropped, so the circle is clipped cleanly. Points on the border are not piled up. |
| Circle entirely outside or around the grid | Empty selection, handled as above. |
| Tangent grid line (r² − d² ≈ 0) | Small negative values from rounding are clamped to 0, giving one crossing. Duplicates are removed. |
| Crossing exactly halfway between points | Goes to the higher index (`floor(x + 0.5)`), which is deterministic. |
| Huge or non-finite values | Line ranges are clamped as doubles before any conversion to `int`, so there is no overflow or undefined behavior. NaN input gives an empty result. |
| New click | The grid is reset to its original state before the new circle starts. |

### 5.3 Complexity

Only the *m = O(min(r, n))* grid lines the circle crosses are visited, each in O(1). The candidates are then sorted and de-duplicated, so the total is **O(m log m)**, independent of the n² grid size. A naive scan tests all n² points; this algorithm never does.

---

## 6. Problem 2 — Best-fit circle

### 6.1 Algebraic fit (Kåsa method)

Write the circle as x² + y² + D·x + E·y + F = 0. For point *i* the *algebraic residual* x_i² + y_i² + D·x_i + E·y_i + F is **linear** in (D, E, F). Minimizing the sum of its squares is therefore an ordinary linear least-squares problem, whose normal equations are

```
 [ Σx²  Σxy  Σx ] [D]     [ Σx·z ]
 [ Σxy  Σy²  Σy ] [E] = − [ Σy·z ] ,   z = x² + y²
 [ Σx   Σy   n  ] [F]     [ Σz   ]
```

with  center = (−D/2, −E/2),  radius = √(D²/4 + E²/4 − F).

**Numerical care.** Before solving, the points are translated to their centroid and scaled to unit RMS distance from it. Without this, the matrix entries for points around (10, 10) would range from about 1 to 10⁴, which badly affects conditioning. The 3 × 3 system is solved by **Gaussian elimination with partial pivoting**, implemented from scratch (`LinearSolver.h`). A pivot smaller than 10⁻¹² times the largest matrix entry is treated as singular and reported, never divided by.

### 6.2 Geometric refinement (Levenberg–Marquardt)

The Kåsa fit is exact for points that lie on a circle. For points that don't, such as grid-quantized or noisy points or short arcs, it minimizes the *algebraic* error, which is known to bias the radius toward smaller values. The true best fit minimizes the **sum of squared distances to the circle**:

  minimize  Σ ( ‖p_i − c‖ − r )²

This is nonlinear, so it is solved iteratively, starting from the Kåsa result. With residuals e_i = d_i − r, d_i = ‖p_i − c‖ and Jacobian row J_i = [ (c_x − x_i)/d_i, (c_y − y_i)/d_i, −1 ], each Levenberg–Marquardt step solves

  (JᵀJ + λ·diag(JᵀJ)) δ = −Jᵀe

with the same pivoting solver. A step is **accepted only if it lowers the geometric error**. Otherwise λ is increased ×10 and the step is retried. The iteration stops after convergence (step < 10⁻¹² relative), when no step helps, or after 100 iterations. As a result **the refined circle is never worse than the algebraic one**, and LM's damping keeps the refinement stable. The reported RMS error is √(mean (d_i − r)²) in grid units.

### 6.3 Degenerate input

| Input | Detection | Message |
|---|---|---|
| 0, 1 or 2 points | count of *distinct* points < 3 | *Select at least 3 distinct points to fit a circle.* |
| Duplicate points | counted once for the minimum; kept as repeated observations in the fit | — |
| Collinear points | smallest eigenvalue of the normalized covariance matrix < 10⁻¹⁰ (that eigenvalue is the mean squared distance to the best-fit line) | *The selected points are collinear: no circle fits them.* |
| Singular system or non-finite result | pivot test, `isfinite` checks, r² ≤ 0 | *The circle could not be computed reliably for these points.* |
| Nearly collinear (valid) | — | Fitted normally. The circle may be very large and extend past the window. |

On the 20 × 20 grid every selected point is distinct, but the fitter is a general routine and checks for duplicates anyway.

### 6.4 Interaction details
- A click picks the grid point whose cell contains the click, so there is no need to hit the 10 px dot exactly. Clicks outside the grid are ignored.
- When the selection changes after a fit, the circle is removed and the status line says *"Selection changed: press G to fit again."*, so an out-of-date circle is never left on screen.
- **G** and **C** are not case-sensitive.

---

## 7. Testing

Full details are in [`docs/TEST_REPORT.md`](docs/TEST_REPORT.md).

- **Build:** Debug and Release (Win32), MSVC 14.44 (v143). Clean rebuild with **0 warnings at `/W4`, 0 errors**.
- **Automated (`Tests.exe`): 187,821 / 187,821 checks passed.** These cover:
  - the linear solver, the grid model and the coordinate mapping;
  - rasterization of 5,000 random circles, compared against an independent brute-force reference and checked for the |d − r| ≤ ½ bound;
  - 20,000 interior circles checked for gaps (8-connectivity);
  - exact, uneven, noisy, far-away, duplicate, collinear and nearly collinear circle fits.
- **GUI:** both executables were driven with real Win32 mouse and keyboard messages, covering drag, release, the reset, zero, tiny, large and boundary circles, resizing, toggling, G, C and Esc. Every scenario passed. The screenshots in `docs/screenshots/` are genuine captures from those runs.

| Problem 1 (after release) | Problem 2 (best fit) |
|---|---|
| ![Problem 1](docs/screenshots/p1-02-mockup.png) | ![Problem 2](docs/screenshots/p2-07-uneven.png) |

---

## 8. Known limitations

- 32-bit only, because of the supplied GLUT binaries.
- GLUT 3.7's bitmap fonts are ASCII only and do not scale with the window.
- Problem 2 needs a new **G** after the selection changes. This is deliberate, so the displayed circle always matches the key press the user made.
- The optional extra credit (best-fit ellipse) is not implemented. The two required problems came first.
- A very large circle (Problem 1) or a fitted circle (Problem 2) can extend beyond the window and pass over the status text.

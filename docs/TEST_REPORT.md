# Test Report

All results below come from real runs on Windows 11. The raw output is in this folder.

## 1. Build

| Item | Value |
|---|---|
| Toolchain | Visual Studio 2022 Build Tools, MSVC 14.44.35207 (toolset v143), MSBuild 17.14 |
| SDK | Windows SDK 10.0.26100.0 |
| Platform | Win32 (x86), as required by the 32-bit GLUT binaries |
| Flags | `/W4`, C++17, `/permissive-`, `/sdl`, with GLUT's global warning suppression disabled (`GLUT_NO_WARNING_DISABLE`) |
| Result | **Debug and Release: clean rebuild of all 3 projects, 0 warnings, 0 errors** ([build_log.txt](build_log.txt)) |

## 2. Automated tests (`Tests.exe`)

**187,821 / 187,821 checks passed** in both Debug and Release ([test_output_release.txt](test_output_release.txt)). The process exit code is 0.

| Area | What is checked |
|---|---|
| Linear solver | A system that needs pivoting (zero first pivot) is solved to 1e-12. Singular, zero and NaN matrices are rejected. |
| Grid model | Toggle and deselect, out-of-range indices ignored, row-by-row positions, clear. Nearest-point picking, including the outer cell edges and clicks outside the grid or NaN. |
| Layout | Spacing and margins, centering in a non-square window, canvas ⇄ grid round trip, and a 0×0 window (no division by zero). |
| Rasterization: exact cases | Radius 0, negative radius, NaN center, a 1e300 radius, a circle off the grid, and a tiny circle between grid lines all give an empty result. r = 1 around a grid point gives exactly its 4 neighbors with inner = outer = 1. |
| Rasterization: invariants | For **5,000 random circles**, including partly and fully clipped ones: the result equals an independent brute-force reference that checks every grid point against every grid line. Points are unique, sorted and inside the grid. Every point satisfies |d − r| ≤ ½. Inner and outer radii equal the min and max point distance and bracket r within ½. |
| Rasterization: no gaps | **20,000 random circles** (r 0.5–8.5) whose cells lie entirely inside the grid are all 8-connected. A circle centered on the grid is mirror- and diagonal-symmetric. |
| Fit: exact data | 3 points, 40 points, a short arc (0.8 rad), a circle centered at (10⁴, −2·10⁴), and unevenly spaced points: center and radius recovered to 1e-9 (1e-6 to 1e-7 for the harder cases). |
| Fit: inexact data | Grid-quantized points of a known circle: the fit is within 0.15 of the true circle with RMS < 0.5. A noisy arc: the geometric refinement's RMS error is never larger than the algebraic fit's. Kåsa's radius 6.235 is corrected to 6.355; the true radius is 6.4. |
| Fit: degenerate input | 0, 1 and 2 points, and duplicates of only 2 points: *TooFewPoints*. Diagonal, vertical, and duplicated collinear points: *Collinear*. NaN: *NumericalFailure*. A duplicate point alongside 3 distinct points still fits exactly. Nearly collinear grid points (0,0), (10,0), (19,1) give a finite circle with r = 86.15 that passes through the points. |

## 3. GUI tests (real executables, Release build)

A PowerShell harness (not part of the submission) started each program and posted real Win32 mouse and keyboard messages (`WM_LBUTTONDOWN`, `WM_MOUSEMOVE` with `MK_LBUTTON`, `WM_LBUTTONUP`, `WM_KEYDOWN`) to its window. It captured the window with `PrintWindow` and recorded the programs' console output. The screenshots in [screenshots/](screenshots/) are unedited captures from these runs.

### Problem 1 ([console log](screenshots/problem1_console.txt))

| # | Scenario | Observed result | Status |
|---|---|---|---|
| 1 | Start-up | 20 × 20 gray grid, instructions shown (`p1-01`) | PASS |
| 2 | Drag (mock-up geometry), screenshot taken mid-drag | Thick blue circle follows the mouse, no highlights yet, live radius 6.18 (`p1-02-mockup-dragging`) | PASS |
| 3 | Release | 36 blue points, thick blue circle, red inner 5.71 and outer 6.66 circles through the nearest and farthest points. Matches the reference mock-up (`p1-02-mockup`) | PASS |
| 4 | Small circle, r = 1.41 | 8 points, inner 1.35, outer 1.82 (`p1-03`) | PASS |
| 5 | Large circle, r = 12.48, larger than the grid | Clipped cleanly: 14 corner points, no border pile-up (`p1-04`) | PASS |
| 6 | Circle centered near the left edge (x = 0.31) | 15 points, the half outside the grid is clipped (`p1-05`) | PASS |
| 7 | Click without drag (zero radius) | No highlights, message *"Zero radius: drag to define a circle."* (`p1-06`) | PASS |
| 8 | Tiny circle crossing no grid line, r = 0.20 | No highlights, circle drawn, message that no grid point represents it (`p1-07`) | PASS |
| 9 | New circle after a previous result | Grid reset first, only the new 29 points highlighted (`p1-08`) | PASS |
| 10 | Window resized from 520×520 to 884×481 | Grid rescaled and centered, circle and highlights unchanged in grid space (`p1-09`, [log](screenshots/resize_console.txt)) | PASS |
| 11 | Esc | Process exits by itself | PASS |

The circle center is never snapped. For example, the logged center (12.5087, 8.4298) comes from the mouse position as recorded.

### Problem 2 ([console log](screenshots/problem2_console.txt))

| # | Scenario | Observed result | Status |
|---|---|---|---|
| 1 | Start-up | 20 × 20 gray grid (`p2-01`) | PASS |
| 2 | Select 3 points, click the third again (deselect), press G | 2 points, *"Select at least 3 distinct points..."* (`p2-02`) | PASS |
| 3 | C, then 4 points on a diagonal, G | *"The selected points are collinear..."* (`p2-03`) | PASS |
| 4 | C, then 8 grid points on the circle center (9, 9), r = 5, G | center (9.0000, 9.0000), r 5.0000, RMS 0.0000 (`p2-04`) | PASS |
| 5 | Deselect one point after the fit | Circle removed, *"Selection changed: press G to fit again."* (`p2-05`) | PASS |
| 6 | G again (7 points) | Same exact circle (`p2-06`) | PASS |
| 7 | C, then 6 uneven, approximate points, G | center (10.32, 9.22), r 7.00, RMS 0.23, after 7 Levenberg–Marquardt steps (`p2-07`) | PASS |
| 8 | Click outside the grid, then G | Selection unchanged: same 6-point result logged again | PASS |
| 9 | C, then G | Grid all gray, circle removed (`p2-08`). G then reports 0 points, too few | PASS |
| 10 | Esc | Process exits by itself | PASS |

Every click was placed 0.3 grid units off the point center and still selected the intended point, which confirms nearest-point picking.

## 4. Limits of this testing

- **Upper-case G and C** were not sent through the GUI. Posted key messages carry no Shift state, so the harness produced `g` and `c`. Both cases run through the same `std::tolower` call in `FitCanvas::onKeyboard`.
- The GUI tests were automated and checked from screenshots and console output. Interactive use by a person, with a real mouse, should still be tried. During an earlier harness run, real mouse clicks on the desktop got mixed into the posted drags. Those runs were discarded, and the run reported above took place with no physical input.
- The test harness only checks rendering on the test machine's OpenGL driver.

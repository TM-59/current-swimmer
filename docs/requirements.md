# Requirements (current-swimmer)

Requirements derived from the current code, tests and bench output. Each row names where its numbers come from.

## Who, when, and what they enjoy

- Someone who wants to feel how a fluid behaves beats the tail on one screen and sees the difference between stroking and letting go to ride their own wake (free swimming, demonstration).
- The story "Upstream": from a pond being drained, swim up 5 reaches with Silt, an old loach. The rhythm of pushing and resting and
  2 choices (the pipe or the channel; stay by Silt or leave) trade the seconds swum against the time stamina spends in the red.
- No saving, scores, time limits, external network access or audio (`CLAUDE.md`).

## Supported devices and input

| Device | Input |
|---|---|
| PC | `W` / `Space` / `↑` beats the tail, `A` / `D` steer, `P` pauses. The on-screen buttons work too |
| iPhone-like (portrait 375×812, landscape 812×375) | tap the water = swim there (until arriving or 8 s, a rhythm of 0.6 s of strokes and 0.26 s of gliding). Press and hold or drag = swim toward the finger (on release it goes back to the tapped target). Holding the Left / Stroke / Right buttons also swims. While paused, a tap on the water resumes |

Keys, buttons and taps all turn into just two inputs, `turn` and `stroke`; the physics (`src/fluid.c`, `src/swimmer.c`) is the same.

## Acceptance criteria

| Item | Criterion | How to check |
|---|---|---|
| Physics | 900 steps and 2,304 cells match the original C model exactly; the 900 rows of the reference CSV match | `make test` (`test_view`), `make bench` |
| Story order | all 12 seeds go outlet → culvert → eddy → warm → taste → reeds → surge → spring and reach both endings | [order] in `test_story` |
| Story numbers | each `JE_*` effect (table below) is checked numerically | [mech] in `test_story` |
| Gains and costs of choices | both paths win on one outcome (seconds or time in the red) with a sign test p ≤ 0.05 and a mean difference of 5% or more, and seeds where either is no worse on both metrics are under 85%. There is no flat bonus to the clock | [choice] in `test_story`, `narrative-score.py` |
| Bench rows | 8 rows are rebuilt and match the JSON; the keys across the whole run have no duplicates | `story_bench --check` (`make test`); every row with `make story-check` |
| Playability gate (portrait and landscape) | taps alone reach the first goal (leaving the first reach) within 25 s, 0 console errors, visible text 14 CSS px or more, tap targets 44×44 CSS px or more, 0 horizontal overflow, the water canvas covers 50% or more of the screen | an automatic tap check on an iPhone-like screen (an external measurement tool), and the 2 iPhone-like items of `make smoke` |
| Distribution | under 10 MB | `make web` |

## Story numbers (`src/journey.c`)

| Scene | Effect |
|---|---|
| outlet | while Silt is there, stroke cost ×0.60 |
| culvert: pipe | the jet of reach 2 ×1.30 |
| culvert: channel | jet ×0.60, cost ×0.40, and the swimmer stays in a ring at a weir on the way for 18 s (swimming time; the flow does not stop) |
| eddy | stamina filled to 1.5, with a cap of 1.5 until the end of the warm water (reach 4) |
| taste | recovery in reach 4 ×0.12 |
| reeds: stay | full stamina, stays in the ring by Silt for 22 s, recovery in reach 5 ×1.40; the last board comes out on leaving the reeds, jet ×1.30 |
| reeds: leave | does not stay; the board comes out at the midpoint, jet ×1.22 |

Losing 0.2 of the distance gained while being carried counts as "swept back" (not counted while staying in a ring). Each time, jet ×0.85, and also ×0.85 for every 10 s a reach takes.

## Requirement IDs and tests (M61)

The trace in `make check` collects only the CTest testcases (`tests/ctest/CMakeLists.txt`) whose names carry the IDs below.
The links are declared by name and are not a semantic proof that the requirement holds.

### REQ-pool-physics
The pond fluid and the disc swimmer (`src/fluid.c`, `src/swimmer.c`) match the original C model: 900 steps, 2,304 cells, 900 rows of the reference CSV.
Covered by: `test_fluid`, `test_view`.

### REQ-story
The order of the story "Upstream", each `JE_*` effect, the gains and costs of choices and the 8 bench rows match the output of the current code.
Covered by: `test_story`, `story_bench --check`.

### REQ-wake
In the cylinder wake (`src/wake.c`), St at Re 100/150/200 is 0.16..0.22, the mean C_D is 1.3..1.9, and no vortices shed at Re 30.
Covered by: `test_wake`.

### REQ-pipe
In the pipe solver (`src/pipe.c`), the profile on 32 rings is within 2 % of the Hagen–Poiseuille paraboloid and the flow rate matches $\pi G R^4/(8\mu)$ and $(R/R_0)^4$ within 2 % for six radii.
Covered by: `test_pipe`.

### REQ-venturi
In the Venturi tube (`src/venturi.c`), the pressure drop at the throat is within 1 % of ½ρQ²(1/a² − 1) for three throats and two flows, the outlet recovers the inlet pressure within 1e-3 of the drop, and speeding the flow up needs ρQ̇∫dx/A within 1 %.
Covered by: `test_venturi`.

### REQ-stokes
In the creeping-flow solver (`src/stokes.c`), the drag on a sphere is within 1e-3 of 6πμaU for three radii, two viscosities and two directions, the velocity field within 0.002 U of Stokes' solution at 100 points, the drag on each of two equal spheres within 0.5 % of the Stimson–Jeffery series, the coasting distance within 1e-3 of mv/(6πμa), and the net travel of a reciprocal two-sphere stroke within 0.002 of the travel of its opening half at two pairs of speeds.
Covered by: `test_stokes`.

### REQ-benard
In the Rayleigh–Bénard model (`src/benard.c`), the critical Rayleigh number between rigid walls is within 1e-3 of 1707.762 at a wavenumber within 1e-3 of 3.117, between free walls within 1e-4 of 27π⁴/4 with the marginal curve within 1e-3 of (π² + k²)³/k² at five wavenumbers, the growth rate of rolls in the time-stepping model within 2 % of the linear dispersion relation for three Rayleigh and two Prandtl numbers, the time-stepping onset between rigid walls within 5 % of 1707.762, and the Nusselt number 1 within 1e-3 below the onset and above 1.5 at three times the onset.
Covered by: `test_benard`.

### REQ-shear
In the shear-layer model (`src/shear.c`), the fastest-growing wave of the tanh layer from Rayleigh's equation grows at a rate within 1e-3 of 0.1897 U/δ at a wavenumber within 2e-3 of 0.4446/δ, long waves follow the vortex-sheet rate kU within 1 % at kδ = 0.002, waves with kδ ≥ 1 do not grow, the early growth rate in the time-stepping model is within 5 % of Rayleigh's equation at three wavenumbers, and the roll-up saturates and leaves the circulation 2U unchanged within 1e-6.
Covered by: `test_shear`.

### REQ-darcy
In the seepage model (`src/darcy.c`), the flux of a column is k/μ times the pressure gradient within 1e-8 for three pairs of k and μ, layers in a row add their resistances within 1e-8, the seepage under a dam is within 2 % of the elliptic-integral formula for three base widths, and what enters the bed leaves it within 1e-8.
Covered by: `test_darcy`.

### REQ-waves
In the surface-wave model (`src/waves.c`), standing waves at five depths swing with the frequency of ω² = gk tanh(kd) within 1 %, the speeds reach √(gd) and √(g/k) in the limits, long waves lead a splash, nothing overtakes √(gd) by more than 1 % of it, and volume and energy are kept.
Covered by: `test_waves`.

### REQ-potential
In the potential-flow model (`src/potential.c`), the pressures round a circle are within 0.01 of 1 − 4 sin²θ, the drag of a circle and an ellipse is below 1e-10, that of an egg goes to 0 with the size of the panels, and the sources of a circle add up to 0.
Covered by: `test_potential`.

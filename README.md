# current-swimmer

Steer a small underwater creature through a 2D incompressible flow, written in plain C11 (only `libm`).
Every stroke of its tail pushes water backwards, and that wake pushes back on you.

**Theory handbook**: [docs/theory/](docs/theory/README.md) — 35 statements (Navier–Stokes and the Stable Fluids step piece by piece, the walls, numerical diffusion, the pressure projection, the disc's added mass and drag, Newton's third law, the Upstream rules, and the M2 cylinder wake: Reynolds similarity, the staggered-grid step, the penalised obstacle, twin eddies against shedding, the Strouhal number and drag, convergence; Hagen–Poiseuille flow through a pipe, Bernoulli in a Venturi tube, Stokes' drag on a slow sphere and the scallop theorem, the onset of Rayleigh–Bénard convection, the Kelvin–Helmholtz instability of a shear layer, Darcy's law, the dispersion of water waves, and potential flow with d'Alembert's paradox), each with its equation, assumptions, derivation, code, tests and a figure. `make theory-figs` regenerates the figures and the measured values; `make theory-check` checks the coverage table.

## M2: Behind a post — the Kármán vortex street

Water past a fixed cylinder, in a channel 16 D long and 8 D high (`src/wake.c`, a separate solver;
the pool, the swimmer and Upstream are unchanged). The step is the Stable Fluids split on a staggered
grid with MacCormack advection, a pressure solve to $1\times10^{-4}$ U/D and a volume-penalised cylinder;
the force includes the removed momentum and the pressure impulse on the obstacle. Below Re ≈ 47 two eddies stay
attached; above, they leave in turn and the lift swings.

![Re 150 after 100 D/U: the vortex street behind the cylinder](docs/karman.svg)

![Drag and lift on the cylinder at Re 150](docs/karman-forces.svg)

Measured at Re 100–200 on 8 cells per diameter (`make theory-figs`; the CI check runs 6 cells per D):

| Re | St measured | St, Roshko 1954 fit | difference | mean C_D measured | C_D, open water (literature) |
|---|---|---|---|---|---|
| 100 | 0.174 | 0.167 | +4.2 % | 1.543 | about 1.33 |
| 150 | 0.186 | 0.182 | +2.4 % | 1.495 | about 1.33 |
| 200 | 0.194 | 0.190 | +2.2 % | 1.473 | about 1.33 |

Refinement at Re 100: St 0.168 / 0.174 / 0.179 / 0.181 on 6 / 8 / 12 / 16 cells per D; halving the
time step changes St by +1.8 % and C_D by −0.5 %. The original split reads C_D 1.683 instead of 1.543;
in a 32 × 24 D channel it falls to 1.345. The open-water drag value is provisional: the original source
was not accessible. Re 150 and 200 are outside the fit's stated range, 50 < Re < 150
(theory page 5, S26).

```bash
make karman   # docs/karman.svg and docs/karman-forces.svg (about 20 s)
make play     # then open http://localhost:4204/wake.html
```

| Re 150 in the browser (same C code, 6 cells per D) | Re 30: two attached eddies, no swing |
|---|---|
| ![The wake page at Re 150: vorticity, forces and St against the literature band](docs/images/wake-150.jpg) | ![The wake page at Re 30](docs/images/wake-30.jpg) |

## M5: Upstream, a story in five reaches

A second way to play. The pond is being drained: a sluice at the right wall pushes a jet of
water at you, and Copperfin has to follow Silt, an old loach, up five reaches to a cold spring.
Push to make headway, coast to get your breath back, and coasting in the jet loses ground.
Two choices trade swimming time for breath, and change how the journey ends: the pipe is quick
but squeezes the jet; the ditch is easy water but has a weir where you hold inside a ring for 18 s
while the current runs. Staying with Silt is a 22 s hold in the reeds that gives your breath back,
but the last board comes out as you leave; leaving at once meets a weaker board at the halfway mark.
On a phone, tap the water to swim there, or hold and drag to steer.

| Swimming a reach | Silt stops in the reeds | One of the two endings |
|---|---|---|
| ![Reach 1: the stamina bar, Silt and the next mark under a real swim](docs/images/journey.jpg) | ![The reeds scene, shown on its own dark screen with no banner](docs/images/reeds.jpg) | ![The ending after leaving Silt](docs/images/spring.jpg) |

The fluid and the disc model are unchanged. The story only changes game numbers: the
strength of the sluice jet and a stamina budget for strokes (`src/journey.c`, one switch per
effect). `make story` plays about 320 journeys with a human-like swimmer and writes the scene
order, an on/off comparison for every story number, and the per-reach crises to
[`docs/narrative/`](docs/narrative/). `make test` re-runs some of those rows and requires them
to match. Results and limits are in the [validation notes](docs/validation.md).

## M4: the browser view with original artwork

A browser view that shares the C11 physics was added. It draws two pieces of original fish and waterside artwork
and lets you watch the sign of the vorticity, the flow arrows, the speed and Re.
The tail moves during a stroke, and when you let go the fish coasts through its own wake.
Keyboard and simultaneous touches are supported. The origin of the images, the final prompts and the decisions are in the
[art direction](docs/art-direction.md), and the check results in the [validation notes](docs/validation.md).

| Before: capture of the original C SVG output | After: the title screen drawing the artwork |
|---|---|
| ![The original C output. The black circle is the swimmer](docs/images/before.jpg) | ![The real title screen drawing the waterside and fish artwork](docs/images/title.jpg) |

| Watching vorticity and flow | Comparing the picture with the computed disc |
|---|---|
| ![The real screen paused after swimming with real keys](docs/images/swim.jpg) | ![The real screen with vorticity off and Model disc shown](docs/images/model.jpg) |

<img src="docs/images/mobile.jpg" alt="The screen paused after swimming with two fingers in a real 390 px wide browser" width="260">

With Emscripten installed, open the browser view as follows (it is not deployed or published).

```bash
make play
# http://localhost:4204
```

Start with Enter the water on the screen. Watch a swim is a demonstration of fixed controls, Swim upstream is
M5 with the story, and Reset water resets the flow and the position. On a smartphone, tap the water to swim there,
and keep pressing and moving to follow your finger (requirements in [docs/requirements.md](docs/requirements.md), structure in [docs/design.md](docs/design.md)). Vorticity / Flow arrows / Model disc only switch what is shown.
The fish picture is a depiction; the physics stays a disc of diameter 0.06. The rocks and water plants in the background are decoration too.
The colours use a relative scale, and the legend shows the ± values every frame.
There is no saving, no external network access and no audio. A person's first play and real smartphones are unverified.

## The original measurement view

![demo](docs/demo.gif)

![Vorticity wake of the swimmer: red is counter-clockwise, blue is clockwise](docs/wake.svg)

## What it models

| Piece | Model |
|---|---|
| Water | 2D incompressible Navier-Stokes on a 48 x 48 grid, solved with Stam's *Stable Fluids* (diffusion, semi-Lagrangian advection, pressure projection) |
| Body | A disc with drag (linear + quadratic) against the *relative* velocity of the water, and the cylinder's added mass (inertia = 2 x body mass) |
| Tail | A thrust force along the heading; the equal and opposite force is injected into the water as a Gaussian jet behind the body |
| Walls | Free-slip pool walls |

The Reynolds number `Re = U * 2r / nu` of the default swimmer peaks at about 50, the regime where a pair of counter-rotating vortices (a dipole) forms behind each stroke.

## Plots

Generated by `make plots` from a scripted 18 s swim (CSV in [`docs/run.csv`](docs/run.csv)).

| | |
|---|---|
| ![Speed](docs/speed.svg) | ![Peak vorticity](docs/vorticity.svg) |
| ![Reynolds number](docs/reynolds.svg) | ![Kinetic energy of the water](docs/energy.svg) |

## Build and play

```bash
make            # needs only a C compiler and make
./current-swimmer
```

| Key | Action |
|---|---|
| `space` / `w` | beat the tail |
| `a` / `d` | turn left / right |
| `p` | pause |
| `q` | quit |

Other modes: `./current-swimmer --headless [dir]` writes the CSV and SVG charts, `--snapshot` prints one frame of the field, `--gif docs/demo.gif` writes the scripted swim as an animated GIF, and `--pipe` shows Hagen–Poiseuille flow through a pipe (s / w squeeze and widen it; the flow rate falls as the fourth power of the radius, page 6 of the theory handbook), and `--venturi` a Venturi tube (s / w squeeze and widen the throat, f / g change the flow; the throat pressure falls as Bernoulli says, page 7), and `--syrup` a two-sphere swimmer at very low Reynolds number (o / c open and close its rod slowly, O / C quickly, w / s thicken and thin the syrup; whatever the pace it returns to its mark, and a kick carries it almost nowhere, page 8), and `--benard` a layer of fluid between a hot floor and a cold ceiling (w / s heat the floor more and less; rolls appear once the Rayleigh number passes 1708, page 9), and `--billows` two streams sliding past each other (w / s pick a longer or shorter wave, r starts again; the layer between them rolls up into billows, fastest for a wave about 14 half-thicknesses long and not at all for a short one, page 10), and `--seep` the ground under a dam (keys below the picture change the water, the base and a clay wall, page 11), and `--splash` a stone dropped on water of any depth (the long waves run ahead, none faster than the marks at √(gd), page 12), and `--paradox` a cylinder in a fluid without viscosity beside the viscous wake (only the second has a drag, page 13).

`make web` builds the browser version into `dist/`. Put Emscripten's `emcc` on PATH, or
set `EMSDK` to the install location. Neither the C compiler nor Emscripten needs external assets.

## Tests

`make test` checks properties the model has to satisfy:

- still water stays still, and a forced flow ends up divergence-free after projection
- an unforced vortex only loses kinetic energy
- mirrored forcing gives a mirrored flow
- a stroke moves the swimmer along its heading and sends water backwards
- the swimmer cannot leave the pool; the renderer refuses buffers that are too small

More checks:

```bash
make bench        # compare every sample of the original CSV
make web          # build the C model to WASM and check that the whole distribution is under 10MB
npm ci            # dependencies used only by the local browser checks
npx playwright install chromium
make smoke        # real keys, simultaneous touches, pause, reset, missing images, real captures
make check-style  # formatting, lint and type checks (C: clang-format/clang-tidy/-Werror, Python: Ruff/mypy, shell: shfmt/ShellCheck, JS: Biome/tsc)
make fmt          # write the formatting back
```

`make test` also compares the browser bridge with the original C model over 900 steps and all 2,304 cells.
The browser checks do not run in CI; the existing CI only runs the C unit checks on PRs.

### Local-only standard entry points (M61)

```bash
make check        # unit, requirement trace, bench and smoke together
make test-unit    # the same programs as make test + the docs/theory contract check
make test-trace   # only testcases whose names carry [REQ-...] (joined with docs/requirements.md)
make test-perf    # make bench
make test-e2e     # make smoke
```

Each program is registered as one CTest testcase (`tests/ctest/CMakeLists.txt`),
and the common local runner (`tm test`, found through `TM_TEST_CONTEXT`) runs them in a temporary copy of the tracked files only.
Results go to `test-results/<run_id>/<kind>.xml` and `test-results/summary.json`, outside git.
Requirements: `cc`, `cmake`/`ctest`, Python 3.14; smoke also needs `emcc` and Playwright from the npm cache.
The kinds that are not provided, and why, are in `test-inventory.json`.

## Roadmap

See the open issues: vortex shedding behind obstacles, a tail model that swims by body undulation, and a goal-driven game mode.

## License

MIT

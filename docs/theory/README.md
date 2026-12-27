# Theory handbook

Why the program is correct — and where it is deliberately only approximate — from the repository alone: every law, numerical rule and game rule the code relies on, each stated in Markdown **with a figure**, the place in the code that implements it, and the test or measurement that checks it.

- Units: the pond is the unit square (lengths in domain widths), time in seconds, density 1.
- Plotted figures and the numbers quoted in the text are produced by the program's own functions: `make theory-figs` rewrites [figures/](figures/) and [figures/values.md](figures/values.md). Diagrams are Mermaid, written in the pages.
- `make theory-check` fails when a statement has no figure, a link is broken, a referenced function or test no longer exists, or a public function is missing from the tables below.

## Pages

1. [The water: equations, grid, walls and what is measured](01-navier-stokes.md) — incompressible Navier–Stokes and the split step, the grid and free-slip walls, energy / vorticity / circulation, the Reynolds number
2. [The Stable Fluids step, piece by piece](02-stable-fluids.md) — the force blob, implicit diffusion, semi-Lagrangian advection and its numerical diffusion, the pressure projection, energy decay, sampling
3. [The swimmer: a disc in the water, and the path to the screen](03-swimmer.md) — added mass, thrust and drag, Newton's third law, the step and the walls, model to screen
4. [Upstream: the rules of the game layer](04-upstream.md) — the sluice jet, stamina, marks and holds, sweeps and easing, scenes
5. [Behind a post: the Kármán vortex street (M2)](05-wake.md) — Re = UD/ν in a channel, the staggered-grid step with MacCormack advection and an exact projection, the penalised cylinder and its force, steady twin eddies against shedding, the Strouhal number and drag, grid / time-step / blockage studies
6. [Through a pipe: Hagen–Poiseuille flow](06-pipe.md) — the parabolic profile of steady laminar pipe flow and the flow rate that falls with the fourth power of the radius
7. [Through a narrowing: Bernoulli and the Venturi tube](07-venturi.md) — the quasi-one-dimensional momentum equation along a tube, the pressure drop at the throat, recovery downstream, the push needed to speed the flow up
8. [In syrup: Stokes drag and the scallop theorem](08-stokes.md) — creeping flow around a sphere from point forces inside it, the drag 6πμaU and the velocity field, two spheres shielding each other, coasting that stops at once, and a reciprocal stroke that goes nowhere
9. [Heated from below: Rayleigh–Bénard convection](09-benard.md) — the critical Rayleigh number of a layer between rigid or free walls from a banded eigenvalue problem, the marginal curve, the growth rate of rolls in a two-dimensional Boussinesq model, and the heat they carry
10. [Two streams: the Kelvin–Helmholtz instability](10-shear.md) — the vortex-sheet growth rate kU and why it cannot be the whole story, Rayleigh's stability equation for the tanh layer, its fastest wave, and the early growth and roll-up in a two-dimensional vorticity model
11. [Darcy's law: water seeping through a porous bed](11-darcy.md) — slow flow through sand in proportion to the pressure gradient, layers in a row, and the seepage under a dam
12. [Water waves: long ones outrun short ones](12-water-waves.md) — the frequency of a wave on water of any depth, deep and shallow limits, and why a splash draws itself out into a train
13. [Potential flow and d'Alembert's paradox: a cylinder without drag](13-potential-flow.md) — the perfect fluid round a cylinder, its pressure, and why it feels no drag while the wake of page 5 does

## How the pieces depend on each other

```mermaid
flowchart TD
    S01["S01 Navier–Stokes, split step"] --> S05["S05 force blob"]
    S01 --> S06["S06 implicit diffusion"]
    S01 --> S07["S07 semi-Lagrangian advection"]
    S01 --> S08["S08 projection"]
    S02["S02 grid, ghost cells, walls"] --> S06
    S02 --> S07
    S02 --> S08
    S03["S03 energy, vorticity, circulation"] --> S09["S09 energy only falls"]
    S06 --> S09
    S07 --> S09
    S08 --> S09
    S07 --> S04["S04 Reynolds number"]
    S07 --> S10["S10 bilinear sampling"]
    S11["S11 disc, added mass"] --> S12["S12 thrust, drag, terminal speed"]
    S10 --> S12
    S05 --> S13["S13 third law"]
    S12 --> S13
    S12 --> S14["S14 step order, walls"]
    S13 --> S14
    S14 --> S15["S15 model to screen"]
    S03 --> S15
    S05 --> S16["S16 sluice jet"]
    S08 --> S16
    S12 --> S17["S17 stamina"]
    S14 --> S18["S18 marks, gate, holds"]
    S16 --> S19["S19 sweeps, easing"]
    S18 --> S19
    S17 --> S20["S20 scenes and effects"]
    S18 --> S20
    S19 --> S20
    S01 --> S21["S21 Re = UD/ν in a channel"]
    S04 --> S21
    S07 --> S22["S22 MAC step, MacCormack, exact projection"]
    S08 --> S22
    S21 --> S22
    S13 --> S23["S23 penalised cylinder, force"]
    S22 --> S23
    S23 --> S24["S24 twin eddies vs shedding"]
    S23 --> S25["S25 Strouhal number, drag"]
    S24 --> S25
    S25 --> S26["S26 grid, step, blockage"]
    S22 --> S26
    S01 --> S27["S27 Hagen–Poiseuille pipe flow"]
    S01 --> S28["S28 Bernoulli, Venturi tube"]
    S01 --> S29["S29 Stokes' law"]
    S29 --> S30["S30 scallop theorem"]
    S01 --> S31["S31 Rayleigh–Bénard onset"]
    S01 --> S32["S32 Kelvin–Helmholtz instability"]
    S27 --> S33["S33 Darcy law"]
    S01 --> S34["S34 water waves"]
    S28 --> S35["S35 potential flow, no drag"]
```

## Coverage: statement → page → figure → code → test

| ID | Statement | Page | Figure | Code | Test |
|---|---|---|---|---|---|
| S01 | Incompressible Navier–Stokes; the split step | [1](01-navier-stokes.md) | mermaid | `src/fluid.c#fluid_step`, `src/fluid.c#fluid_init`, `src/fluid.c#fluid_free` | `tests/test_fluid.c#test_still_water_stays_still`, `tests/test_fluid.c#test_symmetry_of_mirrored_forcing` |
| S02 | Grid, ghost cells, free-slip walls | [1](01-navier-stokes.md) | `figures/walls.svg` | `src/fluid.c#set_bnd` | `tests/theory_figs.c#wall-normal` |
| S03 | Energy, vorticity, circulation, divergence | [1](01-navier-stokes.md) | `figures/vorticity.svg` | `src/fluid.c#fluid_kinetic_energy`, `src/fluid.c#fluid_vorticity_at`, `src/fluid.c#fluid_max_abs_vorticity`, `src/fluid.c#fluid_total_circulation`, `src/fluid.c#fluid_max_divergence` | `tests/theory_figs.c#circulation-cell` |
| S04 | Reynolds number $UL/\nu$ | [1](01-navier-stokes.md) | `figures/reynolds.svg` | `src/fluid.c#reynolds_number` | `tests/test_fluid.c#test_reynolds_number` |
| S05 | Force as a Gaussian blob | [2](02-stable-fluids.md) | `figures/force.svg` | `src/fluid.c#fluid_add_force`, `src/swimmer.c#push_fluid` | `tests/theory_figs.c#force-impulse` |
| S06 | Implicit diffusion, stable for any step | [2](02-stable-fluids.md) | `figures/diffusion.svg` | `src/fluid.c#diffuse`, `src/fluid.c#lin_solve` | `tests/theory_figs.c#diffusion-decay` |
| S07 | Semi-Lagrangian advection; numerical diffusion | [2](02-stable-fluids.md) | `figures/advection.svg`, mermaid | `src/fluid.c#advect` | `tests/test_fluid.c#test_unforced_flow_only_loses_energy`, `tests/theory_figs.c#advection-nu-48` |
| S08 | Pressure projection, 24 Gauss–Seidel sweeps | [2](02-stable-fluids.md) | `figures/projection.svg` | `src/fluid.c#project` | `tests/test_fluid.c#test_projection_keeps_flow_divergence_free` |
| S09 | Unforced energy only falls | [2](02-stable-fluids.md) | `figures/energy.svg` | `src/fluid.c#fluid_kinetic_energy` | `tests/test_fluid.c#test_unforced_flow_only_loses_energy` |
| S10 | Bilinear sampling | [2](02-stable-fluids.md) | `figures/sample.svg` | `src/fluid.c#fluid_sample` | `tests/theory_figs.c#sample-linear` |
| S11 | The disc and its added mass | [3](03-swimmer.md) | `figures/swimmer-speed.svg` | `src/swimmer.c#swimmer_init`, `src/swimmer.c#swimmer_speed` | `tests/theory_figs.c#first-step-speed` |
| S12 | Thrust, drag, terminal speed | [3](03-swimmer.md) | `figures/drag.svg` | `src/swimmer.c#swimmer_step` | `tests/test_fluid.c#test_stroke_pushes_swimmer_forward_and_water_backward` |
| S13 | Newton's third law: reactions into the water | [3](03-swimmer.md) | mermaid | `src/swimmer.c#push_fluid` | `tests/theory_figs.c#third-law` |
| S14 | Heading, step order, pool walls | [3](03-swimmer.md) | mermaid | `src/swimmer.c#swimmer_step` | `tests/test_fluid.c#test_swimmer_stays_inside_the_pool` |
| S15 | From the model to the screen | [3](03-swimmer.md) | mermaid | `src/view.c#view_init`, `src/view.c#view_step`, `src/view.c#view_state`, `src/view.c#view_field`, `src/render.c#render_rows`, `src/render.c#render_frame`, `src/render.c#render_field_svg` | `tests/test_view.c#view_init`, `tests/test_fluid.c#test_render_draws_every_cell` |
| S16 | The sluice jet and its spin-up | [4](04-upstream.md) | `figures/jet.svg` | `src/journey.c#spin_up`, `src/journey.c#start_reach` | `tests/test_story.c#[mech] route` |
| S17 | Stamina and being winded | [4](04-upstream.md) | `figures/stamina.svg` | `src/journey.c#drain_rate`, `src/journey.c#regen_rate`, `src/journey.c#journey_step` | `tests/test_story.c#[mech] pace` |
| S18 | Marks, the gate, holds | [4](04-upstream.md) | mermaid | `src/journey.c#set_marks`, `src/journey.c#journey_hold_need`, `src/journey.c#journey_hold_radius` | `tests/test_story.c#[mech] route` |
| S19 | Sweeps and the easing jet | [4](04-upstream.md) | `figures/easing.svg` | `src/journey.c#SWEEP_LOSS`, `src/journey.c#EASE_FLOW` | `tests/theory_figs.c#sweep-count` |
| S20 | Scenes, choices, effects, endings | [4](04-upstream.md) | mermaid | `src/journey.c#journey_init`, `src/journey.c#journey_free`, `src/journey.c#journey_answer`, `src/journey.c#journey_options`, `src/journey.c#journey_heavy`, `src/journey.c#journey_ending` | `tests/test_story.c#[order]`, `tests/test_story.c#[quiet] reeds` |
| S21 | Re = UD/ν; the channel and its boundaries | [5](05-wake.md) | `figures/wake-street.svg` | `src/wake.c#wake_init`, `src/wake.c#wake_init_channel`, `src/wake.c#wake_free`, `src/wake.c#bc_u`, `src/wake.c#bc_v` | `tests/test_wake.c#test_projection_and_mass`, `tests/theory_figs.c#wake-mass` |
| S22 | Staggered grid, MacCormack advection, exact projection | [5](05-wake.md) | `figures/wake-advection.svg`, mermaid | `src/wake.c#wake_step`, `src/wake.c#wake_dt`, `src/wake.c#advect`, `src/wake.c#project`, `src/wake.c#wake_max_divergence`, `src/wake.c#wake_sample` | `tests/test_wake.c#test_projection_and_mass`, `tests/theory_figs.c#wake-div`, `tests/theory_figs.c#wake-first-order-st` |
| S23 | The penalised cylinder; force and pressure impulse | [5](05-wake.md) | `figures/wake-forces.svg` | `src/wake.c#penalize`, `src/wake.c#wake_drag_coefficient`, `src/wake.c#wake_lift_coefficient`, `src/wake.c#wake_control_volume_drag` | `tests/test_wake.c#test_shedding`, `tests/theory_figs.c#wake-cd-100` |
| S24 | Steady twin eddies below Re ≈ 47, shedding above | [5](05-wake.md) | `figures/wake-steady.svg`, `figures/wake-regimes.svg` | `src/wake.c#wake_recirculation_length`, `src/wake.c#wake_vorticity_at`, `src/render.c#render_wake_svg` | `tests/test_wake.c#test_steady_twin_vortex`, `tests/theory_figs.c#wake-clamp-40` |
| S25 | Strouhal number St = fD/U; mean drag | [5](05-wake.md) | `figures/wake-strouhal.svg`, `figures/wake-drag.svg` | `src/wake.c#wake_stats`, `src/wake.c#strouhal_number`, `src/wake.c#wake_run` | `tests/test_wake.c#test_stats_on_a_sine`, `tests/test_wake.c#test_shedding`, `tests/theory_figs.c#wake-st-150` |
| S26 | Grid, time step and blockage studies | [5](05-wake.md) | `figures/wake-convergence.svg`, `figures/wake-blockage.svg`, `figures/wake-domain.svg` | `src/wake.c#wake_init_channel`, `src/wake.c#wake_init_setup`, `src/wake.c#wake_dt` | `tests/test_wake.c#test_sharp_wall`, `tests/theory_figs.c#wake-st-n16`, `tests/theory_figs.c#wake-st-dt2`, `tests/theory_figs.c#wake-st-h24` |
| S27 | Hagen–Poiseuille: parabolic profile, Q ∝ R⁴ | [6](06-pipe.md) | `figures/pipe-profile.svg`, `figures/pipe-flow.svg` | `src/pipe.c#pipe_solve`, `src/pipe.c#pipe_flow_rate` | `tests/test_pipe.c#test_parabolic_profile`, `tests/test_pipe.c#test_flow_rate_fourth_power`, `tests/theory_figs.c#pipe-profile` |
| S28 | Bernoulli in a Venturi tube: $p_1 - p_2 = \tfrac12\rho(u_2^2 - u_1^2)$ | [7](07-venturi.md) | `figures/venturi-pressure.svg`, `figures/venturi-drop.svg` | `src/venturi.c#venturi_area`, `src/venturi.c#venturi_pressure` | `tests/test_venturi.c#test_throat_drop_follows_bernoulli`, `tests/test_venturi.c#test_pressure_recovers_downstream`, `tests/test_venturi.c#test_acceleration_needs_extra_push`, `tests/theory_figs.c#venturi-drop-0.5` |
| S29 | Stokes' law: drag $6\pi\mu aU$ on a slow sphere, its velocity field, two spheres, coasting | [8](08-stokes.md) | `figures/stokes-convergence.svg`, `figures/stokes-field.svg`, `figures/stokes-pair.svg` | `src/stokes.c#stokes_solve`, `src/stokes.c#stokes_drag`, `src/stokes.c#stokes_velocity`, `src/stokes.c#stokes_coast` | `tests/test_stokes.c#test_drag_follows_stokes_law`, `tests/test_stokes.c#test_velocity_field_matches_stokes_solution`, `tests/test_stokes.c#test_two_spheres_shield_each_other`, `tests/test_stokes.c#test_coasting_stops_within_a_hair`, `tests/test_stokes.c#test_rejects_bad_input`, `tests/theory_figs.c#stokes-drag` |
| S30 | Scallop theorem: a reciprocal stroke gives no net travel | [8](08-stokes.md) | `figures/scallop-stroke.svg` | `src/stokes.c#stokes_swimmer_rate`, `src/stokes.c#stokes_stroke` | `tests/test_stokes.c#test_reciprocal_stroke_goes_nowhere`, `tests/theory_figs.c#scallop-net` |
| S31 | Rayleigh–Bénard: rolls appear at $Ra_c$ (1707.762 rigid, $27\pi^4/4$ free) | [9](09-benard.md) | `figures/benard-marginal.svg`, `figures/benard-growth.svg`, `figures/benard-nusselt.svg` | `src/benard.c#benard_marginal`, `src/benard.c#benard_onset`, `src/benard.c#benard_init`, `src/benard.c#benard_seed`, `src/benard.c#benard_dt`, `src/benard.c#benard_step`, `src/benard.c#benard_mode`, `src/benard.c#benard_nusselt` | `tests/test_benard.c#test_rigid_walls_onset_at_1708`, `tests/test_benard.c#test_free_walls_follow_the_exact_curve`, `tests/test_benard.c#test_rolls_grow_at_the_linear_rate`, `tests/test_benard.c#test_rolls_appear_past_1708_between_rigid_walls`, `tests/test_benard.c#test_convection_carries_extra_heat`, `tests/test_benard.c#test_rejects_bad_input`, `tests/theory_figs.c#benard-rigid-ra` |
| S32 | Kelvin–Helmholtz: a shear layer amplifies long waves, fastest at $0.1897\,U/\delta$ | [10](10-shear.md) | `figures/shear-growth.svg`, `figures/shear-sheet.svg`, `figures/shear-energy.svg` | `src/shear.c#shear_rayleigh`, `src/shear.c#shear_fastest`, `src/shear.c#shear_init`, `src/shear.c#shear_seed`, `src/shear.c#shear_dt`, `src/shear.c#shear_step`, `src/shear.c#shear_wave_energy`, `src/shear.c#shear_circulation` | `tests/test_shear.c#test_rayleigh_peak_matches_michalke`, `tests/test_shear.c#test_long_waves_follow_the_vortex_sheet`, `tests/test_shear.c#test_short_waves_do_not_grow`, `tests/test_shear.c#test_early_growth_matches_linear_theory`, `tests/test_shear.c#test_layer_rolls_up`, `tests/test_shear.c#test_rejects_bad_input`, `tests/theory_figs.c#shear-peak-rate` |
| S33 | Darcy: $\mathbf q=-(k/\mu)\nabla p$, and the seepage under a dam $k\Delta p/\mu\cdot K(m')/2K(m)$ | [11](11-darcy.md) | `figures/darcy-flux.svg`, `figures/darcy-dam.svg` | `src/darcy.c#darcy_init`, `src/darcy.c#darcy_solve`, `src/darcy.c#darcy_flow`, `src/darcy.c#darcy_dam_formula` | `tests/test_darcy.c#test_flux_is_linear`, `tests/test_darcy.c#test_layers`, `tests/test_darcy.c#test_dam`, `tests/test_darcy.c#test_balance` |
| S34 | Water waves: $\omega^2=gk\tanh(kd)$ | [12](12-water-waves.md) | `figures/waves-speed.svg`, `figures/waves-splash.svg` | `src/waves.c#waves_init`, `src/waves.c#waves_step`, `src/waves.c#waves_energy`, `src/waves.c#waves_mode`, `src/waves.c#waves_speed` | `tests/test_waves.c#test_phase_speed`, `tests/test_waves.c#test_limits`, `tests/test_waves.c#test_long_waves_lead`, `tests/test_waves.c#test_nothing_overtakes`, `tests/test_waves.c#test_conservation` |
| S35 | Potential flow: $C_p=1-4\sin^2\theta$ and no drag (d'Alembert) | [13](13-potential-flow.md) | `figures/potential-pressure.svg`, `figures/potential-drag.svg` | `src/potential.c#potential_solve`, `src/potential.c#potential_velocity`, `src/potential.c#potential_angle`, `src/potential.c#potential_drag` | `tests/test_potential.c#test_pressure`, `tests/test_potential.c#test_no_drag`, `tests/test_potential.c#test_field`, `tests/test_potential.c#test_tight_surface` |

Tests named `tests/theory_figs.c#…` are measurements recorded in [figures/values.md](figures/values.md) by `make theory-figs`, not assertions of `make test`. S02, S03, S05, S06, S10, S11, S13 and S19 are covered only that way; turning them into assertions is a follow-up.

What the measurements made visible (none of it is changed here):

- **Numerical viscosity.** On the game's 48 × 48 grid the advection step alone damps a flow of speed 0.3 like a viscosity of 0.0018, 4.4 times the 0.0004 that is set (S07). The Reynolds number on screen is computed from the set value (S04).
- **The pressure solve is a fixed budget.** After a step, the leftover divergence is about 5 % of the largest vorticity on the game's grid; on a 96 × 96 grid the same 24 sweeps leave 43 % (S08). A net push on the water takes about a second to drain into the walls instead of vanishing at once.
- **The walls are free-slip** (S02), so no vorticity is shed from them.
- **The disc is not an obstacle** (S13): the water feels its reaction forces, not its shape. Page 5 (M2) adds a separate solver in which a fixed cylinder is.
- **The cylinder's drag depends on the projection and domain** (S26). At Re 100 the revised default-channel value is 1.543; the larger domain gives 1.345. The literature drag values are provisional until checked against the originals.

## Public functions that state no law

| Function | What it is |
|---|---|
| `src/svg.c#svg_plot` | writes the line charts of this handbook and of `make plots` |
| `src/gif.c#gif_open`, `src/gif.c#gif_frame`, `src/gif.c#gif_close`, `src/gif.c#gif_text_size`, `src/gif.c#gif_draw_text` | GIF89a/LZW encoder for the demo animation |

## Reading the source against this table

Functions reviewed for this handbook: every declaration in `src/fluid.h`, `src/swimmer.h`, `src/journey.h`, `src/view.h`, `src/render.h`, `src/svg.h`, `src/gif.h`, `src/wake.h`, `src/pipe.h`, `src/venturi.h`, `src/stokes.h`, `src/benard.h`, `src/shear.h`, `src/darcy.h`, `src/waves.h` and `src/potential.h`; the static helpers `bc_u`, `bc_v`, `interp`, `trace`, `advect`, `diffuse`, `penalize`, `project`, `solid` in `src/wake.c`; the `wv_*` wrappers of `src/wake_web.c`, which only forward to the `wake_*` functions; the static helpers `set_bnd`, `lin_solve`, `diffuse`, `advect`, `project` in `src/fluid.c`, `push_fluid` in `src/swimmer.c`, and `on`, `at_weir`, `in_reeds`, `open_scene`, `raise_banner`, `set_marks`, `drain_rate`, `regen_rate`, `sluice`, `spin_up`, `start_reach`, `clear_reach` in `src/journey.c`; `scripted`, `run_headless`, `print_pipe`, `run_pipe`, `print_venturi` and `run_venturi` in `src/main.c` (the pipe and Venturi views only call the `pipe_*` and `venturi_*` functions); the static helpers `bump` and `gradient` in `src/venturi.c`; the static helpers `band_factor`, `band_solve`, `lowest`, `poisson`, `wall_vorticity`, `jacobian` and `rates` in `src/benard.c`, and `benard_run`, `print_benard` and `run_benard` in `src/main.c` (the convection view only calls the `benard_*` functions); the static helpers `slope`, `mismatch`, `poisson`, `height_of`, `jacobian` and `rate` in `src/shear.c`, and `billows_start`, `billows_run`, `print_billows` and `run_billows` in `src/main.c` (the shear-layer view only calls the `shear_*` functions); the static helpers of `src/darcy.c`, `src/waves.c` and `src/potential.c`, and `run_seep`, `run_splash` and `run_paradox` in `src/main.c` (each view only calls the functions of its module, the paradox view also `wake_*`); the wrappers of `src/journey_web.c`, which only forward to the `journey_*` functions. The bench's pilot (`tests/story_policy.h`) is test code, not a rule of the game.

The simulation and the game are unchanged by this handbook: it adds `tests/theory_figs.c`, `scripts/theory_check.py`, two Makefile targets and these pages. Page 5 documents the wake solver added in M2; `make theory-figs` runs its sixteen studies in parallel processes (about 6 minutes on a loaded 28-core machine, most of it the 16-cells-per-D run).

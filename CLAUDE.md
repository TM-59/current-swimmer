# current-swimmer

- C11 + libm is the physics source of truth: `src/fluid.c` and `src/swimmer.c` (the pool), `src/wake.c` (M2 cylinder wake), `src/pipe.c` (Hagen–Poiseuille pipe flow, `--pipe`), `src/venturi.c` (Bernoulli in a Venturi tube, `--venturi`), `src/stokes.c` (Stokes drag and the scallop theorem in three dimensions, `--syrup`), `src/benard.c` (Rayleigh–Bénard convection: the critical Rayleigh number and a two-dimensional Boussinesq layer, `--benard`), `src/shear.c` (Kelvin–Helmholtz instability of a tanh shear layer: Rayleigh's equation and a two-dimensional vorticity model, `--billows`), `src/darcy.c` (seepage through a porous bed, `--seep`), `src/waves.c` (linear waves on water of any depth, `--splash`), `src/potential.c` (potential flow by source panels and d'Alembert's paradox, `--paradox`).
- Keep native terminal, headless CSV/SVG, and GIF modes working. The optional browser
  view compiles the same C physics with Emscripten; do not reimplement it in JavaScript.
- `make test`, `make bench`, `make web`, `make smoke` are the local checks.
  Browser automation stays local. CI runs `docker build .` (native C tests in the
  Dockerfile's Debian 13 toolchain) on pull requests only.
- Without a host compiler, run checks as
  `docker run --rm --user $(id -u):$(id -g) -v $PWD:/src -w /src <debian13+build-essential image> make test`.
- The theory handbook is `docs/theory/`. `make theory-figs` regenerates its figures and
  `figures/values.md` from `tests/theory_figs.c`; `make theory-check` fails on a statement
  without a figure, a broken link, a vanished function/test/value, or a public function
  missing from the tables. Add the page section, figure and table row in the same PR as a
  new law or rule. The README's "35 statements" must match the table.
- No persistence or external network services. Do not add saving as part of art work.
- Style: `make fmt` / `make check-style` (clang-format, clang-tidy, -Werror; Ruff, mypy strict; shfmt, ShellCheck; Biome, tsc --checkJs; versions in uv.lock and package-lock.json). No suppression comments or excludes; `TIDY_EXTRA="-isystem <dir>"` where the C library headers are elsewhere.
  Outside Biome (generated, not hand-written): `docs/narrative/{play-order,ablation,tension}.json` (`make story`) and `docs/theory/figures/values.md` (`make theory-figs`). Ruff leaves out only one rule of each pair the tool declares incompatible (pyproject.toml names the other).
- Artwork must not imply that the disc collision/drag model has become a fish-body
  simulation. Label the physical diameter and use domain units for measurements.

## Cylinder wake (M2)

- `src/wake.c` is a separate channel solver (staggered grid, MacCormack advection, pressure SOR to
  1e-4, volume-penalised cylinder). It does not touch `fluid.c`, the pool, the swimmer or Upstream.
- `make test` runs `tests/test_wake.c` on 6 cells per diameter for 60 D/U (about 15 s): St in
  0.16..0.22 at Re 100/150/200, mean C_D in 1.3..1.9, no shedding at Re 30. Finer grids, the time
  step and blockage studies belong to `make theory-figs` (page 5 of the handbook), not to CI.
- The solid-aware projection and domain size affect drag; the current default-channel C_D band is
  1.42..1.66. Literature drag values are provisional (see docs/theory/05-wake.md, S26).
- `make karman` writes `docs/karman.svg` and `docs/karman-forces.svg`; the browser page is
  `web/wake.html` (`src/wake_web.c`, 6 cells per D).

## Story layer: Upstream (M5)

- `src/journey.c` is a game layer over the unchanged fluid and disc model. Story beats open
  at fixed progress points and change only the sluice jet strength and the stamina budget,
  each behind one `JE_*` bit so the bench can remove it. Scene words live in `web/story.js`
  (Japanese: `story.*` in `web/i18n.js`).
- `make story` rewrites `docs/narrative/{play-order,ablation,tension}.json` (about 320 journeys,
  `STORY_JOBS` processes; CPU heavy). Never edit those files by hand.
  `make test` re-runs 8 rows and requires them verbatim; `make story-check` compares all rows.
  Generate them with the Debian 13 toolchain so the bytes match CI.
- Bench seeds are stirred with `sub_seed` (splitmix64) per row and run; `story_bench --check`
  fails on any duplicate key. Do not derive seeds by XOR or sums.
- Heavy scenes (Silt stops in the reeds, the last board comes out) and the ending show no
  cleared banner. `beats.json` emotion values are self-scored until an independent review.
- Story playback controls (#26): no story scene runs on its own clock (scenes wait for a press; banners, demonstrations and timers are the game's own clock). A pull request that adds a timed story scene adds skip, 2x fast-forward, 0.5x slow, pause and resume in the same pull request.

## Music (M63, #33)

- The browser view plays BGM: `web/bgm.js` picks the track from the screen (`cue()`), ballad base `pond`, `upstream` while swimming a reach (pulse), `story` under a scene (0.7x, heavy scenes and pause 0.4x), `spring` for the ending. All instrumental. The terminal, CSV/SVG, GIF and `wake.html` stay silent.
- Tracks are original ACE-Step 1.5 (MIT) renders, generated from `docs/bgm/plan.json` and gated by `scripts/bgm_bake.py` without loosening the gates (`docs/bgm.md`). No third-party audio. Nothing is fetched before the first press.
- Mute (♪, 44 px, and `M`) also cuts the master output, so a track fading out in a crossfade is silenced. `node scripts/bgm-smoke.mjs` (local only) checks it.

## How to play

- How to play is in the header and above the pool. `web/help.js` draws the page: it is a copy of the shared file, so do not edit it. The words and pictures are in `web/help_text.js` (Japanese and English). The water waits while the page is open.
- `make help-check` compares the page's numbers and button names with `src/journey.c` and `web/i18n.js`. When a control, a rule or a label changes, change the page in the same PR.
- The dialog "Step-by-step cards" (`#howto`) lists the onboarding cards and also opens from the bottom of the page.

## Screen words in English and Japanese (#36, #68)

- `web/i18n.js` holds the en/ja tables; `t(key)` falls back to English, then to the key. The language comes from `?lang=`, then the browser, and the 44 px header button switches it for the tab only (no storage). `docs/i18n.md` lists where every screen's words are and which child of #36 moves them. New words go through `t()` with both languages filled.

## Achievement on screen (#36 A)

- `docs/celebration.md` lists the moments and the child that shows each. Only Upstream reach marks reported by C are celebrated (canvas layer, journey clock, no random numbers); heavy scenes, the ending, free swimming and the wake page show none.
- One page carries one voice (#130). `web/voices.js` cuts the lines into pages (`say`, `narrate`, `system`, `result`) and `web/story-view.js` draws them.
  Write a speaker as the first item of the line, never inside the words, and keep speech out of narration: `make voices-check` fails on both.
  `make voices-smoke` (local) reads every page on a desktop and on a phone held both ways; add a new scene to its list.

## Original artwork exception (M4)

`assets/hero-fish.png` and `assets/pond.jpg` are original artwork made with Codex's
built-in image_gen under subscription authentication. They are used directly in
the browser renderer. No existing characters, third-party images, audio, fonts,
model API keys, or paid generation services are permitted. Keep prompts, adoption
decisions, provenance, and visual limitations in `docs/art-direction.md`. Keep the
whole browser distribution below 10 MB. Inspect every generated image and every
README screenshot. Failed image loads must leave a readable physics view.

The scene pictures and portraits of Upstream (`assets/scene-*.jpg`, `assets/face-*.jpg`, #130) are original too, made with an open
model on our own session. They load when their scene opens, never at the start, and the scene reads on without them.

## Branches

- Work branch → pull request into `dev` (development and checks) → production only through a pull request from `dev` into `main` (merge commit). `main` is protected: pull request required, no force push, no deletion. Do not push to `main` directly.

# M5 validation record: Upstream (the story layer)

2026-11-02 JST. Issue #7, branch `m5/scenario-depth`.

## Implementation and decisions

`src/journey.c` was added on top of the fluid (`fluid.c`) and the disc (`swimmer.c`). The physics equations and constants are unchanged.
The story moves only the strength of the sluice jet at the right wall and the stamina budget spent on strokes, and each effect
can be removed with one `JE_*` bit. Scenes open at "the start of a reach, passing a reach, the midpoint of the last reach";
no condition that splits the order by play style, such as the number of deaths, is used. The lines are in `web/story.js`.

| Scene | Numbers |
|---|---|
| outlet (Silt keeps the rhythm) | stroke cost ×0.60 (while Silt is there) |
| culvert (pipe or channel) | pipe: jet ×1.30 / channel: cost ×0.70, wait 45 s at the weir |
| eddy (the eddy behind a stone) | stamina filled to 1.25 (next reach) |
| taste (greenhouse runoff) | recovery ×0.32 (reach 4) |
| reeds (Silt stops in the reeds) | no Silt afterwards. Stay: wait 45 s, full stamina, recovery ×1.40 / Leave: no wait |
| surge (the last board) | jet ×1.30 from the midpoint (×1.15 on the leaving path) |

Losing 0.2 of the distance gained while being carried counts as "swept back" (a failure). The position is not reset, and each time the jet ×0.85
(the pond is emptying). Every 10 s a reach takes also gives ×0.85, so there is no dead end.

## Automatic checks

| Command or path | Measured |
|---|---|
| `make test` (a container with Debian 13 gcc 14 / glibc 2.41) | 8 fluid groups, GIF and the view matching over 900 steps, plus `test_story` [order] 12 seeds, [mech] 7, [quiet] 2, and the 8 rows of `story_bench --check` matching the JSON with 160 keys across the whole run and no duplicates. 29 s |
| `make story` (12 processes) | 320 runs, 2 min 22 s. `make story-check` rebuilds every row and matches byte for byte |
| `make bench` | the existing 18 s path of 900 samples matches the reference CSV (top speed 0.34419, Re 51.63) |
| `make smoke` | 14 items in Chromium. Upstream to the end with real keys (the 8 scenes in the designed order, no banner on the 2 heavy scenes and the ending, restart from the ending); at 390 px scene text 14 px or more, buttons 44 px or more, 0 horizontal overflow. 0 page errors, 0 external requests |
| Tampered JSON | `story_bench --check` exits with code 1 on one mismatching row |

## Story effects (`docs/narrative/ablation.json`, 20 seeds, default = pipe, leave)

| Arm | Clock seconds (mean) | Seconds in the red (mean) |
|---|---|---|
| With the story numbers | 66.1 | 8.74 |
| All removed | 87.5 | 14.15 |
| Only outlet removed | 116.5 | 17.73 |
| Only eddy removed | 76.8 | 11.65 |
| Only taste removed | 56.3 | 7.47 |
| Only the reeds parting removed | 46.6 | 5.58 |
| Only surge removed | 62.1 | 8.19 |
| Channel (instead of pipe) | 98.7 | 7.49 |
| Stay (instead of leave) | 102.8 | 6.66 |

For both choices, one option gains on the clock and the other on time in the red (sign tests confirmed by the scorer).

## Tension curve (`docs/narrative/tension.json`, 16 seeds × 8 runs = 128 runs)

Runs with a crisis (stamina under 12% or swept back) per reach: 0.00 / 0.85 / 0.00 / 0.70 / 0.92.
Every run finished; 3/128 runs were never swept back, and runs were swept back 5.16 times on average.

## 2026-11-02 addendum: #11 playability gate and #12 cost of choices

- #12: the 45 s of the channel weir and of "stay" were a flat addition to the clock and had no effect on play. The addition was removed, and
  the weir (the second mark of the channel) and the reeds (the first mark of reach 5 on the staying path) became "rings". The needed seconds (weir 18 s, reeds 22 s)
  advance only while inside a radius of 0.14, and neither the flow nor the clock stops. On the staying path the last board comes out the moment the swimmer leaves the reeds
  (jet ×1.30); on the leaving path at the midpoint, ×1.22. The channel is jet ×0.60 and cost ×0.40, the pipe ×1.30.
  At the same time, the automatic swimmer's wobble and rhythm were given separate seeds per reach (so a choice does not change all later reaches by chance;
  part of the differences seen for eddy and taste in the earlier comparison was this chance). The eddy reserve of 1.5 lasts until the end of the warm water,
  recovery in the warm water is ×0.12, and the board on the leaving path is ×1.22.
- [choice] in `test_story` enforces from ablation.json that both paths win on one of seconds and time in the red (sign test p ≤ 0.05,
  mean difference of 5% or more), and that seeds where either is no worse on both metrics are under 85%.

| Arm (mean of 20 seeds) | Seconds | Seconds in the red |
|---|---|---|
| With the story numbers (pipe, leave) | 67.3 | 8.89 |
| All removed | 95.2 | 15.41 |
| Only outlet / eddy / taste / reeds / surge removed | 106.1 / 85.6 / 58.5 / 45.7 / 61.5 | 17.56 / 13.81 / 7.78 / 5.74 / 7.94 |
| Channel (instead of pipe) | 76.6 | 5.80 |
| Stay (instead of leave) | 75.5 | 5.99 |

The pipe is faster on 16/20 seeds and the channel has less time in the red on 19/20. Leave is faster on 16/20 and stay has less time in the red on 18/20. Tension curve: runs with a crisis per reach 0.00 / 0.94 / 0.00 / 0.20 / 0.87;
all 128 runs finished, 3/128 never swept back.

- #11: every text in the browser is 14 CSS px or more, and every button, checkbox and `summary` is 44×44 CSS px or more;
  in portrait the water canvas fills the width with a height of min(122vw, 62svh), and in landscape the water is on the left and the controls on the right.
  Tapping and holding on the water swims (`docs/design.md`). `window.__tmGate` was added.
  `make smoke` got 2 items at 375×812 and 812×375 (DPR 3, touch only) that check text, tap targets, the canvas share
  and leaving the first reach with taps alone.
- #130: `make voices-check` holds every page of Upstream to one voice, in both languages and on every path; `make voices-smoke` (local) reads
  all of them in Chromium at 1280×720, 390×844 and 812×375 (words and the button to go on are on screen without scrolling), then again with the pictures blocked.
- Real iPhones, Safari and a person's first play are unverified.

## Limits

- The automatic control follows a human-like policy (thresholds and rhythm seeded per run); a person's first play is unverified.
- The emotion values in the beat table are the author's own scores, not yet reviewed by someone else.
- The JSON rows were made with the Debian 13 libm. Another glibc may not match (CI checks in the same container).
- Real smartphones, real GPUs and Safari are unverified.

# M4 validation record

2026-10-23 JST. Issue #8, branch `m4/swimmer-art`.

## Implementation and decisions

There used to be only the terminal, SVG and GIF, with no surface that could draw artwork, so a local browser display layer
that shares the C11 model was added. Two original images were generated and both adopted.
The code and reference data of the existing terminal version, CSV, SVG and GIF were not changed.
There never was a saving feature. No new story, enemy or goal was added in this scope.

## Automatic checks

| Command or path | Measured |
|---|---|
| `make test` (native C) | the existing 8 fluid groups and 4 GIF groups pass, and the new bridge matches the original C computation exactly in all 2,304 cells over 900 steps. Water and time after reset are 0 too |
| the same `test_view.c` built with emcc and run in Node | exact match in every cell over 900 steps; reset also works |
| `make bench` | all 900 rows of 18 s match the saved CSV. peak speed 0.34419 domain/s, peak Re 51.63 |
| `make web` | WASM 17,953 B; the whole distribution including the artwork is 328,843 B in 7 files. Under 10MB |
| `make smoke` | Chromium, 10 items pass. Start under a sub-path, image loading, stroke, turn and coasting with real keys, pause, display toggles, input released on focus loss, reset, switching from the demo to manual, simultaneous touches at 390 px, behaviour with both images missing |

The normal page had 0 page errors, 0 HTTP errors and 0 external requests. The missing-image check used intended 404s;
the warning, the disc and the heading line were shown, and the computation and controls continued.
The mobile check pressed 2 points at once with real touch input from Chromium DevTools;
no input remained after release and there was 0 horizontal overflow. It is not treated as a substitute for a real device.

This environment had no standard C headers, so the standard headers and start-up objects were extracted
into a temporary directory and the native checks ran with Clang 24 + the existing system linker.
The temporary toolchain was given to `make` through `CC`. Nothing was installed into the system.
The Python scripts ran on 3.14.4. The browser physics code was checked with Emscripten.

The reference CSV before and after the change matched byte for byte (below, the first 12 hex digits of SHA-256).

```text
SHA-256 prefix: docs/run.csv / baseline/run.csv
a11288283b6d / a11288283b6d
```

The test ideas from the local draft were reviewed. Showing the artwork and continuing when an image is missing were adopted.
Showing "enemies" (which this work does not have), a run-time fallback at the 10MB distribution limit, and making the number of README images itself
a behaviour check did not fit, so they were not adopted. The size limit is checked by measurement at build time.

## Real screens

| File | Screen and size |
|---|---|
| `docs/images/before.jpg` | comparison image of the original C SVG shown in a browser, 26,605 B |
| `docs/images/title.jpg` | the intro using both images, 97,398 B |
| `docs/images/swim.jpg` | paused after swimming with real keys, 88,691 B |
| `docs/images/model.jpg` | the same state with vorticity OFF and the computed disc shown, 85,162 B |
| `docs/images/mobile.jpg` | paused after simultaneous touches at 390 px width, 63,094 B |

All 5 were inspected visually. The before image is not a photo of a terminal but the C SVG output.
The 4 after images are the real WASM app, showing the values measured at the moment of capture.
A normal re-capture changes the numbers and file sizes a little, depending on the frame where input is released.

## Unverified

A person's first play and judgement of the pictures, controls on a real smartphone, fps on a real GPU, long sessions.
Not yet reviewed by someone else. The art score is a proxy for whether the materials are in place.
No public release or submission to external services was made.

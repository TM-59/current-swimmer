# Detailed design (current-swimmer)

The structure as derived from the current code. Unverified points are collected at the end.

## Files and responsibilities

| File | Responsibility |
|---|---|
| `src/fluid.c` / `fluid.h` | 48×48 two-dimensional incompressible fluid (Stable Fluids, free-slip walls) |
| `src/swimmer.c` / `swimmer.h` | the swimmer, a disc of diameter 0.06: thrust, drag and momentum given to the fluid |
| `src/view.c` | free swimming in the browser (`_view_*`) |
| `src/journey.c` / `journey.h` | the story Upstream. It does not change the physics and holds only the jet strength, the stamina budget, the reach marks, rings and scenes |
| `src/journey_web.c` | passes the Upstream state to the browser as 33 floats (`_jw_state`) |
| `src/main.c`, `render.c`, `svg.c`, `gif.c` | terminal display, CSV/SVG, GIF |
| `web/app.js` | lines, drawing (canvas 2D), input (keys, buttons, touches on the water), `window.swimmerView` and `window.__tmGate` |
| `web/story.js`, `web/voices.js`, `web/story-view.js` | the scenes and who speaks; lines cut into pages of one voice; the reading panel (#130) |
| `web/index.html`, `style.css` | screen layout (PC, portrait, landscape) |
| `tests/story_policy.h` / `story_run.h` / `story_bench.c` / `test_story.c` | a human-like automatic swimmer, the bench JSON, the story checks |

## Screen states

`mode`: `title` → `swim` (Enter the water) / `demo` (Watch a swim) / `journey` (Swim upstream).
From `swim` and `demo`, the Swim upstream button goes to `journey`. Inside `journey`, the scene number is `journeyState()[11]`
(`JS_OUTLET` … `JS_SPRING`; -1 while swimming). The button of the ending scene starts over.
`paused` is true after the Pause button, `P`, losing focus or the screen being hidden, and a button or a tap on the water returns.
Start the journey again in the middle of a journey turns into "Tap again to restart" on the first press, and a second press within 3 s restarts.

## Story progress (`journey_step`)

- Each reach passes its marks (`mark_x/y`) in order. The second mark of the channel (the weir) and the first mark of reach 5 on the staying path (the reeds) are
  "rings": `held` grows only while inside a radius of 0.14, and when it reaches the needed seconds (weir 18 s, reeds 22 s) the next mark comes. The clock and the flow do not stop.
- The last board of reach 5 (`JS_SURGE`) opens at x ≥ 0.5 on the leaving path, and when the reeds ring is done on the staying path.
- The clock `time` grows only by the swum steps × 0.02 s (no flat bonus).

## Input mapping

| Input | Result |
|---|---|
| `W` / `Space` / `↑`, the Stroke button | beat the tail (`stroke = 1`) |
| `A` / `D` / `←` / `→`, the Left / Right buttons | turn (`turn = ±1`) |
| a tap on the water (under 300 ms and under 12 px of movement) | sets a target. Turns by 2.5 × the heading error, strokes 0.6 s and glides 0.26 s. Ends on arrival (within 0.04) or after 8 s |
| pressing and holding or dragging on the water | heads toward the finger. On release it goes back to the tapped target |
| inside a ring | toward a tapped target it glides without strokes (while held, it strokes toward a finger outside the ring) |

## canvas

The canvas is the box's CSS size × the device pixel ratio (at most 2). The unit-square pond is fitted to the short side and centred,
and the outside is darkened as the bank. In portrait it fills the width with a height of min(122vw, 62svh); in landscape the pond is on the left and the controls on the right.
The only text drawn on the canvas is `+` / `−` at the vorticity extremes, at 18 × the pixel ratio px (18 px in CSS).

## Test hooks

- `window.swimmerView` (read only): the mode, physics values, and the Upstream scene and ring progress. `make smoke` uses it.
- `window.__tmGate` (the common shape of the playability gate, read only): `logical` (canvas pixels), `scene()`, `goal()` (left the first reach of Upstream),
  `texts()` (the text and px drawn on the canvas this frame), `player()` (the swimmer's canvas coordinates), `hint()` (where someone reading the screen presses next:
  Swim upstream on the title, the first answer of a scene, the water while paused, the dotted ring).

## Saving

None.

## Known limits

- Real iPhones, Safari, real GPUs and a person's first play are unverified (measured with Chromium device emulation and SwiftShader).
- The automatic swimmer glides without strokes inside rings. How long a person can stay in a ring is unverified.
- The emotion values in the beat table have not been changed since the separate review (#7).

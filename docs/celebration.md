# Achievement on screen (#36 A)

The game is calm: no score, no timer to beat (CLAUDE.md). Achievement is shown only for the Upstream
marks the C journey (`src/journey.c`) reports; free swimming and the wake page are measurement screens
and show none. Everything here is drawing on the canvas; the fluid, the disc, sluice/stamina, the story
beats, seeds and the bench are unchanged.

## Moments that exist, and which child shows them

| Moment | Where C says so | Child | What fills the screen | How long |
|---|---|---|---|---|
| A reach cleared (outlet pool, culvert, eddy stone, warm water) | `raise_banner(j, JB_CLEAR)` in `journey.c`; `jw_state()[12] == 1` and not heavy (`[27]`) | A1 #69 | A wash of light over the whole pool, four copper rings running out from where Copperfin crossed the mark to past the walls, 48 bubbles rising across the full width, and the reach count (`1 / 5` …) large in the middle with `✓ REACH CLEARED` (with its Japanese translation) | the banner's 1.5 s of journey time |
| Heavy scenes (Silt stops in the reeds, the last board comes out) and the ending | `journey.c` raises no cleared banner for them | − | none, by the CLAUDE.md rule (they get the screen to themselves) | − |
| Swept back by the flood | `JB_SWEPT` | − | not an achievement; keeps the existing "Swept back" banner | − |
| Goal and stamina while swimming | `[10]` reach, `[25]/[26]` marks of the reach, `[8]/[9]` stamina, `[21]` winded, `[16]/[17]` next mark, `[0]/[1]` Copperfin | A2 #70 | One corner (bottom right, where no mark sits): five reach dots, the marks of this reach, the stamina ring with its percent (`‖` and WINDED, translated in Japanese, when winded), an arrow to the next mark with the distance in domain units | while swimming a reach |
| End of a reach | the same `JB_CLEAR` edge; journey clock `[13]` and sweeps `[15]` since the reach began | A3 #71 | a third line under the A1 count: the reach's time and sweeps (`12.3 s in this reach · swept back 0×`, with its Japanese translation) | with A1 (1.5 s) |
| The spring (the ending) | `[10]` reaches, `[13]` clock, `[15]` sweeps, `[18]` route, `[19]` stay | A3 #71 | a quiet table under the ending text: reaches, time swimming, swept back, below the road (pipe / ditch), Silt (stayed / left early). No banner, no motion | while the ending is open |

## Rules for A1 (#69)

- The celebration starts on the rising edge of the C banner `JB_CLEAR` and ends with it, timed by the
  journey clock (`jw_state()[13]`), so pause freezes it. It reads values only; it never steps the journey.
- When a story scene opens on the same mark, the scene goes first; the celebration plays when the scene
  closes (the journey clock is frozen while the scene is open).
- With `prefers-reduced-motion: reduce` the rings and bubbles are not drawn; a still wash and the count
  stay for the same 1.5 s.
- No random numbers: the bubbles' columns, sizes and speeds come from their index.
- The words go through `t()` (`web/i18n.js`) with both languages filled.
- `scripts/smoke.mjs` samples `swimmerView.journey.cleared` during the played-through journey (it must
  reach 2 or more) and requires 0 over the reeds, the surge and the spring.

## Rules for A2 (#70)

- The gauge is drawn only in Upstream, while no scene is open and a reach is being swum; free swimming
  and the wake page keep their measurement panels and show no progress.
- Every value is the C value of the same frame: stamina percent is `[8] / [9]` (the same number as the
  HUD bar), the distance is `hypot(mark − Copperfin)` in domain units (the pool is the unit square),
  the dots are `[10]` and the bars `[26]` of `[25]`.
- It sits in the bottom-right corner (no mark of any reach is there) and fades to 35 % when Copperfin
  swims under it, so it never hides the swimmer, the mark or the controls.
- Winded is told by shape and word (two bars in the ring and WINDED, or its Japanese translation, above it), not by colour or
  motion alone; nothing in it moves, so reduced motion needs no other form.
- `scripts/smoke.mjs` reads the drawn texts while swimming the first reach (a percent and a distance).

## Rules for A3 (#71)

- A reach's cost is the difference of the C values since the reach began (journey clock and sweep count);
  nothing is counted in JavaScript on its own.
- The ending keeps the screen to itself: the summary is part of the scene text (same colours, no motion,
  no cleared banner) and only reads the journey; answering "Swim upstream again" starts a new journey as before.
- `scripts/smoke.mjs` compares the ending table with the journey values of the played-through journey.

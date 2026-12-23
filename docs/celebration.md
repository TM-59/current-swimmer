# Achievement on screen (#36 A)

The game is calm: no score, no timer to beat (CLAUDE.md). Achievement is shown only for the Upstream
marks the C journey (`src/journey.c`) reports; free swimming and the wake page are measurement screens
and show none. Everything here is drawing on the canvas; the fluid, the disc, sluice/stamina, the story
beats, seeds and the bench are unchanged.

## Moments that exist, and which child shows them

| Moment | Where C says so | Child | What fills the screen | How long |
|---|---|---|---|---|
| A reach cleared (outlet pool, culvert, eddy stone, warm water) | `raise_banner(j, JB_CLEAR)` in `journey.c`; `jw_state()[12] == 1` and not heavy (`[27]`) | A1 #69 | A wash of light over the whole pool, four copper rings running out from where Copperfin crossed the mark to past the walls, 48 bubbles rising across the full width, and the reach count (`1 / 5` …) large in the middle with `✓ REACH CLEARED` / `✓ 区間を抜けた` | the banner's 1.5 s of journey time |
| Heavy scenes (Silt stops in the reeds, the last board comes out) and the ending | `journey.c` raises no cleared banner for them | − | none, by the CLAUDE.md rule (they get the screen to themselves) | − |
| Swept back by the flood | `JB_SWEPT` | − | not an achievement; keeps the existing "Swept back" banner | − |
| Goal and stamina while swimming | `[10]` reach, `[8]/[9]` stamina, `[21]` winded | A2 #70 | (A2) | − |
| End of a reach and the spring | reach and ending values | A3 #71 | (A3) | − |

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

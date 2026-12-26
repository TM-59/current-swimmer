# BGM (M63 #33)

Policy (the owner's game BGM rules): the base is a ballad. The battle role and the story use separate tracks, switched with the scene. Songs with vocals only where no text is read.

## Playback path

Web Audio playback was added only to the browser version (the page that runs the C physics with Emscripten). The physics stays in C; JS only picks the track from the screen.
The terminal version and CSV/SVG/GIF stay silent. The cylinder wake page `wake.html` is a measurement page without a story, so it plays nothing.
The tracks `bgm/list.json` and `bgm/<track>.ogg` are loaded after the first interaction (not in the initial load). A track that cannot be loaded or decoded stays silent without stopping play.

## Scene → track

| Screen | Track | Level |
|---|---|---|
| Title, free swimming (Enter the water), demonstration (Watch a swim) | pond (the base ballad) | 1 |
| While swimming the 5 reaches of Upstream | upstream (the battle role, pulse) | 1 |
| Upstream scenes (outlet, culvert, eddy, warm, taste) | story | 0.7 |
| Heavy scenes (reeds, surge) | story | 0.4 |
| The spring scene (the ending, spring) | spring | 1 |

There is no opponent or main fight. The reaches, swum against the flow, take the battle role. Scenes wait until a choice is pressed (they are not time-driven). The decision is `cue()` in `web/bgm.js` (it reads only the screen mode, the scene, its weight and pause).

- Switching is a 2.5 s crossfade. Pause is 0.4x.
- **All instrumental**: every scene reads text or instruments, so no vocal tracks were made.
- Mute: ♪ (44px) in the header and `M`. Not saved (this repository has no saving). Mute also cuts at the output (master), so a track still fading out in a crossfade goes silent at the same time (avoiding from the start a gap found in another project).

## Tracks (chosen take and gate values)

| Scene (track) | Screens | Gate | Chosen | Passed | Loop | LUFS / peak | Seam timbre | Dip / quiet window | Size |
|---|---|---|---|---|---|---|---|---|---|
| pond | base (title, free swimming, demonstration) | soft | pond-c0-s903 | 11/12 | 28.235 s | -15.9 / -1.9 dBFS | 0.6 | 0.0 s / 0.0 | 650,932 B |
| upstream | battle role (while swimming against the flow through the 5 reaches of Upstream) | pulse 105.3 BPM (planned 104) | upstream-c1-s902 | 8/12 | 37.145 s | -15.9 / -1.9 dBFS | 0.49 | 0.0 s / 0.0 | 919,093 B |
| story | story (Upstream scenes; 0.4x in the heavy scenes reeds and surge and while paused) | soft | story-c1-s901 | 8/12 | 24.828 s | -16.0 / -1.7 dBFS | 0.61 | 0.0 s / 0.0 | 551,197 B |
| spring | ending (the scene after reaching the spring) | soft | spring-c0-s903 | 12/12 | 22.5 s | -15.9 / -1.8 dBFS | 0.53 | 1.0 s / 0.044 | 519,807 B |

Total 2,641,029 B (4 tracks). 39/48 passed. The values of every candidate are in `docs/bgm/gate.md`, the raw values in `docs/bgm/report.json`.

## How they were made

1. Plan: `docs/bgm/plan.json` (scene × 2 captions × 6 seeds, seeds 901 to 906. No caption or seed is shared with other works). Captions describe only the sound and never name a song, composer or work.
2. Generation: ACE-Step 1.5 turbo (MIT, 8 steps) on a Colab L4 in one allocation (compute units 587.75 → 587.62, 284.9 s for one run from the terminal, 48 takes), driven by the owner's private tooling.
   When Colab is not available, the fallback is `scripts/bgm_gen.py` (local CPU).
3. Gate and export: `python scripts/bgm_bake.py --takes <dir>` in the music environment (needs ffmpeg).
   The gate uses the same values as the owner's other games, without loosening: soft (ballad, story, ending) uses the soft gate of the owner's mood checker, pulse (battle role) uses PULSE_GATE + tempo ±5%; all have -16 LUFS ±1.5, peak -1 dBFS, a seam timbre jump of 2x or less and a 12 dB dip of 2 s or less; pulse has a quiet-window share of 0.10 or less, and soft loops are 16 s or longer.
   The scripts/ of this repository are under Ruff ALL and mypy strict, so the original `scripts/bgm_bake.py` from another game was rewritten with the same gate (reading, writing and plotting with ffmpeg instead of soundfile or matplotlib). Check of the rewrite: the original script was run on the same 48 takes, and all 48 matched in pass/fail and in the reasons for failing (only pond chose a different candidate, from a seam value difference of 0.60 / 0.61).
4. Origin and terms: the tracks are original audio generated with ACE-Step 1.5 (MIT, no third-party rights claimed over the output) from the local plan. No third-party audio, lyrics or melodies are used. No external generative AI or API key is used.

## Waveforms and spectra (own observations)

Each image joins 2 loops, with the seam in the middle (waveform on top, log-frequency spectrum below).

- `pond`: the first 3.5 s are sparse, then the chords thicken, and this shape repeats every loop. No breaks or noise bands. The seam falls where it returns to the quiet start, with no visible step.
- `upstream`: the beat continues at even intervals to the end, with no dip. The high band (percussion) grows in the second half of the loop and returns at the seam (timbre jump 0.49).
- `story`: a sparse melody continues without a break; the level drops between phrases but never goes silent. The high band is thin.
- `spring`: a slow shape that swells and settles in each phrase. Between phrases is the quietest (dip 1.0 s, inside the 2 s gate). The seam falls at a phrase break.

Listening by a person is not a gate (only takes that passed the objective gate are used).

## Tests

- `node scripts/bgm-smoke.mjs` (local only, port `CS_BGM_PORT` default 22080, record `docs/bgm/smoke.json`):
- nothing fetched before the first press
- pond plays (output -28.4 dBFS)
- pause ducks (output -28.4 → -35.1 dBFS)
- story plays (output -24.7 dBFS)
- mute during a crossfade silences the fading track too (output -120 dBFS)
- upstream plays (output -20.9 dBFS)
- ♪ mutes and restores (output -120 → -32.8 dBFS)
- cues: heavy scenes story 0.4x, ending spring, paused reach 0.4x, demo pond
- dist bytes
- dist 3,047,673 B (inside the 10 MB gate, including the 4 BGM tracks at 2,641,029 B).
- The existing `make test` (physics, GIF, story, wake, `story_bench --check` 8 rows identical) and `node scripts/smoke.mjs` (real input swimming Upstream to the end) still pass unchanged.
- Playability gate (the owner's checker, main and the branch in the same window, 2026-11-27 08:34 to 08:35): main 7/7, branch 7/7 (② tap to progress p 6.8 / l 6.7 s → 6.8 / 6.5 s; the smallest for ⑤ is ♪ at 44×44).

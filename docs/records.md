# Waterside Records and Evolving Title Screen

Current Swimmer stores persistent browser completion progress in `localStorage` under the
dedicated key `current-swimmer.records.v1`. The archive is purely a browser presentation layer:
it never mutates C fluid, swimmer, journey, or wake solvers (`src/`), random draws, or bench
traces.

## Storage & Redaction

- Key: `current-swimmer.records.v1` (`{ "version": 1, "unlocked": [...] }`)
- Shared across `index.html` (pool & Upstream) and `wake.html` (Karman vortex street).
- Corrupt or unavailable `localStorage` falls back cleanly to an empty in-memory record set.
- Unknown record IDs are preserved untouched on save and do not inflate completion counts.
- Every card has a picture (`collection.webp`, see `docs/art-direction.md`). A locked card shows the same picture as a solid
  black shape on light ground, with a small padlock, `???` and a
  non-spoiler hint; real titles and descriptions are excluded from the view model and DOM until
  unlocked. The two endings share a closed book as their shape until they are open.

## Shelves (15 Records)

### Upstream (10 records)

| ID | Title | Unlock condition |
| --- | --- | --- |
| `reach-1` | Outlet Cleared | Clear reach 1 (`journey.reach >= 1`). |
| `reach-2` | Past the Culvert | Clear reach 2 (`journey.reach >= 2`). |
| `reach-3` | Rested in the Eddy | Clear reach 3 (`journey.reach >= 3`). |
| `reach-4` | Through the Warm Drain | Clear reach 4 (`journey.reach >= 4`). |
| `reach-5` | Cold Spring Reached | Clear reach 5 (`journey.reach >= 5`). |
| `choice-pipe` | Narrow Pipe | Choose the culvert pipe (`journey.route === 0`). |
| `choice-ditch` | Flooded Ditch | Choose the flooded ditch (`journey.route === 1`). |
| `ending-stay` | Beside Silt | Reach the spring after staying with Silt (`journey.ending === 0`). |
| `ending-left` | Alone to the Spring | Reach the spring after leaving the reeds (`journey.ending === 1`). |
| `clean-upstream` | Never Swept Back | Complete all 5 reaches with zero sweeps (`journey.sweeps === 0`). |

### Fluid Pool & Wake (5 records)

| ID | Title | Unlock condition |
| --- | --- | --- |
| `swim-stroke` | First Trace | In free swim, reach `t >= 1.0 s` with peak `|ω| >= 1.5 s⁻¹`. |
| `swim-coast` | Gliding in Wake | In free swim, coast (`thrust <= 0`) at `speed >= 0.05` after `3.0 s`. |
| `swim-re` | Swirling Reynolds | In free swim, reach Reynolds number `Re >= 15`. |
| `demo-watch` | Observed Swim | Watch the scripted swim demonstration reach `t >= 4.0 s`. |
| `wake-karman` | Vortex Street | Measure at least 1 full shedding period on `wake.html` (`periods >= 1`). |

## Evolving Title Screen Stages

The welcome screen (`#welcome`) lazily loads only the single active image for the player's
current completion percentage. Progression is conveyed implicitly through the backdrop artwork
alone; no stage number or stage name text is rendered on screen, in `aria-label`, or in `title`.

| Stage | Threshold | Image | Mood |
| --- | --- | --- | --- |
| 0 | 0% | `assets/title-stage-0.jpg` | Midnight Pond |
| 1 | 20% | `assets/title-stage-1.jpg` | Cold Spring Ripples |
| 2 | 45% | `assets/title-stage-2.jpg` | Dappled Morning |
| 3 | 75% | `assets/title-stage-3.jpg` | Golden Caustics |
| 4 | 100% | `assets/title-stage-4.jpg` | Sunlit Spring |

## Verification

```sh
make web
node scripts/records-test.mjs
npm run lint
npm run typecheck
```

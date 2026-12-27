# Tutorial (#36 B)

The lessons teach with the player's own input. They watch the same inputs that drive the C physics
(`control()` and the touch aim in `web/app.js`); they never move the swimmer or change a speed themselves.
Read state lives for the page load only: no `localStorage`, `sessionStorage`, cookie or server.

## B1 #72: turn and stroke, one at a time

The first swim of a page load (Enter the water, or Swim upstream once the first scene is closed) shows the
lesson in the lower-left corner of the pool. Each step waits for its own input; another input does not count.

| Step | Shown | Done when | Touch | Keys |
|---|---|---|---|---|
| 1 Turn left | the sentence, the step list with ▶ on Left, the ↶ Left button outlined | `control('left')` is seen in a physics step | hold ↶ Left | hold A |
| 2 Turn right | ▶ on Right, Right ↷ outlined | `control('right')` | hold Right ↷ | hold D |
| 3 Stroke | ▶ on Stroke, Stroke outlined | `control('stroke')` | hold Stroke | hold W or SPACE |
| 4 Tap the water | ▶ on Tap the water | a tap or hold on the water sets the aim | tap the water | click the water |
| done / Skip | hidden for the rest of the page load (a reset or a new journey does not repeat it) | — | Skip the lesson (44 px) | — |

The box takes no presses except Skip (`pointer-events: none`), so taps on the water go through. It hides while
a scene is open and in the scripted demo. Words are in `web/i18n.js` (`coach.*`, both languages).

## B2 #73: Upstream's ring, hold ring, breath and choice

After the first-swim lesson is done or skipped, Upstream shows one note in the same corner box the first time each
thing appears. A note only reads `jw_state` (`web/app.js` `NOTES`, `noteTick()`); the sluice, the stamina budget,
the scenes and the choices stay as C runs them. A higher note in the table replaces a lower one that is still open;
the lower one comes back later. Got it (44 px) ends the open note.

| Note | Shown when (C value) | Ends when | Outlined |
|---|---|---|---|
| Winded | `j[21]` winded becomes 1 (stamina hit 0) | `j[21]` back to 0 (stamina past 35 %) | stamina in the HUD |
| Breath back | right after Winded ends | the player's own stroke, 0.5 s after it is shown | stamina in the HUD |
| Hold ring | `j[31]` hold need > 0 (the weir or the reeds) | `j[31]` back to 0 | the hold line in the HUD |
| Ring | swimming a reach (`j[10]` < 5) | `j[10]` grows (the player reached the ring) | — (the ring and the gauge arrow are on the canvas) |
| Choice | the first scene with two options (the culvert) | the player presses an option (never pressed for them) | a line under the scene text |

The choice note is a line inside the scene box, so it shows with the scene. The heavy reeds scene, the second
choice, does not get it again.

## B3 #74: reading free swimming and the wake page

| Where | Shown | Ends |
|---|---|---|
| Free swimming (after the first-swim lesson) | a note that the side panel shows measurements, not a score: speed in domain units/s, Re (no unit), peak \|ω\| in 1/s; the panel is outlined | Got it |
| `wake.html` | a fixed four-line guide above the slider: a separate solver (a post in a channel, without Copperfin or the pool), the Re slider restarting the water, Pause / Start again, and the measured numbers against the literature band | always shown |

No score, enemy or invented achievement is added to either measurement screen.

## B4 #75: the step-by-step cards page, skip and practise again

| State | What happens |
|---|---|
| First time | B1 runs on the first swim; B2/B3 notes follow the first time each thing appears |
| Read | a finished lesson or note does not come back in this page load (a reset or a new journey does not repeat it) |
| Skip | Skip the lesson ends B1; Got it ends the open note |
| Step-by-step cards (toolbar, 44 px) | a modal that pauses the water and lists every B1 step, B2 note and B3 reading in the current language; closing it resumes |
| Practise the first swim again | restarts B1 in free swimming (`begin('swim')`). From a journey it says that it leaves the journey; Swim upstream then starts again from the outlet. Practice never runs inside the journey, so its strokes never reach the story or `jw_state` |

Nothing is stored: `localStorage` and `sessionStorage` stay empty (checked by `node scripts/smoke.mjs`).

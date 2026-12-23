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
Re-reading and practising again are B4 #75.

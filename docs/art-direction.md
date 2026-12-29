# M4 art direction and decisions

2026-10-23. Style: "gouache reminiscent of a natural-history field guide, deep blue-green water, copper fins".

The original swimmer was a white circle with a yellow heading mark in the terminal/GIF, and a black circle in the SVG.
There was no title screen, character, enemy or battle screen. This time a browser display layer that can draw artwork
was added, and the existing C11 fluid and swimmer were compiled to WASM unchanged.
Placing a picture of a creature does not turn the disc fluid model into a model of the real shape of a fish body.
Model disc shows the radius used in the computation.

## Generation and adoption

Two images were generated with Codex built-in image_gen, and both were adopted after visual inspection. No external stock material is used.
For the fish, the top-down view with the head to the right, the left and right fins, the forked tail on the left and the transparency were checked.
For the waterside, the composition with an empty centre and the absence of text and fish were checked. The tool decided the actual output resolution
for the requested 1024 square, so the images were scaled down to the sizes below for distribution.
No repainting or background retouching was done.

| File | Size | Used for |
|---|---|---|
| `assets/hero-fish.png` | 512×512, 138,025 B, transparent PNG | the swimming sprite, the title, the intro image |
| `assets/pond.jpg` | 1024×1024, 147,422 B, JPEG | the title and pool background |

The fish is drawn by bending vertical strips of the artwork slightly, only during a stroke. It is not an animation
that changes the physical state. The rocks and water plants in the background have no collision.
If an image is missing, it falls back to a warning and the circle and heading line of the original model, and the computation continues.

### Fish prompt (final)

```text
Use case: stylized-concept. Asset type: game character sprite for current-swimmer, an educational 2D fluid swimming sandbox. Create ONE original small fish seen strictly from directly ABOVE, head pointing to the RIGHT, entire fish visible centered with generous clear padding on all sides. Soft painterly natural-history gouache with crisp readable silhouette at 64 pixels, deep teal body with a single warm ivory stripe along its spine, copper orange paired pectoral fins and forked caudal tail on the LEFT. Symmetric left-right anatomy viewed from above, two tiny dark eyes near the head, elegant translucent fins, no humanoid features, no costume. Long axis horizontal, body about 65 percent of full image width, tail 15 percent, full silhouette fits well inside canvas. Isolated on genuinely transparent background, clean alpha including translucent fins. No ground, no water, no cast shadow outside silhouette, no text, no labels, no border, no logos, no existing franchise design. 1024 by 1024 square.
```

### Waterside prompt (final)

```text
Use case: stylized-concept. Asset type: environment artwork used directly under a scientific 2D swimming simulation and on its title screen. Create original painterly gouache illustration, strict overhead view looking straight down through clear deep blue-green pond water. Underwater rounded slate pebbles, delicate submerged aquatic plants and reeds ONLY at the outer edges and corners, dappled sunlight concentrated at upper left edge; the entire central 75 percent is spacious calm deep petrol water with very subtle soft natural tonal variation. Refined natural-history field journal atmosphere, tranquil exploration. Muted midnight teal, pale mint glints, small warm copper leaves. Extremely low contrast center so colored vorticity heatmap and readable white UI can overlay it. No fish, no animals, no people, no manmade objects, no writing, no letters, no numbers, no grid, no UI, no logo, no border, no perspective horizon. Square 1024 by 1024, edge detail and deliberately empty center.
```

## Evolving title-screen stages (`assets/title-stage-0.jpg` – `title-stage-4.jpg`)

Derived locally via Pillow relighting from the accepted overhead gouache pond artwork
`assets/pond.jpg` (no external assets, no API keys, no paid services). All five images preserve
the exact stone composition, submerged aquatic plants, copper leaves, and tranquil open center
while advancing the lighting across five cumulative Records milestones:

| Stage | Threshold | File | Visual mood |
| --- | --- | --- | --- |
| 0 | 0% | `assets/title-stage-0.jpg` | Midnight pond: deep moonless navy-petrol water and shadowed corner pebbles. |
| 1 | 20% | `assets/title-stage-1.jpg` | Cold spring ripples: cool aquamarine glints waking over the stones and reeds. |
| 2 | 45% | `assets/title-stage-2.jpg` | Dappled morning pond: clear emerald-teal basin with sunlit corner stones and copper leaves. |
| 3 | 75% | `assets/title-stage-3.jpg` | Golden caustics: warm amber sunlight streaming diagonally across turquoise water. |
| 4 | 100% | `assets/title-stage-4.jpg` | Full sunlit spring: radiant golden-mint light flooding the entire spring basin. |

Only the single active stage image for the player's current completion ratio is fetched on startup;
later stages load lazily when unlocked.

## Measurement display

Warm colours are counter-clockwise (positive), blue is clockwise (negative). Besides colour, each extreme carries + / −.
Flow arrows, vorticity and the computed disc can each be switched on and off. The vorticity legend shows
`± max(1, peak |ω|) / 2` every frame, a relative scale mapped to colour with tanh.
Light and dark in the background are not treated as measurements of flow speed or depth.
Speed is in domain/s, Re is dimensionless, vorticity is in s⁻¹. The speed trace of the last 20 s also comes from the C state.

## Technical references

Following [Emscripten's official guide to connecting C and JavaScript](https://emscripten.org/docs/porting/connecting_cpp_and_javascript/Interacting-with-code.html) (checked 2026-10-23),
the C functions and the heap readers are exported explicitly.
The simulator was not rewritten in JavaScript.

## Real screens and limits

`docs/images/before.jpg` is a comparison image captured by displaying the original C output `docs/wake.svg`.
It is not a photo of a terminal. `title.jpg`, `swim.jpg`, `model.jpg` and `mobile.jpg` are
real screens of this WASM app running in a local Chromium; none of them presents the artwork itself
as a play screen. All 5 are inspected visually.
The correctness of the physics numbers and the loading of the artwork can be checked automatically, but the art score is a proxy metric for the materials,
not an evaluation of the look. A person's first play, touch on real devices and long sessions are unverified.

## Upstream: scene pictures and portraits (#130)

5 key scenes have a picture of their own; the culvert and the eddy keep the pond (`assets/pond.jpg`), and the two speakers have portraits. All are original designs made for this game with the open model FLUX.2 [klein] 4B
(Apache-2.0) from the prompts below. There is no reference image, no third-party material and no named style or work.
Scenes 1152 × 656, portraits 768 × 768, 4 steps. The outer 3 % was cut off, the scenes were saved as progressive JPEG and the portraits are 256 × 256 crops.

Every scene prompt starts with "Painterly gouache concept art illustration," and ends with "Main subject in the centre of the frame, wide cinematic composition, dark calm lower edge. No text, no letters, no logo, no border." The portrait prompts end with "Head and shoulders portrait, centred, face fills the frame, plain dark teal background, painterly gouache illustration, original character design. No text, no letters, no logo, no border."

| File in `assets/` | Shown in | Prompt (the part of its own) | Seed |
| --- | --- | --- | --- |
| `scene-outlet.jpg` | The board at the outlet | underwater view in a deep green pond, a heavy wooden sluice board is lifting and pale light pours in through the gap below it, a small young fish with a deep teal body, one ivory stripe along its back and copper-orange fins beside a large old grey-brown fish with worn pale fins and a scarred side, both facing the gap | 52 |
| `scene-warm.jpg` | Warm water, What Silt tastes | underwater view, hazy golden warm water under the glowing glass panes of a greenhouse, warm water pouring from a drain outlet, a small young fish with a deep teal body, one ivory stripe along its back and copper-orange fins turning a happy circle, bubbles | 52 |
| `scene-reeds.jpg` | Among the reeds | sad quiet scene, very shallow drying ditch under a grey sky, a large old grey-brown fish with worn pale fins and a scarred side lies still among tall reed stems in the last dim water, a small young fish with a deep teal body, one ivory stripe along its back and copper-orange fins waits close beside it | 41 |
| `scene-surge.jpg` | The last board | bleak scene, an emptied pond, wide cracked mud under a heavy grey sky, a broken open wooden sluice gate with a brown flood rushing out through it, no fish | 41 |
| `scene-spring.jpg` | The mouth of the spring | underwater view, a clear cold blue spring welling up from a dark round opening between white stones, strong rays of light from above, a small young fish with a deep teal body, one ivory stripe along its back and copper-orange fins alone small in the light | 41 |
| `face-copperfin.jpg` | Copperfin | side view portrait of a small young fish with a deep teal body, one ivory stripe along its back and copper-orange fins, bright curious eye, head large in the frame | 41 |
| `face-silt.jpg` | Silt | a crop of `scene-outlet.jpg` | 52 |

Each picture was opened at full size before it was taken: hands, faces, stray letters and broken shapes. Not used: the outlet with seed 41 (the fish float above the water), warm water with seed 41 (a second eye on the fish's back), the reeds with seed 52 (the fish overlap at the mouth), a separate portrait of Silt with seed 41 (two eyes on one side), and a picture of the culvert (the scene reads well over the pond). A mark like a signature in the lower right of the reeds was painted over with the water beside it.

None of them is part of the first load. A scene asks for its picture when it opens, the picture fades in when it has arrived, and the words never wait for it.
With the pictures blocked, the scene reads on the plain panel (`make voices-smoke` reads a run that way too).

## Cards of the records page (#130)

`assets/collection.webp` holds one picture per record on a transparent ground: 6 columns by 3 rows of 176 by 132 pixels, in the order of `CATALOG` in `web/records.js`, then one closed book.
The figures are cut out of art that is already in this game: Copperfin (`scene-outlet.jpg`, `scene-warm.jpg`, `scene-spring.jpg`), Silt with Copperfin (`scene-reeds.jpg`) and the swimmer of the pool (`hero-fish.png`). The other cards are vector drawings made by hand for this sheet. No model run and no third-party picture was added.
A locked card is the same cell painted black by the style sheet, on light ground. The two endings show the closed book until they are open, because their shape would tell the ending.
The sheet loads when the page opens, not at the start. The markup of a locked card names no file, no record and no title.

import { BgmPlayer, cue } from './bgm.js';
import { lang, onLang, pickLang, setLang, t, tf } from './i18n.js';

// Words for "Upstream". The scenes open where the C journey (src/journey.c) says; the text lives here.
/**
 * A line of a scene: who speaks ('' for narration) and the words, or a function of the two choices.
 * @typedef {[string, string | ((route: number, stay: number) => string)]} Line
 */
/**
 * @typedef {object} Story
 * @property {Line[]} [lines]
 * @property {Line[][]} [endings]
 * @property {string[]} options
 * @property {boolean} [heavy]
 */
/** @type {Record<string, Story>} */
const STORY = {
  outlet: {
    lines: [
      ['', 'The board at the outlet lifts with a groan. The pond begins to leave.'],
      ['Silt', "The spring's up past the culvert. Cold water. Colder than your fins."],
      ['Silt', "Push when I push. Rest when I rest. Don't race me."],
      ['Copperfin', 'I can keep up. Watch.'],
      [
        '',
        'How to swim: tap the water and Copperfin swims there; hold to keep swimming. Reach the dashed ring to clear each of the five reaches.',
      ],
    ],
    options: ['Follow Silt'],
  },
  culvert: {
    lines: [
      ['', 'Below the road the stream splits in two.'],
      ['Silt', "Pipe's short. It squeezes the water, and the water squeezes you."],
      [
        'Silt',
        "The ditch goes round by the field. It's slack and easy on the fins, but halfway round there's a weir. You hold still at the lip till it fills, and the pond keeps draining while you hold.",
      ],
      ['Copperfin', 'Sit still while the pond drains?'],
    ],
    options: [
      'Squeeze through the pipe (hard water, quick)',
      'Go round by the ditch (easy water, hold at the weir)',
    ],
  },
  eddy: {
    lines: [
      [
        '',
        /** @param {number} route */
        (route) =>
          route === 1
            ? 'The weir took its time. The pond took more of itself while they waited.'
            : "Copperfin's fins are still shaking from the pipe.",
      ],
      ['', 'Behind a stone the water folds back on itself. In the fold, nothing pulls.'],
      ['Silt', 'Here. Breathe.'],
      ['Copperfin', "It's like the water forgot about us."],
    ],
    options: ['Rest, then go on'],
  },
  warm: {
    lines: [
      ['Copperfin', "It's warm! The current's gone! We made it, Silt!"],
      ['', 'Copperfin turns a full circle just because it can.'],
    ],
    options: ['Call Silt over'],
  },
  taste: {
    lines: [
      ['Silt', 'Warm.'],
      ['Silt', 'The spring is never warm. This is the glasshouse drain.'],
      ['Silt', "Thin water. Your breath won't come back in it."],
      ['Copperfin', 'Then why did you let me cheer?'],
      ['Silt', "You were happy. I'm old, not cruel."],
    ],
    options: ['Swim on through the warm water'],
  },
  reeds: {
    heavy: true,
    lines: [
      ['', 'Past the drain, Silt slows, then stops among the reed stems.'],
      ['Silt', "That's my fins done."],
      ['Silt', 'You know it now. Push, then let go. Let the water carry you between strokes.'],
      ['Copperfin', "I'm not leaving you in a ditch that's drying up."],
      ['Silt', "Reeds hold water longest. I'll be wet till the rain."],
    ],
    options: [
      'Stay beside Silt until he breathes easier (the last board comes out while you wait)',
      'Leave now, before the second board comes out',
    ],
  },
  surge: {
    heavy: true,
    lines: [
      ['', 'A second groan behind you. The last board is out.'],
      ['', 'Where the pond was, there is mud and sky.'],
      ['Copperfin', 'That was home. You could have waited one more day.'],
      [
        '',
        /**
         * @param {number} _route
         * @param {number} stay
         */
        (_route, stay) =>
          stay === 1
            ? 'You left the reeds early. The worst of the flood is still behind the stone.'
            : 'You stayed until his gills moved slow and even. The board came out while you waited, and the whole flood is in front of you.',
      ],
    ],
    options: ['Keep swimming'],
  },
  spring: {
    endings: [
      [
        ['', 'The water turns cold all at once. Colder than your fins.'],
        ['', 'Copperfin pushes once, then lets go, and the spring carries it the last length.'],
        ['', "When it left the reeds, Silt's gills were moving slow and even."],
        [
          '',
          'Now it waits at the mouth of the spring, pushing when the water pushes, resting when it rests, for whatever small thing comes up the pipe next.',
        ],
      ],
      [
        ['', 'The water turns cold all at once. Colder than your fins.'],
        ['', 'Copperfin pushes, then lets go, and the spring takes the last length.'],
        [
          '',
          "It never looked back to see whether Silt's gills were still moving. The light held. That was the trade.",
        ],
        [
          '',
          'It keeps to the mouth of the spring alone, listening for a second tail in the dark water. None comes.',
        ],
      ],
    ],
    options: ['Swim upstream again'],
  },
};
const SCENES = ['outlet', 'culvert', 'eddy', 'warm', 'taste', 'reeds', 'surge', 'spring'];
const REACHES = [
  'Outlet pool',
  'The culvert',
  'Eddy stone to the drain',
  'Warm water',
  'Last reach',
];

(async () => {
  /** @param {string} id */
  const $ = (id) => {
    const element = document.getElementById(id);
    if (!element) throw new Error(`missing #${id}`);
    return element;
  };
  /**
   * @template {HTMLElement} T
   * @param {string} id
   * @param {{ new (): T, name: string }} type
   * @returns {T}
   */
  const $as = (id, type) => {
    const element = $(id);
    if (!(element instanceof type)) throw new Error(`#${id} is not a ${type.name}`);
    return element;
  };
  /** @param {HTMLCanvasElement} canvas */
  const context2d = (canvas) => {
    const context = canvas.getContext('2d');
    if (!context) throw new Error('no 2D canvas context');
    return context;
  };
  const canvas = $as('water', HTMLCanvasElement),
    ctx = context2d(canvas);
  const chart = context2d($as('speed-plot', HTMLCanvasElement));
  const fish = new Image(),
    pond = new Image();
  fish.src = 'assets/hero-fish.png';
  pond.src = 'assets/pond.jpg';
  const artwork = await Promise.all(
    [fish.decode(), pond.decode()].map((p) =>
      p.then(
        () => true,
        () => false,
      ),
    ),
  );
  $('art-warning').hidden = artwork.every(Boolean);
  const specimen = document.querySelector('.specimen img');
  if (specimen instanceof HTMLElement) specimen.hidden = !artwork[0];
  /** @type {SwimmerModule} */
  let mod;
  try {
    mod = await createSwimmer();
    if (mod._view_init() || mod._jw_init()) throw Error('Water allocation failed');
  } catch (e) {
    $('status').textContent = t('status.failed');
    const note = $('welcome').querySelector('p:not(.eyebrow)');
    if (note) note.textContent = t('status.failedNote');
    console.error(e);
    return;
  }
  /** @type {(ptr: number, n: number) => Float32Array} */
  const floats = (ptr, n) => mod.HEAPF32.subarray(ptr / 4, ptr / 4 + n);
  const journeyState = () => floats(mod._jw_state(), 33);
  // Both modes are read through the free-swim layout: x y heading speed Re thrust drag energy div time radius |ω|.
  const state = () => {
    if (mode !== 'journey') return floats(mod._view_state(), 12);
    const j = journeyState();
    return [j[0], j[1], j[2], j[3], j[4], j[5], 0, j[28], j[29], j[13], j[6], j[7]];
  };
  const field = () => floats(mode === 'journey' ? mod._jw_field() : mod._view_field(), 48 * 48 * 3);

  // ---------------------------------------------------------------- canvas geometry
  // The canvas fills its box at the device's pixel density (up to 2x); the unit-square pool is drawn centred in it.
  let W = canvas.width,
    H = canvas.height,
    S = Math.min(W, H),
    OX = 0,
    OY = 0,
    dpr = 1;
  function fit() {
    const r = canvas.getBoundingClientRect();
    if (r.width < 1 || r.height < 1) return;
    dpr = Math.min(2, window.devicePixelRatio || 1);
    const w = Math.round(r.width * dpr),
      h = Math.round(r.height * dpr);
    if (canvas.width !== w || canvas.height !== h) {
      canvas.width = w;
      canvas.height = h;
    }
    W = w;
    H = h;
    S = Math.min(W, H);
    OX = (W - S) / 2;
    OY = (H - S) / 2;
  }
  /** @param {number} x */
  const PX = (x) => OX + x * S;
  /** @param {number} y */
  const PY = (y) => OY + (1 - y) * S;
  fit();

  let mode = 'title',
    paused = false,
    last = performance.now(),
    accumulator = 0,
    previousSample = -1,
    shownScene = -2,
    resetArmed = 0;
  /** @type {Set<string>} */
  const keyboard = new Set();
  /** @type {Map<number, string>} */
  const pointers = new Map();
  /** @type {number[][]} the last positions, for the wake trail */
  const trail = [];
  /** @type {number[][]} (time, speed) pairs of the last 20 s */
  const speeds = [];
  /** @type {{ id: string, banner: number, loud: number }[]} */
  const heavyLog = [];
  /** @type {{ text: string, px: number }[]} */
  const drawnTexts = [];
  // #69 (A1): the reach-cleared celebration over the whole pool (docs/celebration.md).
  // It follows the C banner JB_CLEAR (1.5 s of journey time); heavy scenes and the ending raise none.
  const calm = matchMedia('(prefers-reduced-motion: reduce)');
  /** @type {{ start: number, reach: number, x: number, y: number, spent: number, swept: number } | null} */
  let cleared = null;
  let lastBanner = 0;
  // #71 (A3): where the reach being swum began on the journey clock, and the sweeps by then.
  let reachStart = 0,
    reachSweeps = 0;
  // Touch on the water. A tap sets a destination: Copperfin turns and swims there, push then let go (0.6 s strokes,
  // 0.26 s glides), until it arrives or 8 s pass. Holding or dragging steers towards the finger while it is down;
  // on release Copperfin goes back to the tapped destination, if there is one.
  const aim = {
    active: false,
    held: false,
    /** @type {number | null} */
    id: null,
    x: 0,
    y: 0,
    phase: 0,
    down: 0,
    sx: 0,
    sy: 0,
    dest: false,
    dx: 0,
    dy: 0,
    left: 0,
  };
  /** @param {string | undefined} name */
  const control = (name) =>
    name !== undefined && (keyboard.has(name) || [...pointers.values()].includes(name));
  function clearInput() {
    keyboard.clear();
    pointers.clear();
    aim.active = aim.held = aim.dest = false;
    aim.id = null;
    paintControls();
  }
  function paintControls() {
    for (const b of document.querySelectorAll('[data-control]')) {
      if (b instanceof HTMLElement) b.classList.toggle('held', control(b.dataset.control));
    }
  }
  /** @param {boolean} value */
  function setPaused(value) {
    paused = value;
    accumulator = 0;
    clearInput();
    $('pause').textContent = paused ? `▶ ${t('tool.resume')}` : `‖ ${t('tool.pause')}`;
  }
  /** @param {string} next */
  function begin(next) {
    mode = next;
    if (next === 'journey') mod._jw_init();
    else mod._view_init();
    setPaused(false);
    shownScene = -2;
    heavyLog.length = 0;
    resetArmed = 0;
    cleared = null;
    lastBanner = 0;
    reachStart = reachSweeps = 0;
    trail.length = speeds.length = 0;
    previousSample = -1;
    $('welcome').hidden = true;
    $as('pause', HTMLButtonElement).disabled = $as('reset', HTMLButtonElement).disabled = false;
    $('journey-hud').hidden = next !== 'journey';
    $('story').hidden = next === 'journey';
    $('hint').hidden = false;
    $('reset').textContent = next === 'journey' ? 'Start the journey again' : t('tool.reset');
    showScene();
  }
  $as('start', HTMLButtonElement).disabled =
    $as('demo', HTMLButtonElement).disabled =
    $as('upstream', HTMLButtonElement).disabled =
      false;
  $('start').onclick = () => begin('swim');
  $('demo').onclick = () => begin('demo');
  $('upstream').onclick = () => begin('journey');
  $('story').onclick = () => begin('journey');
  $('pause').onclick = () => setPaused(!paused);
  // A journey under way asks for a second tap before it is thrown away.
  $('reset').onclick = () => {
    const j = journeyState();
    if (mode === 'journey' && (j[10] > 0 || j[13] > 3) && performance.now() > resetArmed) {
      resetArmed = performance.now() + 3000;
      return;
    }
    begin(mode === 'journey' ? 'journey' : 'swim');
  };

  // ---------------------------------------------------------------- scenes
  const sceneBox = $('scene');
  function showScene() {
    const j = journeyState(),
      index = mode === 'journey' ? j[11] : -1;
    if (index === shownScene) return;
    shownScene = index;
    if (index < 0) {
      sceneBox.hidden = true;
      return;
    }
    const id = SCENES[index],
      s = STORY[id],
      route = j[18],
      stay = j[19];
    const lines = s.endings ? s.endings[j[22] === 1 ? 1 : 0] : s.lines;
    clearInput();
    sceneBox.hidden = false;
    sceneBox.className = s.heavy ? 'heavy' : s.endings ? 'ending' : '';
    sceneBox.dataset.scene = id;
    if (s.heavy) heavyLog.push({ id, banner: j[12], loud: j[24] });
    const text = $('scene-text');
    text.replaceChildren(
      ...(lines ?? []).map(([who, words]) => {
        const p = document.createElement('p');
        const said = typeof words === 'function' ? words(route, stay) : words;
        if (who) {
          const b = document.createElement('b');
          b.textContent = who;
          p.append(b, ' ', said);
        } else {
          p.className = 'narration';
          p.textContent = said;
        }
        return p;
      }),
    );
    if (s.endings) text.append(summary(j));
    const choices = $('scene-options');
    choices.replaceChildren(
      ...s.options.map((label, option) => {
        const b = document.createElement('button');
        b.textContent = label;
        b.dataset.option = String(option);
        b.onclick = () => answer(option);
        return b;
      }),
    );
    sceneBox.scrollTop = 0;
    const first = choices.firstElementChild;
    if (first instanceof HTMLElement) first.focus({ preventScroll: true });
  }
  /**
   * #71 (A3): the ending's quiet summary of the way up, read from the C journey: reaches, time on the journey
   * clock, sweeps, the route below the road and whether Copperfin stayed with Silt. No banner, no motion.
   * @param {Float32Array} j jw_state()
   */
  function summary(j) {
    const box = document.createElement('dl');
    box.className = 'summary';
    box.setAttribute('aria-label', t('summary.title'));
    /** @type {[string, string][]} */
    const rows = [
      ['summary.reaches', `${Math.min(5, j[10])} / 5`],
      ['summary.time', `${j[13].toFixed(1)} s`],
      ['summary.sweeps', `${j[15]}×`],
      ['summary.route', t(j[18] === 1 ? 'summary.ditch' : 'summary.pipe')],
      ['summary.silt', t(j[19] === 1 ? 'summary.left' : 'summary.stayed')],
    ];
    for (const [key, value] of rows) {
      const row = document.createElement('div');
      const dt = document.createElement('dt');
      dt.textContent = t(key);
      const dd = document.createElement('dd');
      dd.textContent = value;
      row.append(dt, dd);
      box.append(row);
    }
    return box;
  }
  /** @param {number} option */
  function answer(option) {
    const j = journeyState();
    if (SCENES[j[11]] === 'spring') {
      begin('journey');
      return;
    }
    mod._jw_answer(option);
    showScene();
  }

  /** @type {Record<string, string>} */
  const keys = {
    a: 'left',
    ArrowLeft: 'left',
    d: 'right',
    ArrowRight: 'right',
    w: 'stroke',
    ' ': 'stroke',
    ArrowUp: 'stroke',
  };
  window.addEventListener('keydown', (e) => {
    if (
      e.target instanceof Element &&
      e.target.matches('button,input,summary,a') &&
      (e.key === ' ' || e.key === 'Enter')
    )
      return;
    if (keys[e.key]) {
      e.preventDefault();
      if (mode === 'demo') mode = 'swim';
      if ((mode === 'swim' || mode === 'journey') && !paused && sceneBox.hidden)
        keyboard.add(keys[e.key]);
      paintControls();
    } else if (e.key.toLowerCase() === 'p' && !e.repeat && mode !== 'title') setPaused(!paused);
  });
  window.addEventListener('keyup', (e) => {
    if (keys[e.key]) {
      keyboard.delete(keys[e.key]);
      paintControls();
    }
  });
  window.addEventListener('blur', () => {
    if (mode !== 'title') setPaused(true);
  });
  document.addEventListener('visibilitychange', () => {
    if (document.hidden && mode !== 'title') setPaused(true);
  });
  for (const b of document.querySelectorAll('[data-control]')) {
    if (!(b instanceof HTMLElement)) continue;
    b.addEventListener('pointerdown', (e) => {
      if (mode === 'title' || paused || !sceneBox.hidden) return;
      e.preventDefault();
      if (mode === 'demo') mode = 'swim';
      b.setPointerCapture(e.pointerId);
      pointers.set(e.pointerId, b.dataset.control ?? '');
      paintControls();
    });
    for (const event of ['pointerup', 'pointercancel', 'lostpointercapture'])
      b.addEventListener(event, (e) => {
        if (e instanceof PointerEvent) pointers.delete(e.pointerId);
        paintControls();
      });
  }
  /** @param {PointerEvent} e */
  function setAim(e) {
    const r = canvas.getBoundingClientRect();
    const cx = ((e.clientX - r.left) / r.width) * W,
      cy = ((e.clientY - r.top) / r.height) * H;
    aim.x = Math.max(0, Math.min(1, (cx - OX) / S));
    aim.y = Math.max(0, Math.min(1, 1 - (cy - OY) / S));
  }
  canvas.addEventListener('pointerdown', (e) => {
    if (mode === 'title' || !sceneBox.hidden) return;
    e.preventDefault();
    if (paused) {
      setPaused(false);
      return;
    } // tapping the water resumes a paused swim
    if (mode === 'demo') mode = 'swim';
    try {
      canvas.setPointerCapture(e.pointerId);
    } catch {}
    aim.active = aim.held = true;
    aim.id = e.pointerId;
    aim.phase = 0;
    aim.down = performance.now();
    aim.sx = e.clientX;
    aim.sy = e.clientY;
    setAim(e);
  });
  canvas.addEventListener('pointermove', (e) => {
    if (aim.held && e.pointerId === aim.id) setAim(e);
  });
  for (const event of ['pointerup', 'pointercancel'])
    canvas.addEventListener(event, (e) => {
      if (!(e instanceof PointerEvent) || e.pointerId !== aim.id) return;
      aim.held = false;
      aim.id = null;
      const tap =
        event === 'pointerup' &&
        performance.now() - aim.down < 300 &&
        Math.hypot(e.clientX - aim.sx, e.clientY - aim.sy) < 12;
      if (tap) {
        aim.dest = true;
        aim.dx = aim.x;
        aim.dy = aim.y;
        aim.left = 400;
      }
      aim.active = aim.dest;
    });

  // Steering towards the touch point: the same turn and stroke inputs the keys give, nothing else.
  /** @returns {[number, boolean]} turn and stroke */
  function aimControls() {
    if (!aim.held) {
      aim.x = aim.dx;
      aim.y = aim.dy;
    }
    const s = state(),
      dx = aim.x - s[0],
      dy = aim.y - s[1];
    const err =
      ((((Math.atan2(dy, dx) - s[2]) % (2 * Math.PI)) + 3 * Math.PI) % (2 * Math.PI)) - Math.PI;
    const far = Math.hypot(dx, dy);
    let stroke = far > 0.02 && aim.phase++ % 43 < 30;
    if (!aim.held && (far < 0.04 || --aim.left <= 0)) aim.dest = false; // arrived, or gave up after 8 s
    if (mode === 'journey') {
      const j = journeyState();
      if (j[31] > 0 && Math.hypot(j[16] - s[0], j[17] - s[1]) < j[32])
        stroke = aim.held && far > j[32]; // glide inside a hold ring
    }
    aim.active = aim.held || aim.dest;
    return [Math.max(-1, Math.min(1, err * 2.5)), stroke];
  }

  const heat = document.createElement('canvas');
  heat.width = heat.height = 48;
  const hctx = context2d(heat),
    pixels = hctx.createImageData(48, 48);
  /**
   * @param {string} text
   * @param {number} x
   * @param {number} y
   * @param {number} px
   * @param {string} fill
   * @param {string} [stroke]
   */
  function label(text, x, y, px, fill, stroke) {
    ctx.font = `bold ${px}px system-ui`;
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    if (stroke) {
      ctx.strokeStyle = stroke;
      ctx.lineWidth = px / 4;
      ctx.strokeText(text, x, y);
    }
    ctx.fillStyle = fill;
    ctx.fillText(text, x, y);
    drawnTexts.push({ text, px });
  }
  /**
   * @param {number} x
   * @param {number} y
   * @param {number} heading
   * @param {number} width
   * @param {number} time
   * @param {boolean} stroking
   */
  function drawFish(x, y, heading, width, time, stroking) {
    ctx.save();
    ctx.translate(x, y);
    ctx.rotate(-heading);
    if (artwork[0]) {
      // Bend the original image at the tail; the head stays at the model centre.
      for (let col = 0; col < 32; col++) {
        const bend = stroking
          ? Math.sin(time * 22 + col * 0.12) * Math.max(0, 0.6 - col / 32) * width * 0.07
          : 0;
        ctx.drawImage(
          fish,
          col * 16,
          0,
          16,
          512,
          (col / 32 - 0.62) * width,
          -width / 2 + bend,
          width / 32 + 0.2,
          width,
        );
      }
    } else {
      ctx.fillStyle = '#e5eee8';
      ctx.beginPath();
      ctx.arc(0, 0, width / 5, 0, Math.PI * 2);
      ctx.fill();
      ctx.strokeStyle = '#edb16e';
      ctx.lineWidth = 3;
      ctx.beginPath();
      ctx.moveTo(0, 0);
      ctx.lineTo(width / 3, 0);
      ctx.stroke();
    }
    ctx.restore();
  }
  function drawJourney() {
    const j = journeyState();
    // The sluice at the right wall and the next mark the swimmer is heading for.
    ctx.fillStyle = '#d7eae430';
    ctx.fillRect(PX(0.955), PY(0.56), S * 0.045, S * 0.12);
    const need = j[31],
      held = j[30];
    if (j[11] < 0 && j[10] < 5) {
      const x = PX(j[16]),
        y = PY(j[17]);
      ctx.strokeStyle = j[26] + 1 >= j[25] ? '#edb16e' : '#b4e2c3';
      ctx.lineWidth = 2 * dpr;
      ctx.setLineDash([5 * dpr, 5 * dpr]);
      ctx.beginPath();
      ctx.arc(x, y, (need > 0 ? j[32] : 0.07) * S, 0, Math.PI * 2);
      ctx.stroke();
      ctx.setLineDash([]);
      if (need > 0) {
        // The hold ring fills while Copperfin stays inside it.
        ctx.strokeStyle = '#edb16e';
        ctx.lineWidth = 5 * dpr;
        ctx.beginPath();
        ctx.arc(
          x,
          y,
          j[32] * S,
          -Math.PI / 2,
          -Math.PI / 2 + Math.min(1, held / need) * Math.PI * 2,
        );
        ctx.stroke();
      }
    }
    const reach = Math.min(4, j[10]);
    $('reach').textContent = `${Math.min(5, reach + 1)} / 5 · ${REACHES[reach]}`;
    const level = Math.max(0, Math.min(1, j[8] / 1.5));
    $('stamina-fill').style.width = `${level * 100}%`;
    $('stamina-fill').classList.toggle('low', j[8] < 0.2 * j[9]);
    $('stamina-label').textContent = j[21] ? 'WINDED' : `${Math.round((j[8] / j[9]) * 100)} %`;
    $('silt').textContent = j[20]
      ? 'Silt swims with you'
      : need > 0
        ? 'Beside Silt in the reeds'
        : 'Silt stayed in the reeds';
    $('sweeps').textContent = `Swept back ${j[15]}×`;
    const hold = $('hold'),
      showHold = need > 0 && j[11] < 0;
    hold.hidden = !showHold;
    $('hint').textContent = showHold
      ? 'Stay inside the orange ring until it fills. Tap inside the ring to drift there.'
      : 'Next: swim to the dashed ring. Tap the water to swim there; hold to keep swimming.';
    if (showHold)
      hold.textContent = `${j[10] === 1 ? 'Weir: hold in the ring till the lip fills' : 'Hold in the ring beside Silt'} · ${Math.ceil(need - held)} s`;
    const banner = $('banner');
    banner.hidden = !j[12] || j[27] === 1;
    const clearing = j[12] === 1 && j[27] !== 1;
    if (clearing && lastBanner !== 1) {
      cleared = {
        start: j[13],
        reach: j[10],
        x: j[0],
        y: j[1],
        spent: j[13] - reachStart,
        swept: j[15] - reachSweeps,
      };
      reachStart = j[13];
      reachSweeps = j[15];
    }
    if (!clearing) cleared = null;
    lastBanner = clearing ? 1 : j[12];
    // A scene that opens on the same mark goes first; the celebration plays when it closes (journey time is frozen meanwhile).
    if (cleared && j[11] < 0) drawCleared(cleared, j[13]);
    if (j[11] < 0 && j[10] < 5) drawGauge(j);
    banner.textContent = j[12] === 2 ? 'Swept back' : 'Reach cleared';
    banner.className = j[12] === 2 ? 'swept' : '';
  }
  /**
   * The whole pool answers a cleared reach: a wash of light, rings running out from Copperfin to the walls,
   * bubbles rising over the full width and the reach count, large, in the middle. With reduced motion the
   * wash and the count stay still for the same 1.5 s.
   * @param {{ start: number, reach: number, x: number, y: number, spent: number, swept: number }} c
   * @param {number} now journey time (s)
   */
  function drawCleared(c, now) {
    const age = Math.max(0, now - c.start),
      k = Math.min(1, age / 1.5),
      still = calm.matches;
    ctx.save();
    ctx.beginPath();
    ctx.rect(OX, OY, S, S);
    ctx.clip();
    ctx.fillStyle = `rgba(180, 226, 195, ${(still ? 0.18 : 0.32 * (1 - k)).toFixed(3)})`;
    ctx.fillRect(OX, OY, S, S);
    if (!still) {
      const x = PX(c.x),
        y = PY(c.y);
      for (let ring = 0; ring < 4; ring++) {
        const r = (age * 1.1 - ring * 0.12) * S;
        if (r <= 0) continue;
        ctx.strokeStyle = `rgba(237, 177, 110, ${Math.max(0, 0.85 - k).toFixed(3)})`;
        ctx.lineWidth = (6 - ring) * dpr;
        ctx.beginPath();
        ctx.arc(x, y, r, 0, Math.PI * 2);
        ctx.stroke();
      }
      // 48 bubbles spread over the full width; each column has its own speed and size (no random numbers).
      for (let b = 0; b < 48; b++) {
        const u = ((b * 37) % 48) / 48,
          speed = 0.55 + ((b * 13) % 7) / 10,
          bx = OX + (u + 0.01 * Math.sin(age * 6 + b)) * S,
          by = OY + S * (1.05 - age * speed),
          br = (3 + ((b * 5) % 6)) * dpr;
        ctx.strokeStyle = `rgba(229, 238, 232, ${Math.max(0, 0.9 - k * 0.8).toFixed(3)})`;
        ctx.lineWidth = 1.5 * dpr;
        ctx.beginPath();
        ctx.arc(bx, by, br, 0, Math.PI * 2);
        ctx.stroke();
      }
    }
    ctx.restore();
    const pop = still ? 1 : Math.min(1, 0.6 + age * 3),
      big = Math.round(S * 0.16 * pop),
      alpha = still ? 1 : Math.min(1, (1.5 - age) / 0.4);
    ctx.save();
    ctx.globalAlpha = Math.max(0, alpha);
    label(`${Math.min(5, c.reach)} / 5`, OX + S / 2, OY + S * 0.42, big, '#e5eee8', '#071c29');
    label(
      `✓ ${t('cleared.reach')}`,
      OX + S / 2,
      OY + S * 0.56,
      Math.max(Math.round(18 * dpr), Math.round(S * 0.045)),
      '#edb16e',
      '#071c29',
    );
    // #71 (A3): what this reach took, from the journey clock and the C sweep count.
    label(
      t('cleared.spent').replace('{s}', c.spent.toFixed(1)).replace('{n}', String(c.swept)),
      OX + S / 2,
      OY + S * 0.64,
      Math.max(Math.round(15 * dpr), Math.round(S * 0.032)),
      '#e5eee8',
      '#071c29',
    );
    ctx.restore();
  }
  /**
   * #70 (A2): one corner of the pool (bottom right, where no mark sits) shows the swim in progress from the
   * C values only: the five reaches and the marks of this one, the stamina ring (|| when winded), and an arrow
   * from Copperfin to the next mark with its distance in domain units. It fades when Copperfin swims under it.
   * @param {Float32Array} j jw_state()
   */
  function drawGauge(j) {
    const w = S * 0.36,
      h = S * 0.17,
      x0 = OX + S - w - S * 0.02,
      y0 = OY + S - h - S * 0.02,
      under = j[0] > 0.66 && j[1] < 0.22;
    ctx.save();
    ctx.globalAlpha = under ? 0.35 : 1;
    ctx.fillStyle = '#071c29cc';
    ctx.strokeStyle = '#b4e2c366';
    ctx.lineWidth = dpr;
    ctx.beginPath();
    ctx.roundRect(x0, y0, w, h, 10 * dpr);
    ctx.fill();
    ctx.stroke();
    // Stamina: a ring that empties; copper below a fifth, two bars inside when winded.
    const level = Math.max(0, Math.min(1, j[8] / j[9])),
      r = h * 0.34,
      cx = x0 + h * 0.5,
      cy = y0 + h * 0.5;
    ctx.lineWidth = r * 0.32;
    ctx.strokeStyle = '#31505a';
    ctx.beginPath();
    ctx.arc(cx, cy, r, 0, Math.PI * 2);
    ctx.stroke();
    ctx.strokeStyle = j[21] || j[8] < 0.2 * j[9] ? '#edb16e' : '#b4e2c3';
    ctx.beginPath();
    ctx.arc(cx, cy, r, -Math.PI / 2, -Math.PI / 2 + level * Math.PI * 2);
    ctx.stroke();
    const px = Math.max(Math.round(15 * dpr), Math.round(h * 0.17));
    if (j[21]) {
      ctx.fillStyle = '#edb16e';
      ctx.fillRect(cx - r * 0.32, cy - r * 0.4, r * 0.2, r * 0.8);
      ctx.fillRect(cx + r * 0.12, cy - r * 0.4, r * 0.2, r * 0.8);
    } else label(`${Math.round(level * 100)}%`, cx, cy, px, '#e5eee8');
    // Reaches: five dots, cleared ones filled; under them the marks of this reach.
    const left = x0 + h,
      span = w - h - h * 0.18;
    for (let k = 0; k < 5; k++) {
      ctx.beginPath();
      ctx.arc(left + (k + 0.5) * (span / 5), y0 + h * 0.24, h * 0.07, 0, Math.PI * 2);
      if (k < j[10]) {
        ctx.fillStyle = '#b4e2c3';
        ctx.fill();
      } else {
        ctx.strokeStyle = k === j[10] ? '#edb16e' : '#a4bbb9';
        ctx.lineWidth = 2 * dpr;
        ctx.stroke();
      }
    }
    for (let k = 0; k < j[25]; k++) {
      ctx.fillStyle = k < j[26] ? '#edb16e' : '#31505a';
      ctx.fillRect(
        left + k * (span / j[25]) + 2 * dpr,
        y0 + h * 0.42,
        span / j[25] - 4 * dpr,
        4 * dpr,
      );
    }
    // The next mark: an arrow from Copperfin's bearing to it, and the distance in domain units.
    const dx = j[16] - j[0],
      dy = j[17] - j[1],
      dist = Math.hypot(dx, dy),
      ax = left + h * 0.22,
      ay = y0 + h * 0.72,
      a = Math.atan2(-dy, dx);
    ctx.save();
    ctx.translate(ax, ay);
    ctx.rotate(a);
    ctx.fillStyle = '#edb16e';
    ctx.beginPath();
    ctx.moveTo(h * 0.16, 0);
    ctx.lineTo(-h * 0.1, -h * 0.1);
    ctx.lineTo(-h * 0.04, 0);
    ctx.lineTo(-h * 0.1, h * 0.1);
    ctx.closePath();
    ctx.fill();
    ctx.restore();
    label(dist.toFixed(2), left + span * 0.6, ay, px, '#e5eee8');
    if (j[21]) label(t('gauge.winded'), cx, y0 - px * 0.8, px, '#edb16e', '#071c29');
    ctx.restore();
  }
  /** @param {HTMLImageElement} img */
  function drawCover(img) {
    const k = Math.max(W / img.naturalWidth, H / img.naturalHeight),
      w = img.naturalWidth * k,
      h = img.naturalHeight * k;
    ctx.drawImage(img, (W - w) / 2, (H - h) / 2, w, h);
  }
  function draw() {
    fit();
    drawnTexts.length = 0;
    const s = state(),
      f = field();
    ctx.fillStyle = '#10313d';
    ctx.fillRect(0, 0, W, H);
    if (artwork[1]) drawCover(pond);
    ctx.fillStyle = mode === 'title' ? '#071c2940' : '#071c2988';
    ctx.fillRect(0, 0, W, H);
    if (mode !== 'title' && W !== H) {
      // Outside the unit-square pool: the bank, darker, with the pool's edge drawn.
      ctx.fillStyle = '#04121899';
      ctx.fillRect(0, 0, W, OY);
      ctx.fillRect(0, OY + S, W, H - OY - S);
      ctx.fillRect(0, OY, OX, S);
      ctx.fillRect(OX + S, OY, W - OX - S, S);
      ctx.strokeStyle = '#d7eae466';
      ctx.lineWidth = dpr;
      ctx.strokeRect(OX + 0.5, OY + 0.5, S - 1, S - 1);
    }
    const range = Math.max(1, s[11]) * 0.5;
    if (mode !== 'title' && $as('vorticity', HTMLInputElement).checked) {
      for (let j = 0; j < 48; j++)
        for (let i = 0; i < 48; i++) {
          const w = f[(j * 48 + i) * 3],
            p = ((47 - j) * 48 + i) * 4,
            strength = Math.abs(Math.tanh(w / range));
          const color = w >= 0 ? [255, 174, 91] : [82, 157, 255];
          pixels.data[p] = color[0];
          pixels.data[p + 1] = color[1];
          pixels.data[p + 2] = color[2];
          pixels.data[p + 3] = strength * 235;
        }
      hctx.putImageData(pixels, 0, 0);
      ctx.imageSmoothingEnabled = true;
      ctx.drawImage(heat, OX, OY, S, S);
      // Signs identify extrema independently of colour (clockwise is negative).
      for (const sign of [-1, 1]) {
        let best = -1,
          peak = 0.2;
        for (let i = 0; i < 48 * 48; i++)
          if (f[i * 3] * sign > peak) {
            best = i;
            peak = f[i * 3] * sign;
          }
        if (best >= 0)
          label(
            sign > 0 ? '+' : '−',
            PX(((best % 48) + 0.5) / 48),
            PY((Math.floor(best / 48) + 0.5) / 48),
            Math.round(18 * dpr),
            '#fff',
            '#092330',
          );
      }
    }
    if (mode !== 'title' && $as('arrows', HTMLInputElement).checked) {
      ctx.strokeStyle = '#d7eae4b0';
      ctx.lineWidth = dpr;
      for (let j = 2; j < 48; j += 3)
        for (let i = 2; i < 48; i += 3) {
          const k = (j * 48 + i) * 3,
            u = f[k + 1],
            v = f[k + 2],
            speed = Math.hypot(u, v);
          if (speed < 0.003) continue;
          const len = (Math.min(18, speed * 100) * S) / 720,
            dx = (u / speed) * len,
            dy = (-v / speed) * len;
          const x = PX((i + 0.5) / 48),
            y = PY((j + 0.5) / 48);
          ctx.beginPath();
          ctx.moveTo(x - dx / 2, y - dy / 2);
          ctx.lineTo(x + dx / 2, y + dy / 2);
          ctx.lineTo(x + dx / 2 - dx * 0.3 - dy * 0.2, y + dy / 2 - dy * 0.3 + dx * 0.2);
          ctx.stroke();
        }
    }
    if (mode === 'journey') drawJourney();
    if (mode !== 'title' && trail.length) {
      ctx.strokeStyle = '#d0e5d366';
      ctx.lineWidth = dpr;
      ctx.setLineDash([2 * dpr, 7 * dpr]);
      ctx.beginPath();
      trail.forEach(([x, y], i) => {
        if (i) ctx.lineTo(PX(x), PY(y));
        else ctx.moveTo(PX(x), PY(y));
      });
      ctx.stroke();
      ctx.setLineDash([]);
    }
    if (mode !== 'title' && aim.active) {
      ctx.strokeStyle = '#ffffffaa';
      ctx.lineWidth = 1.5 * dpr;
      ctx.beginPath();
      ctx.arc(PX(aim.x), PY(aim.y), 10 * dpr, 0, Math.PI * 2);
      ctx.stroke();
    }
    if (mode !== 'title' && $as('disc', HTMLInputElement).checked) {
      ctx.strokeStyle = '#fff';
      ctx.lineWidth = 1.5 * dpr;
      ctx.beginPath();
      ctx.arc(PX(s[0]), PY(s[1]), s[10] * S, 0, Math.PI * 2);
      ctx.stroke();
    }
    if (mode === 'title') drawFish(W - S * 0.25, H - S * 0.13, s[2], S * 0.305, s[9], s[5] > 0);
    else drawFish(PX(s[0]), PY(s[1]), s[2], s[10] * S * 5, s[9], s[5] > 0);
    $('clock').textContent = `${s[9].toFixed(2)} s`;
    $('status').textContent = t(
      mode === 'title'
        ? 'status.title'
        : paused
          ? 'status.paused'
          : mode === 'demo'
            ? 'status.demo'
            : mode === 'journey'
              ? 'status.journey'
              : 'status.swim',
    );
    $('speed').textContent = s[3].toFixed(3);
    $('re').textContent = s[4].toFixed(1);
    $('vort').textContent = s[11].toFixed(2);
    $('scale').textContent = `ω ±${range.toFixed(2)} s⁻¹ · ${t('legend.auto')}`;
    // The stroke state leads with a mark (■ ready, ‖ paused, ≋ stroking, → coasting) so it reads without the word.
    $('stroke-state').textContent =
      mode === 'title'
        ? `■ ${t('stroke.ready')}`
        : paused
          ? `‖ ${t('stroke.paused')}`
          : s[5] > 0
            ? `≋ ${t('stroke.on')}`
            : `→ ${t('stroke.off')}`;
    $('energy').textContent = tf('notes.energy', {
      e: s[7].toExponential(2),
      d: s[8].toExponential(2),
    });
    const armed = mode === 'journey' && performance.now() < resetArmed,
      reset = $('reset');
    reset.classList.toggle('confirm', armed);
    if (mode !== 'title')
      reset.textContent = armed
        ? 'Tap again to restart'
        : mode === 'journey'
          ? 'Start the journey again'
          : t('tool.reset');
    chart.clearRect(0, 0, 280, 68);
    chart.strokeStyle = '#31505a';
    chart.beginPath();
    chart.moveTo(0, 64);
    chart.lineTo(280, 64);
    chart.stroke();
    if (speeds.length) {
      const peak = Math.max(0.4, ...speeds.map((p) => p[1]));
      chart.strokeStyle = '#b4e2c3';
      chart.lineWidth = 1.8;
      chart.beginPath();
      speeds.forEach(([t, v], i) => {
        const x = ((t - Math.max(0, s[9] - 20)) / 20) * 280,
          y = 62 - (v / peak) * 54;
        i ? chart.lineTo(x, y) : chart.moveTo(x, y);
      });
      chart.stroke();
    }
  }
  // ---------------------------------------------------------------- music (docs/bgm.md)
  // Ballad on the title and in free swimming, a pulse track while swimming the Upstream reaches,
  // quiet music under a scene and its own track for the ending. Nothing loads before the first press.
  const music = new BgmPlayer();
  const muteButton = $as('mute', HTMLButtonElement);
  let muted = false;
  /** @param {boolean} value */
  function setMuted(value) {
    muted = value;
    muteButton.setAttribute('aria-pressed', String(muted));
    muteButton.setAttribute('aria-label', t(muted ? 'music.play' : 'music.mute'));
    muteButton.title = t(muted ? 'music.offTitle' : 'music.onTitle');
  }
  muteButton.onclick = () => setMuted(!muted);
  // ---------------------------------------------------------------- language (docs/i18n.md)
  // Chosen once per load (?lang=, then the browser); the header button switches it for this tab only.
  const langButton = $as('lang', HTMLButtonElement);
  onLang((next) => {
    langButton.lang = next === 'ja' ? 'en' : 'ja';
    // Words set only when their state changes are set again in the new language.
    setMuted(muted);
    $('pause').textContent = paused ? `▶ ${t('tool.resume')}` : `‖ ${t('tool.pause')}`;
  });
  langButton.onclick = () => setLang(lang() === 'ja' ? 'en' : 'ja');
  setLang(pickLang(location.search, navigator.languages ?? [navigator.language]));
  window.addEventListener('pointerdown', () => music.unlock(), true);
  window.addEventListener(
    'keydown',
    (e) => {
      music.unlock();
      if (e.key.toLowerCase() === 'm' && !e.repeat) setMuted(!muted);
    },
    true,
  );
  const musicCue = () => {
    const j = journeyState(),
      id = mode === 'journey' && j[11] >= 0 ? SCENES[j[11]] : null;
    return cue({ mode, scene: id, heavy: Boolean(id && STORY[id].heavy), paused });
  };
  // Read-only diagnostics used by smoke checks; no path to change simulation state.
  Object.defineProperty(window, 'swimmerView', {
    get: () => {
      const j = journeyState();
      return {
        mode,
        paused,
        art: [...artwork],
        state: [...state()],
        held: [...keyboard, ...pointers.values()],
        trail: trail.length,
        aim: aim.active,
        journey: {
          scene: j[11] >= 0 ? SCENES[j[11]] : null,
          reach: j[10],
          banner: j[12],
          bannerShown: !$('banner').hidden && mode === 'journey',
          cleared: cleared ? cleared.reach : 0,
          stamina: j[8],
          staminaMax: j[9],
          mark: [j[16], j[17]],
          time: j[13],
          sweeps: j[15],
          silt: j[20],
          route: j[18],
          stay: j[19],
          ending: j[22],
          loud: j[24],
          hold: [j[30], j[31]],
          heavy: heavyLog.map((h) => ({ ...h })),
          sceneText: sceneBox.hidden ? '' : $('scene-text').textContent,
        },
        music: { cue: musicCue(), ...music.state() },
      };
    },
  });
  // Shared playability-gate hook (read-only): where things are on the canvas, in canvas pixels, and what the first goal is.
  /** @param {Element} el */
  const centreOf = (el) => {
    const r = el.getBoundingClientRect(),
      c = canvas.getBoundingClientRect();
    return {
      x: ((r.left + r.width / 2 - c.left) / c.width) * W,
      y: ((r.top + r.height / 2 - c.top) / c.height) * H,
    };
  };
  window.__tmGate = {
    version: 1,
    lang: () => lang(),
    get logical() {
      return { w: W, h: H };
    },
    scene: () =>
      mode === 'title'
        ? 'title'
        : mode !== 'journey'
          ? mode
          : journeyState()[11] >= 0
            ? `scene:${SCENES[journeyState()[11]]}`
            : paused
              ? 'paused'
              : 'play',
    // The first goal: the first reach of Upstream cleared (the outlet pool swum to its mark).
    goal: () => mode === 'journey' && journeyState()[10] >= 1,
    texts: () => drawnTexts.map((t) => ({ ...t })),
    targets: () => [],
    player: () => {
      const s = state();
      return { x: PX(s[0]), y: PY(s[1]) };
    },
    // Where a player who reads the screen would tap next: the story button, the scene's first answer, or the dashed ring.
    hint: () => {
      if (mode === 'title') return centreOf($('upstream'));
      if (mode !== 'journey') return centreOf($('story'));
      const j = journeyState();
      if (j[11] >= 0) {
        const first = $('scene-options').firstElementChild;
        return first ? centreOf(first) : null;
      }
      if (paused) return { x: W / 2, y: H / 2 };
      return { x: PX(j[16]), y: PY(j[17]) };
    },
  };
  /** @param {number} now */
  function frame(now) {
    const delta = Math.min(0.1, Math.max(0, (now - last) / 1000));
    last = now;
    if (mode !== 'title' && !paused && sceneBox.hidden) {
      accumulator += delta;
      while (accumulator >= 0.02) {
        const t = state()[9];
        let turn = Number(control('left')) - Number(control('right')),
          stroke = control('stroke');
        if (mode === 'demo') {
          turn = t < 7 ? 0.5 : -0.5;
          stroke = t % 2.4 < 0.5;
        } else if (aim.active && !control('left') && !control('right') && !stroke)
          [turn, stroke] = aimControls();
        if (mode === 'journey') mod._jw_step(turn, Number(stroke));
        else mod._view_step(turn, Number(stroke));
        accumulator -= 0.02;
        const s = state(),
          sample = Math.floor((s[9] + 0.001) * 5);
        if (sample !== previousSample) {
          previousSample = sample;
          trail.push([s[0], s[1]]);
          speeds.push([s[9], s[3]]);
          if (trail.length > 160) trail.shift();
          while (speeds.length && s[9] - speeds[0][0] > 20) speeds.shift();
        }
        if (mode === 'journey' && journeyState()[11] >= 0) {
          accumulator = 0;
          trail.length = 0;
          showScene();
          break;
        }
      }
    }
    music.set(musicCue(), muted);
    draw();
    requestAnimationFrame(frame);
  }
  requestAnimationFrame(frame);
})();

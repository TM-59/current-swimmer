import { BgmPlayer, cue } from './bgm.js';
import { icons, text } from './help_text.js';
import { lang, onLang, pickLang, setLang, t, tf } from './i18n.js';
import { mountRecords } from './records.js';

// Words for "Upstream". The scenes open where the C journey (src/journey.c) says; the text lives here.
/**
 * A line of a scene: who speaks (a name key of web/i18n.js, '' for narration) and the words' table key, or a
 * function of the two choices that returns the key.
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
      ['', 'story.outlet.0'],
      ['name.silt', 'story.outlet.1'],
      ['name.silt', 'story.outlet.2'],
      ['name.copperfin', 'story.outlet.3'],
      ['', 'story.outlet.4'],
    ],
    options: ['story.outlet.opt0'],
  },
  culvert: {
    lines: [
      ['', 'story.culvert.0'],
      ['name.silt', 'story.culvert.1'],
      ['name.silt', 'story.culvert.2'],
      ['name.copperfin', 'story.culvert.3'],
    ],
    options: ['story.culvert.opt0', 'story.culvert.opt1'],
  },
  eddy: {
    lines: [
      [
        '',
        /** @param {number} route */
        (route) => (route === 1 ? 'story.eddy.0ditch' : 'story.eddy.0pipe'),
      ],
      ['', 'story.eddy.1'],
      ['name.silt', 'story.eddy.2'],
      ['name.copperfin', 'story.eddy.3'],
    ],
    options: ['story.eddy.opt0'],
  },
  warm: {
    lines: [
      ['name.copperfin', 'story.warm.0'],
      ['', 'story.warm.1'],
    ],
    options: ['story.warm.opt0'],
  },
  taste: {
    lines: [
      ['name.silt', 'story.taste.0'],
      ['name.silt', 'story.taste.1'],
      ['name.silt', 'story.taste.2'],
      ['name.copperfin', 'story.taste.3'],
      ['name.silt', 'story.taste.4'],
    ],
    options: ['story.taste.opt0'],
  },
  reeds: {
    heavy: true,
    lines: [
      ['', 'story.reeds.0'],
      ['name.silt', 'story.reeds.1'],
      ['name.silt', 'story.reeds.2'],
      ['name.copperfin', 'story.reeds.3'],
      ['name.silt', 'story.reeds.4'],
    ],
    options: ['story.reeds.opt0', 'story.reeds.opt1'],
  },
  surge: {
    heavy: true,
    lines: [
      ['', 'story.surge.0'],
      ['', 'story.surge.1'],
      ['name.copperfin', 'story.surge.2'],
      [
        '',
        /**
         * @param {number} _route
         * @param {number} stay
         */
        (_route, stay) => (stay === 1 ? 'story.surge.3left' : 'story.surge.3stayed'),
      ],
    ],
    options: ['story.surge.opt0'],
  },
  spring: {
    endings: [
      [
        ['', 'story.spring.cold'],
        ['', 'story.spring.stay1'],
        ['', 'story.spring.stay2'],
        ['', 'story.spring.stay3'],
      ],
      [
        ['', 'story.spring.cold'],
        ['', 'story.spring.left1'],
        ['', 'story.spring.left2'],
        ['', 'story.spring.left3'],
      ],
    ],
    options: ['story.spring.opt0'],
  },
};
const SCENES = ['outlet', 'culvert', 'eddy', 'warm', 'taste', 'reeds', 'surge', 'spring'];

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
  // #72 (B1): the first swim of this page load teaches the controls one at a time, waiting for the player's own
  // input each time: turn left, turn right, stroke, then tap the water. The inputs drive the C physics as always;
  // the lesson only watches them. Read for this page load only (no storage). Skip ends it.
  const COACH = /** @type {const} */ (['left', 'right', 'stroke', 'tap']);
  const coach = { step: -1, done: false };
  const coachBox = $('coach');
  // #73 (B2): a short note the first time something new appears in Upstream (the ring, a hold ring, being winded
  // and getting the breath back), shown after the first-swim lesson. Each note ends on the state it explains or on
  // the player's own stroke; it only reads jw_state, so the sluice, the stamina and the scenes stay as they are.
  // Read for this page load only. The first two-way choice gets its own line in the scene box (see showScene).
  const note = { id: /** @type {string | null} */ (null), from: 0, at: 0, read: new Set() };
  // #74 (B3): free swimming notes once that the side panel shows measurements with units, not a score.
  const NOTE_ORDER = /** @type {const} */ (['winded', 'rested', 'hold', 'ring', 'measure']);
  /** @type {Record<string, { mode: string, when: (j: Float32Array) => boolean, done: (j: Float32Array) => boolean }>} */
  const NOTES = {
    winded: { mode: 'journey', when: (j) => j[21] === 1, done: (j) => j[21] === 0 },
    rested: {
      mode: 'journey',
      when: (j) => note.read.has('winded') && j[21] === 0,
      done: () => control('stroke') && state()[9] - note.at > 0.5,
    },
    hold: { mode: 'journey', when: (j) => j[31] > 0, done: (j) => j[31] === 0 },
    ring: { mode: 'journey', when: (j) => j[10] < 5, done: (j) => j[10] > note.from },
    measure: { mode: 'swim', when: () => true, done: () => false },
  };
  const lessonOn = () =>
    coach.step >= 0 && !coach.done && mode !== 'title' && mode !== 'demo' && sceneBox.hidden;
  function noteTick() {
    if ((mode !== 'journey' && mode !== 'swim') || lessonOn() || coach.step < 0) return;
    const j = journeyState();
    if (mode === 'journey' && j[11] >= 0) return;
    if (note.id && NOTES[note.id].done(j)) {
      note.read.add(note.id);
      note.id = null;
    }
    const pick =
      NOTE_ORDER.find(
        (n) => NOTES[n].mode === mode && !note.read.has(n) && (n === note.id || NOTES[n].when(j)),
      ) ?? null;
    if (pick === note.id) return;
    note.id = pick;
    note.from = j[10];
    note.at = state()[9];
    paintCoach();
  }
  function paintCoach() {
    const on = lessonOn();
    const noteOn =
      !on && note.id !== null && NOTES[note.id].mode === mode && sceneBox.hidden === true;
    coachBox.hidden = !on && !noteOn;
    coachBox.classList.toggle('note', noteOn);
    // Upstream's corner gauge sits at the lower right of the pool; the box keeps to the left of it.
    coachBox.classList.toggle('journey', mode === 'journey');
    for (const b of document.querySelectorAll('[data-control]'))
      if (b instanceof HTMLElement)
        b.classList.toggle('coach-target', on && b.dataset.control === COACH[coach.step]);
    for (const b of document.querySelectorAll('[data-note]'))
      if (b instanceof HTMLElement)
        b.classList.toggle(
          'coach-target',
          noteOn && (b.dataset.note ?? '').split(' ').includes(note.id ?? ''),
        );
    $('coach-skip').textContent = t(noteOn ? 'note.ok' : 'coach.skip');
    if (noteOn) {
      $('coach-step').textContent = t(`note.${note.id}`);
      $('coach-steps').replaceChildren();
      return;
    }
    if (!on) return;
    $('coach-step').textContent = t(`coach.${COACH[coach.step]}`);
    $('coach-steps').replaceChildren(
      ...COACH.map((name, i) => {
        const li = document.createElement('li');
        li.textContent = `${i < coach.step ? '✓' : i === coach.step ? '▶' : '·'} ${t(`coach.short.${name}`)}`;
        li.className = i < coach.step ? 'done' : i === coach.step ? 'now' : '';
        return li;
      }),
    );
  }
  /** @param {string} name the input just seen */
  function coachSaw(name) {
    if (coach.done || coach.step < 0 || COACH[coach.step] !== name) return;
    coach.step++;
    if (coach.step >= COACH.length) coach.done = true;
    paintCoach();
  }
  $('coach-skip').onclick = () => {
    if (lessonOn()) coach.done = true;
    else if (note.id) {
      note.read.add(note.id);
      note.id = null;
    }
    paintCoach();
  };
  // #75 (B4): the how-to page re-reads every lesson (the B1 steps, the B2 notes, the B3 readings) at any time.
  // Practising again restarts the B1 lesson in free swimming only, so practice never feeds the Upstream journey.
  // The page pauses the water while it is open. Nothing is stored.
  const howto = $as('howto', HTMLDialogElement);
  let pausedForHowto = false;
  /** @type {[string, string[]][]} */
  const HOWTO = [
    ['howto.first', COACH.map((n) => `coach.${n}`)],
    ['howto.upstream', ['note.ring', 'note.hold', 'note.winded', 'note.rested', 'note.choice']],
    ['howto.readings', ['note.measure', 'wake.guide.solver']],
  ];
  function paintHowto() {
    $('howto-body').replaceChildren(
      ...HOWTO.map(([head, keys]) => {
        const section = document.createElement('section');
        const h = document.createElement('h3');
        h.textContent = t(head);
        const list = document.createElement('ol');
        list.append(
          ...keys.map((key) => {
            const li = document.createElement('li');
            li.textContent = t(key);
            return li;
          }),
        );
        section.append(h, list);
        return section;
      }),
    );
    const inJourney = mode === 'journey';
    $('howto-note').hidden = !inJourney;
    $('howto-note').textContent = t('howto.journey');
  }
  $('howto-open').onclick = () => {
    pausedForHowto = mode !== 'title' && !paused;
    if (pausedForHowto) setPaused(true);
    paintHowto();
    howto.showModal();
  };
  howto.addEventListener('close', () => {
    if (pausedForHowto) setPaused(false);
    pausedForHowto = false;
  });
  $('howto-close').onclick = () => howto.close();
  $('howto-practise').onclick = () => {
    coach.step = 0;
    coach.done = false;
    pausedForHowto = false;
    howto.close();
    begin('swim');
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
    $('reset').textContent = t(next === 'journey' ? 'tool.restartJourney' : 'tool.reset');
    showScene();
    note.id = null;
    if (!coach.done && next !== 'demo') coach.step = Math.max(0, coach.step);
    paintCoach();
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
      paintCoach();
      return;
    }
    const id = SCENES[index],
      s = STORY[id],
      route = j[18],
      stay = j[19];
    const lines = s.endings ? s.endings[j[22] === 1 ? 1 : 0] : s.lines;
    clearInput();
    sceneBox.hidden = false;
    paintCoach();
    sceneBox.className = s.heavy ? 'heavy' : s.endings ? 'ending' : '';
    sceneBox.dataset.scene = id;
    if (s.heavy) heavyLog.push({ id, banner: j[12], loud: j[24] });
    const text = $('scene-text');
    text.replaceChildren(
      ...(lines ?? []).map(([who, words]) => {
        const p = document.createElement('p');
        // Lines and names are table keys (story.*, name.*); t() gives a line without a key back as it is.
        const said = t(typeof words === 'function' ? words(route, stay) : words);
        if (who) {
          const b = document.createElement('b');
          b.textContent = t(who);
          p.append(b, ' ', said);
        } else {
          p.className = 'narration';
          p.textContent = said;
        }
        return p;
      }),
    );
    if (s.endings) text.append(summary(j));
    // #73 (B2): the first two-way choice of this page load says that nothing is picked for the player.
    if (s.options.length > 1 && !note.read.has('choice')) {
      const tip = document.createElement('p');
      tip.className = 'scene-tip';
      tip.textContent = t('note.choice');
      text.append(tip);
    }
    const choices = $('scene-options');
    choices.replaceChildren(
      ...s.options.map((label, option) => {
        const b = document.createElement('button');
        b.textContent = t(label);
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
    if (STORY[SCENES[j[11]]].options.length > 1) note.read.add('choice');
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
    if (howto.open) return;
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
    $('reach').textContent = tf('hud.reach', {
      n: String(Math.min(5, reach + 1)),
      name: t(`reach.${reach}`),
    });
    const level = Math.max(0, Math.min(1, j[8] / 1.5));
    $('stamina-fill').style.width = `${level * 100}%`;
    $('stamina-fill').classList.toggle('low', j[8] < 0.2 * j[9]);
    $('stamina-label').textContent = j[21]
      ? t('gauge.winded')
      : `${Math.round((j[8] / j[9]) * 100)} %`;
    $('silt').textContent = t(
      j[20] ? 'hud.siltWith' : need > 0 ? 'hud.siltBeside' : 'hud.siltStayed',
    );
    $('sweeps').textContent = tf('hud.sweeps', { n: String(j[15]) });
    const hold = $('hold'),
      showHold = need > 0 && j[11] < 0;
    hold.hidden = !showHold;
    $('hint').textContent = t(showHold ? 'hud.hintHold' : 'hud.hintNext');
    if (showHold)
      hold.textContent = tf('hud.holdLeft', {
        what: t(j[10] === 1 ? 'hud.holdWeir' : 'hud.holdSilt'),
        s: String(Math.ceil(need - held)),
      });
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
    banner.textContent = t(j[12] === 2 ? 'banner.swept' : 'banner.cleared');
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
      reset.textContent = t(
        armed ? 'tool.confirmRestart' : mode === 'journey' ? 'tool.restartJourney' : 'tool.reset',
      );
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
    // The wake page opens in the same language (#80); nothing is saved.
    const wakeLink = document.querySelector('.pool-link a');
    if (wakeLink instanceof HTMLAnchorElement) wakeLink.href = `wake.html?lang=${next}`;
    // Words set only when their state changes are set again in the new language.
    setMuted(muted);
    paintCoach();
    if (howto.open) paintHowto();
    if (!sceneBox.hidden) {
      // Repaint the open scene in the new language without logging it again as a newly opened scene.
      const logged = heavyLog.length;
      shownScene = -2;
      showScene();
      heavyLog.length = logged;
    }
    $('pause').textContent = paused ? `▶ ${t('tool.resume')}` : `‖ ${t('tool.pause')}`;
    records.refresh();
  });
  const records = mountRecords({
    getLang: () => lang(),
    welcomeEl: $('welcome'),
    artEl: $('welcome-art'),
    artNextEl: $('welcome-art-next'),
    stageNoteEl: $('welcome-stage-note'),
    buttons: [$as('records', HTMLButtonElement), $as('records-welcome', HTMLButtonElement)],
  });
  Object.defineProperty(window, 'recordsView', { get: () => records.view() });
  function syncRecords() {
    const s = state();
    const j = journeyState();
    records.sync({
      mode,
      pool:
        mode === 'swim' || mode === 'demo'
          ? { time: s[9], speed: s[3], re: s[4], thrust: s[5], vort: s[11] }
          : null,
      journey:
        mode === 'journey' ? { reach: j[10], route: j[18], ending: j[22], sweeps: j[15] } : null,
    });
  }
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
          winded: j[21],
          heavy: heavyLog.map((h) => ({ ...h })),
          sceneText: sceneBox.hidden ? '' : $('scene-text').textContent,
        },
        music: { cue: musicCue(), ...music.state() },
      };
    },
  });
  // How to play: help.js draws the page (a shared file, copied unchanged), help_text.js has its words. The
  // water waits while the page is open and goes on afterwards.
  let flowing = false;
  const onScreen = (/** @type {string} */ id) => {
    const r = $(id).getBoundingClientRect();
    return r.width > 0 && r.top >= 0 && r.bottom <= innerHeight;
  };
  const help = window.TmHelp.mount({
    text,
    icons,
    lang,
    setLang,
    button: () => $(onScreen('help') ? 'help' : 'help-pool'),
    pause: (on) => {
      if (on) flowing = mode !== 'title' && !paused;
      if (flowing) setPaused(on);
    },
    place: () => [mode, journeyState()[10], journeyState()[11], lang()],
    clock: () => (mode === 'journey' ? journeyState()[13] : state()[9]),
    play: () => {
      begin('journey');
      answer(0);
    },
    extra: [
      {
        text: { ja: '手順の札をもう一度見る', en: 'See the step-by-step cards again' },
        run: () => $('howto-open').click(),
      },
    ],
  });
  for (const id of ['help', 'help-pool']) $(id).onclick = help.open;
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
        if (mode !== 'demo') {
          if (control('left')) coachSaw('left');
          if (control('right')) coachSaw('right');
          if (control('stroke')) coachSaw('stroke');
          if (aim.dest || aim.held) coachSaw('tap');
        }
        if (mode === 'journey') mod._jw_step(turn, Number(stroke));
        else mod._view_step(turn, Number(stroke));
        accumulator -= 0.02;
        noteTick();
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
    syncRecords();
    draw();
    requestAnimationFrame(frame);
  }
  requestAnimationFrame(frame);
})();

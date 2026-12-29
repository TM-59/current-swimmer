// Behind a post (M2). Every number on this page is read from the C wake (src/wake.c via src/wake_web.c).
// Words come from web/i18n.js (#80, C5 of #36): ?lang= or the browser, and the header button for this tab.
import { lang, onLang, pickLang, setLang, t, tf } from './i18n.js';
import { recordWakePeriods } from './records.js';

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
  const CELLS = 6,
    BUDGET_MS = 10,
    MAX_STEPS = 12;
  /** @type {SwimmerModule} */
  let mod;
  try {
    mod = await createSwimmer();
  } catch (e) {
    $('wk-regime').textContent = t('wake.regime.load');
    console.error(e);
    return;
  }
  /** @type {(ptr: number, n: number) => Float32Array} */
  const floats = (ptr, n) => mod.HEAPF32.subarray(ptr / 4, ptr / 4 + n);
  /** @returns {WakeReadout} */
  const state = () => {
    const s = floats(mod._wv_state(), 15);
    return {
      t: s[0],
      re: s[1],
      cd: s[2],
      cl: s[3],
      st: s[4],
      cdMean: s[5],
      clAmp: s[6],
      periods: s[7],
      nx: s[8],
      ny: s[9],
      n: s[10],
      lr: s[11],
      div: s[12],
      from: s[13],
      sweeps: s[14],
    };
  };
  /** @param {number} re */
  const roshko = (re) => 0.212 * (1 - 21.2 / re);

  let paused = false;
  const paintPause = () => {
    $('wk-pause').textContent = paused ? `▶ ${t('tool.resume')}` : `‖ ${t('tool.pause')}`;
  };
  // Language (docs/i18n.md): the back link carries it to the pool page; nothing is saved.
  const langButton = $as('lang', HTMLButtonElement);
  onLang((next) => {
    langButton.lang = next === 'ja' ? 'en' : 'ja';
    $as('wk-back', HTMLAnchorElement).href = `index.html?lang=${next}`;
    paintPause();
  });
  langButton.onclick = () => setLang(lang() === 'ja' ? 'en' : 'ja');
  setLang(pickLang(location.search, navigator.languages ?? [navigator.language]));
  /** @param {number} re */
  function start(re) {
    $as('wk-re', HTMLInputElement).value = String(re);
    $('wk-re-out').textContent = String(re);
    if (mod._wv_init(re, CELLS)) {
      $('wk-regime').textContent = t('wake.regime.memory');
      return;
    }
    $('wk-fit').textContent = roshko(re).toFixed(3);
  }
  start(150);
  $('wk-re').addEventListener('input', () => {
    $('wk-re-out').textContent = $as('wk-re', HTMLInputElement).value;
  });
  $('wk-re').addEventListener('change', () => start(+$as('wk-re', HTMLInputElement).value));
  $('wk-pause').onclick = () => {
    paused = !paused;
    paintPause();
  };
  $('wk-restart').onclick = () => start(+$as('wk-re', HTMLInputElement).value);
  for (const re of [30, 100, 200]) $(`wk-preset-${re}`).onclick = () => start(re);

  // ------------------------------------------------------------- drawing
  const water = $as('wk-water', HTMLCanvasElement),
    wctx = context2d(water);
  const chart = $as('wk-forces', HTMLCanvasElement),
    cctx = context2d(chart);
  const off = document.createElement('canvas'),
    octx = context2d(off);
  /** @param {HTMLCanvasElement} canvas */
  function fit(canvas) {
    const r = canvas.getBoundingClientRect(),
      dpr = Math.min(2, window.devicePixelRatio || 1);
    const w = Math.max(1, Math.round(r.width * dpr)),
      h = Math.max(1, Math.round(r.height * dpr));
    if (canvas.width !== w || canvas.height !== h) {
      canvas.width = w;
      canvas.height = h;
    }
    return dpr;
  }
  /** @param {number} w */
  function colour(w) {
    const t = Math.tanh(w / 1.5),
      a = Math.abs(t);
    // orange for counter-clockwise, blue for clockwise, on the dark water of the pool page
    const to = t >= 0 ? [255, 170, 90] : [110, 180, 255],
      from = [18, 51, 62];
    return from.map((b, k) => b + (to[k] - b) * a);
  }
  /** @param {WakeReadout} s */
  function drawWater(s) {
    fit(water);
    const nx = s.nx,
      ny = s.ny,
      f = floats(mod._wv_field(), nx * ny);
    if (off.width !== nx || off.height !== ny) {
      off.width = nx;
      off.height = ny;
    }
    const img = octx.createImageData(nx, ny);
    for (let j = 0; j < ny; j++)
      for (let i = 0; i < nx; i++) {
        const c = colour(f[i + nx * j]),
          k = 4 * (i + nx * (ny - 1 - j));
        img.data[k] = c[0];
        img.data[k + 1] = c[1];
        img.data[k + 2] = c[2];
        img.data[k + 3] = 255;
      }
    octx.putImageData(img, 0, 0);
    wctx.imageSmoothingEnabled = true;
    wctx.drawImage(off, 0, 0, water.width, water.height);
    const sx = water.width / 16,
      sy = water.height / 8;
    wctx.fillStyle = '#0b1114';
    wctx.beginPath();
    wctx.ellipse(4 * sx, 4 * sy, 0.5 * sx, 0.5 * sy, 0, 0, 2 * Math.PI);
    wctx.fill();
    wctx.strokeStyle = '#e5eee8';
    wctx.lineWidth = Math.max(1, sx / 30);
    wctx.stroke();
  }
  function drawForces() {
    const dpr = fit(chart),
      W = chart.width,
      H = chart.height,
      n = mod._wv_trace_count();
    const tr = floats(mod._wv_trace(), 800),
      step = mod._wv_trace_dt();
    cctx.fillStyle = '#0a1f25';
    cctx.fillRect(0, 0, W, H);
    const lo = -1.2,
      hi = 2.6,
      left = 48 * dpr,
      right = 10 * dpr,
      top = 8 * dpr,
      bottom = 26 * dpr;
    /** @param {number} k */
    const X = (k) => left + ((W - left - right) * k) / 399;
    /** @param {number} v */
    const Y = (v) => top + ((H - top - bottom) * (hi - v)) / (hi - lo);
    cctx.font = `${14 * dpr}px system-ui, sans-serif`;
    cctx.fillStyle = '#a4bbb9';
    cctx.textAlign = 'right';
    cctx.textBaseline = 'middle';
    for (const v of [-1, 0, 1, 2]) {
      cctx.strokeStyle = v === 0 ? '#577179' : '#29464f';
      cctx.lineWidth = dpr;
      cctx.beginPath();
      cctx.moveTo(left, Y(v));
      cctx.lineTo(W - right, Y(v));
      cctx.stroke();
      cctx.fillText(String(v), left - 8 * dpr, Y(v));
    }
    cctx.textAlign = 'left';
    cctx.textBaseline = 'alphabetic';
    cctx.fillText(tf('wake.shown', { n: (n * step).toFixed(0) }), left, H - 6 * dpr);
    /** @type {[number, string][]} */
    const lines = [
      [400, '#ff8a65'],
      [0, '#9bc9ff'],
    ];
    for (const [offset, col] of lines) {
      cctx.strokeStyle = col;
      cctx.lineWidth = 2 * dpr;
      cctx.beginPath();
      for (let k = 0; k < n; k++) {
        const x = X(k + 400 - n),
          y = Y(tr[offset + k]);
        k ? cctx.lineTo(x, y) : cctx.moveTo(x, y);
      }
      cctx.stroke();
    }
  }
  /** @param {WakeReadout} s */
  function readouts(s) {
    $('wk-clock').textContent = `t = ${s.t.toFixed(1)} D/U · Re ${s.re.toFixed(0)}`;
    const measuring = s.t >= 20,
      shedding = s.periods > 0;
    $('wk-regime').textContent = t(
      !measuring
        ? 'wake.regime.until'
        : shedding
          ? 'wake.regime.shedding'
          : s.clAmp < 0.02
            ? 'wake.regime.steady'
            : 'wake.regime.settling',
    );
    $('wk-st').textContent = measuring && shedding ? s.st.toFixed(3) : '—';
    $('wk-cd').textContent = measuring ? s.cdMean.toFixed(2) : '—';
    $('wk-cl').textContent = measuring ? s.clAmp.toFixed(3) : '—';
    $('wk-lr').textContent = s.lr > 0 ? s.lr.toFixed(2) : '—';
    /** @param {number} v */
    const pos = (v) => `${Math.max(0, Math.min(100, ((v - 0.1) / 0.16) * 100))}%`;
    $('wk-mark-fit').style.left = pos(roshko(s.re));
    const mark = $('wk-mark-st');
    mark.hidden = !(measuring && shedding);
    if (!mark.hidden) mark.style.left = pos(s.st);
    const band = shedding && s.st >= 0.16 && s.st <= 0.22;
    $('wk-compare').textContent = !measuring
      ? t('wake.compare.wait')
      : shedding
        ? tf('wake.compare.shed', {
            st: s.st.toFixed(3),
            p: s.periods.toFixed(0),
            where: t(band ? 'wake.inside' : 'wake.outside'),
            pct: ((s.st / roshko(s.re) - 1) * 100).toFixed(0),
            cd: s.cdMean.toFixed(2),
          })
        : s.re < 47
          ? tf('wake.compare.attached', { lr: s.lr.toFixed(2) })
          : t('wake.compare.growing');
  }

  // ------------------------------------------------------------- loop and test hook
  /** @param {number} steps */
  function advance(steps) {
    mod._wv_step(steps);
  }
  window.wakeView = { state, advance, start, roshko };
  function frame() {
    if (!paused && !document.hidden) {
      const t0 = performance.now();
      let steps = 0;
      while (steps < MAX_STEPS && performance.now() - t0 < BUDGET_MS) {
        advance(1);
        steps++;
      }
    }
    const s = state();
    if (s.periods >= 1) recordWakePeriods(s.periods);
    drawWater(s);
    drawForces();
    readouts(s);
    requestAnimationFrame(frame);
  }
  requestAnimationFrame(frame);
})();

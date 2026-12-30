// Automated tests for Current Swimmer's Records catalog, redaction, persistence,
// 5-stage title progression, and real-WASM 100% (15/15) playthrough reachability.
// Run: node scripts/records-test.mjs
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { createRequire } from 'node:module';
import { join } from 'node:path';
import { fileURLToPath } from 'node:url';
import { RECORDS_I18N } from '../web/i18n.js';
import {
  CATALOG,
  cardCell,
  computePercent,
  computeTitleStage,
  createRecordsStore,
  parseStored,
  SEALED_CELL,
  STORAGE_KEY,
  TITLE_STAGES,
} from '../web/records.js';

const ROOT = join(fileURLToPath(new URL('.', import.meta.url)), '..');
const require = createRequire(import.meta.url);

function makeMemoryStorage(/** @type {Record<string, string>} */ initial = {}) {
  const map = new Map(Object.entries(initial));
  return {
    /** @param {string} k */
    getItem: (k) => (map.has(k) ? (map.get(k) ?? null) : null),
    /** @param {string} k @param {string} v */
    setItem: (k, v) => {
      map.set(k, v);
    },
  };
}

// 1. Catalog & localization completeness
assert.equal(CATALOG.length, 15, 'expected 15 records');
assert.equal(new Set(CATALOG.map((c) => c.id)).size, CATALOG.length, 'duplicate record ID');
assert.equal(TITLE_STAGES.length, 5, 'expected 5 evolving title stages');
for (const lang of /** @type {const} */ (['en', 'ja'])) {
  const dict = RECORDS_I18N[lang];
  assert(!('stages' in dict), `${lang}: unused stage text dictionary must be absent`);
  for (const item of CATALOG) {
    const copy = dict.items[item.id];
    assert(copy?.title && copy.desc && copy.hint, `${lang}: missing copy for ${item.id}`);
    assert(!copy.hint.includes(copy.title), `${lang}: hint leaks title for ${item.id}`);
    assert(!copy.hint.includes(copy.desc), `${lang}: hint leaks desc for ${item.id}`);
  }
}

// 2. Percent bounds (0%, any 1 missing <= 99%, 100%) and monotonic stages
assert.equal(computePercent(0, CATALOG.length), 0);
assert.equal(computePercent(CATALOG.length, CATALOG.length), 100);
for (let k = 1; k < CATALOG.length; k += 1) {
  const p = computePercent(k, CATALOG.length);
  assert(p >= 1 && p <= 99, `expected 1..99 for ${k}/${CATALOG.length}, got ${p}`);
}
let prevStage = 0;
for (let k = 0; k <= CATALOG.length; k += 1) {
  const st = computeTitleStage(k, CATALOG.length);
  assert(st >= prevStage, `non-monotonic stage at ${k}: ${st} < ${prevStage}`);
  prevStage = st;
}
assert.equal(computeTitleStage(0, CATALOG.length), 0);
assert.equal(computeTitleStage(CATALOG.length, CATALOG.length), TITLE_STAGES.length - 1);

// 3. Strict locked redaction & the shape of a locked card
{
  const fresh = createRecordsStore(makeMemoryStorage());
  for (const lang of /** @type {const} */ (['en', 'ja'])) {
    const vm = fresh.viewModel(lang);
    assert.equal(vm.percent, 0);
    assert.equal(vm.unlocked, 0);
    assert.equal(vm.stage, 0);
    assert(!('stageLabel' in vm), `${lang}: viewModel must not expose stage label text`);
    const serialized = JSON.stringify(vm);
    assert(
      !/(?:stage\s*\d|\u6bb5\u968e\s*\d|midnight pond|cold spring ripples|dappled morning|golden caustics|sunlit spring)/i.test(
        serialized,
      ),
      `${lang}: viewModel must not contain stage numbers or names`,
    );
    for (const item of CATALOG) {
      const copy = RECORDS_I18N[lang].items[item.id];
      assert(!serialized.includes(copy.title), `${lang}: locked viewModel leaked title ${item.id}`);
      assert(!serialized.includes(copy.desc), `${lang}: locked viewModel leaked desc ${item.id}`);
      const at = CATALOG.indexOf(item);
      assert.equal(cardCell(item.id, true), at, `${item.id}: an open card shows its own picture`);
      assert.equal(
        cardCell(item.id, false),
        item.id.startsWith('ending-') ? SEALED_CELL : at,
        `${item.id}: the shape of a locked card, and no shape for an ending`,
      );
    }
  }
}

// 4. Persistence: corrupt JSON fallback & unknown-ID preservation
assert.deepEqual(parseStored('not-json{{{'), []);
assert.deepEqual(parseStored(null), []);
{
  const storage = makeMemoryStorage({
    [STORAGE_KEY]: JSON.stringify({ version: 1, unlocked: ['reach-1', 'future-record-99'] }),
  });
  const store = createRecordsStore(storage);
  assert.equal(store.viewModel('en').unlocked, 1, 'unknown IDs must not inflate count');
  store.unlock('reach-2');
  const saved = parseStored(storage.getItem(STORAGE_KEY));
  assert(saved.includes('future-record-99'), 'unknown ID must be preserved on write');
  assert(saved.includes('reach-1') && saved.includes('reach-2'));
}

// 5. Real compiled WASM playthrough reaching 100% (15/15)
const createSwimmerMod = require(join(ROOT, 'dist', 'physics.js'));
const wasmBinary = readFileSync(join(ROOT, 'dist', 'physics.wasm'));
const mod = await createSwimmerMod({ wasmBinary });
/** @param {number} ptr @param {number} n */
const floats = (ptr, n) => mod.HEAPF32.subarray(ptr / 4, ptr / 4 + n);
const store = createRecordsStore(makeMemoryStorage());

/**
 * Swim all five reaches of Upstream on the real C solver with chosen route & stay options.
 * @param {0 | 1} routeChoice
 * @param {0 | 1} stayChoice
 */
function playUpstream(routeChoice, stayChoice) {
  assert.equal(mod._jw_init(), 0);
  let lastReach = -1;
  let bestX = 0;
  for (let guard = 0; guard < 25000; guard += 1) {
    const j = floats(mod._jw_state(), 33);
    const reach = Math.round(j[10]);
    const scene = Math.round(j[11]);
    const route = Math.round(j[18]);
    const ending = Math.round(j[22]);
    const sweeps = Math.round(j[15]);
    store.sync({ mode: 'journey', journey: { reach, route, ending, sweeps } });
    if (reach >= 5) return { reach, route, ending, sweeps };
    if (scene >= 0) {
      let opt = 0;
      if (scene === 1) opt = routeChoice; // JS_CULVERT
      if (scene === 5) opt = stayChoice; // JS_REEDS
      assert.equal(mod._jw_answer(opt), 0, `scene ${scene} answer ${opt}`);
      lastReach = -1;
      continue;
    }
    const x = j[0];
    const y = j[1];
    if (reach !== lastReach) {
      lastReach = reach;
      bestX = x;
    }
    if (x > bestX) bestX = x;
    const heading = j[2];
    const tx = j[16];
    const ty = j[17];
    const stamina = j[8];
    const staminaMax = j[9] || 1;
    const winded = j[21] > 0.5;
    const holdNeed = j[31];
    const holdRadius = j[32];
    // Ride the calm return eddy along the upper bank (y = 0.88) around the central sluice jet,
    // then drop cleanly onto the mark once abreast of it.
    let aimX = tx;
    let aimY = ty;
    if (holdNeed <= 0 && Math.abs(ty - 0.5) < 0.15 && x < tx - 0.04) {
      aimX = Math.min(tx, x + 0.18);
      aimY = 0.88;
    }
    const want = Math.atan2(aimY - y, aimX - x);
    let err = (want - heading) % (Math.PI * 2);
    if (err > Math.PI) err -= Math.PI * 2;
    if (err < -Math.PI) err += Math.PI * 2;
    const turn = Math.max(-1, Math.min(1, err * 3.0));
    const level = stamina / staminaMax;
    const slipping = bestX - x > 0.04;
    let stroke = !winded && (slipping ? level > 0.04 : level > 0.1) ? 1 : 0;
    if (holdNeed > 0) {
      bestX = x;
      if (Math.hypot(tx - x, ty - y) < holdRadius * 0.45) stroke = 0;
    }
    mod._jw_step(turn, stroke);
  }
  throw new Error('upstream journey did not finish within guard limit');
}

// Route A: Pipe + stay with Silt
const runA = playUpstream(0, 0);
assert.equal(runA.reach, 5);
assert.equal(runA.ending, 0);

// Route B: Ditch + leave Silt
const runB = playUpstream(1, 1);
assert.equal(runB.reach, 5);
assert.equal(runB.ending, 1);
assert(runA.sweeps === 0 || runB.sweeps === 0, 'at least one clean upstream run with 0 sweeps');

// Free swim: stroke in a curve for vorticity & Re >= 15, then coast through own wake
assert.equal(mod._view_init(), 0);
for (let step = 0; step < 260; step += 1) {
  const stroke = step < 160 ? 1 : 0;
  mod._view_step(step < 160 ? 0.7 : 0, stroke);
  const s = floats(mod._view_state(), 12);
  store.sync({
    mode: 'swim',
    pool: { time: s[9], speed: s[3], re: s[4], thrust: s[5], vort: s[11] },
  });
}

// Demo swim: run 220 steps (4.4 s)
assert.equal(mod._view_init(), 0);
for (let step = 0; step < 220; step += 1) {
  const s0 = floats(mod._view_state(), 12);
  const t = s0[9];
  const turn = t < 7 ? 0.5 : -0.5;
  const stroke = t % 2.4 < 0.5 ? 1 : 0;
  mod._view_step(turn, stroke);
  const s = floats(mod._view_state(), 12);
  store.sync({
    mode: 'demo',
    pool: { time: s[9], speed: s[3], re: s[4], thrust: s[5], vort: s[11] },
  });
}

// Karman wake: Re 150 at 6 cells/diameter until >= 1 full shedding period
assert.equal(mod._wv_init(150, 6), 0);
for (let i = 0; i < 600; i += 1) {
  mod._wv_step(10);
  const ws = floats(mod._wv_state(), 15);
  if (ws[7] >= 1) {
    store.sync({ wake: { periods: ws[7] } });
    break;
  }
}

const finalVm = store.viewModel('en');
assert.equal(
  finalVm.unlocked,
  CATALOG.length,
  `expected ${CATALOG.length}/${CATALOG.length}, missing: ${CATALOG.filter(
    (c) => !store.unlockedIds().includes(c.id),
  )
    .map((c) => c.id)
    .join(', ')}`,
);
assert.equal(finalVm.percent, 100);
assert.equal(finalVm.stage, TITLE_STAGES.length - 1);

console.log(
  `PASS records: ${finalVm.unlocked}/${finalVm.total} catalog, bounds, redaction, persistence, 5 stages, real WASM 100%`,
);

// Persistent Records archive & 5-stage progress-evolving title screen for Current Swimmer.
// Pure DOM + localStorage layer: never touches C fluid/swimmer/journey/wake solvers or bench traces.
import { RECORDS_I18N } from './i18n.js';

export const STORAGE_KEY = 'current-swimmer.records.v1';

/** @typedef {'en' | 'ja'} Lang */
/** @typedef {'story' | 'pool'} ShelfId */
/**
 * @typedef {object} RecordDef
 * @property {string} id
 * @property {ShelfId} shelf
 * @property {string} icon
 */

/** @type {readonly { id: ShelfId }[]} */
export const SHELVES = [{ id: 'story' }, { id: 'pool' }];

/** @type {readonly RecordDef[]} */
export const CATALOG = [
  { id: 'reach-1', shelf: 'story', icon: 'outlet' },
  { id: 'reach-2', shelf: 'story', icon: 'culvert' },
  { id: 'reach-3', shelf: 'story', icon: 'eddy' },
  { id: 'reach-4', shelf: 'story', icon: 'warm' },
  { id: 'reach-5', shelf: 'story', icon: 'spring' },
  { id: 'choice-pipe', shelf: 'story', icon: 'pipe' },
  { id: 'choice-ditch', shelf: 'story', icon: 'ditch' },
  { id: 'ending-stay', shelf: 'story', icon: 'reeds' },
  { id: 'ending-left', shelf: 'story', icon: 'surge' },
  { id: 'clean-upstream', shelf: 'story', icon: 'seal' },
  { id: 'swim-stroke', shelf: 'pool', icon: 'ripple' },
  { id: 'swim-coast', shelf: 'pool', icon: 'glide' },
  { id: 'swim-re', shelf: 'pool', icon: 'reynolds' },
  { id: 'demo-watch', shelf: 'pool', icon: 'demo' },
  { id: 'wake-karman', shelf: 'pool', icon: 'karman' },
];

const KNOWN_IDS = new Set(CATALOG.map((item) => item.id));

/** @type {readonly { stage: number, minPct: number, src: string }[]} */
export const TITLE_STAGES = [
  { stage: 0, minPct: 0, src: 'assets/title-stage-0.jpg' },
  { stage: 1, minPct: 20, src: 'assets/title-stage-1.jpg' },
  { stage: 2, minPct: 45, src: 'assets/title-stage-2.jpg' },
  { stage: 3, minPct: 75, src: 'assets/title-stage-3.jpg' },
  { stage: 4, minPct: 100, src: 'assets/title-stage-4.jpg' },
];

/**
 * Compute integer completion percentage: 0 when empty, 100 only when all known records are unlocked,
 * and clamped to at most 99 whenever any single record remains locked.
 * @param {number} unlockedCount
 * @param {number} totalCount
 */
export function computePercent(unlockedCount, totalCount) {
  if (totalCount <= 0 || unlockedCount <= 0) return 0;
  if (unlockedCount >= totalCount) return 100;
  return Math.min(99, Math.max(1, Math.floor((unlockedCount * 100) / totalCount)));
}

/**
 * Determine the monotonic title stage index (0..4) for a given unlocked count.
 * @param {number} unlockedCount
 * @param {number} totalCount
 */
export function computeTitleStage(unlockedCount, totalCount = CATALOG.length) {
  const pct = computePercent(unlockedCount, totalCount);
  let stage = 0;
  for (const row of TITLE_STAGES) {
    if (pct >= row.minPct) stage = row.stage;
  }
  return stage;
}

/**
 * Parse stored JSON safely, preserving unknown IDs for forward compatibility.
 * @param {string | null | undefined} raw
 * @returns {string[]}
 */
export function parseStored(raw) {
  if (!raw || typeof raw !== 'string') return [];
  try {
    const parsed = JSON.parse(raw);
    const list = Array.isArray(parsed)
      ? parsed
      : parsed && typeof parsed === 'object' && Array.isArray(parsed.unlocked)
        ? parsed.unlocked
        : [];
    /** @type {string[]} */
    const out = [];
    const seen = new Set();
    for (const entry of list) {
      if (typeof entry !== 'string' || !entry || seen.has(entry)) continue;
      seen.add(entry);
      out.push(entry);
    }
    return out;
  } catch {
    return [];
  }
}

/**
 * Serialize unlocked IDs into the storage payload.
 * @param {readonly string[]} ids
 */
export function serializeStored(ids) {
  return JSON.stringify({ version: 1, unlocked: [...ids] });
}

/**
 * Pure geometric inline SVG glyph (no emoji, no external fonts).
 * @param {string} kind
 * @param {boolean} locked
 */
export function iconSvg(kind, locked) {
  const stroke = locked ? '#8ca8aa' : '#b4e2c3';
  const accent = locked ? '#5c777c' : '#edb16e';
  if (locked) {
    return `<svg viewBox="0 0 36 36" width="32" height="32" aria-hidden="true"><rect x="3" y="3" width="30" height="30" rx="7" fill="#0b2028" stroke="#2c4952" stroke-width="1.5"/><path d="M13 17v-3.5a5 5 0 0 1 10 0V17" fill="none" stroke="${stroke}" stroke-width="2" stroke-linecap="round"/><rect x="10.5" y="16.5" width="15" height="11" rx="2.5" fill="#13313b" stroke="${stroke}" stroke-width="1.8"/><circle cx="18" cy="21.5" r="1.6" fill="${accent}"/><path d="M18 23v2.4" stroke="${accent}" stroke-width="1.6" stroke-linecap="round"/></svg>`;
  }
  /** @type {Record<string, string>} */
  const shapes = {
    outlet: `<path d="M9 13h18M9 23h18" stroke="${stroke}" stroke-width="2" stroke-linecap="round"/><path d="M13 18h10M20 15l3 3-3 3" fill="none" stroke="${accent}" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"/>`,
    culvert: `<path d="M10 24a8 8 0 0 1 16 0" fill="none" stroke="${stroke}" stroke-width="2.2" stroke-linecap="round"/><path d="M8 24h20" stroke="${accent}" stroke-width="2" stroke-linecap="round"/>`,
    eddy: `<path d="M23 14a7 7 0 1 0 1 8 4.5 4.5 0 1 1-4-6" fill="none" stroke="${stroke}" stroke-width="2" stroke-linecap="round"/><circle cx="18" cy="18" r="2" fill="${accent}"/>`,
    warm: `<path d="M10 22c3-3 5-3 8 0s5 3 8 0M10 15c3-3 5-3 8 0s5 3 8 0" fill="none" stroke="${accent}" stroke-width="2" stroke-linecap="round"/>`,
    spring: `<circle cx="18" cy="21" r="4" fill="none" stroke="${stroke}" stroke-width="2"/><circle cx="18" cy="21" r="8" fill="none" stroke="${stroke}" stroke-width="1.4" stroke-dasharray="3 3"/><path d="M18 10v6" stroke="${accent}" stroke-width="2.2" stroke-linecap="round"/>`,
    pipe: `<rect x="9" y="13" width="18" height="10" rx="3" fill="none" stroke="${stroke}" stroke-width="2"/><path d="M13 18h10" stroke="${accent}" stroke-width="2.2" stroke-linecap="round"/>`,
    ditch: `<path d="M9 22c4 0 5-8 9-8s5 8 9 8" fill="none" stroke="${stroke}" stroke-width="2.2" stroke-linecap="round"/><circle cx="18" cy="14" r="2.2" fill="${accent}"/>`,
    reeds: `<path d="M13 26V12M18 26V10M23 26V14" stroke="${stroke}" stroke-width="2" stroke-linecap="round"/><circle cx="18" cy="10" r="2" fill="${accent}"/>`,
    surge: `<path d="M8 22c4-6 8-6 12-2s5 2 8-4" fill="none" stroke="${accent}" stroke-width="2.2" stroke-linecap="round"/><path d="M8 15c4-4 8-4 12 0" fill="none" stroke="${stroke}" stroke-width="1.8" stroke-linecap="round"/>`,
    seal: `<circle cx="18" cy="18" r="8.5" fill="none" stroke="${accent}" stroke-width="2"/><path d="M14 18.5l2.8 2.8L22.5 15" fill="none" stroke="${stroke}" stroke-width="2.2" stroke-linecap="round" stroke-linejoin="round"/>`,
    ripple: `<circle cx="18" cy="18" r="3" fill="${accent}"/><circle cx="18" cy="18" r="7" fill="none" stroke="${stroke}" stroke-width="1.8"/><circle cx="18" cy="18" r="10.5" fill="none" stroke="${stroke}" stroke-width="1.2" opacity="0.65"/>`,
    glide: `<path d="M10 18h14M20 14l4 4-4 4" fill="none" stroke="${stroke}" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"/><path d="M9 13h5M9 23h5" stroke="${accent}" stroke-width="1.8" stroke-linecap="round"/>`,
    reynolds: `<path d="M9 22c3-7 6-7 9 0s6 7 9 0" fill="none" stroke="${stroke}" stroke-width="2" stroke-linecap="round"/><circle cx="14" cy="14" r="2" fill="${accent}"/><circle cx="22" cy="22" r="2" fill="${accent}"/>`,
    demo: `<polygon points="14,12 25,18 14,24" fill="${accent}" stroke="${stroke}" stroke-width="1.6" stroke-linejoin="round"/>`,
    karman: `<circle cx="12" cy="18" r="3" fill="${stroke}"/><circle cx="20" cy="13" r="2.5" fill="none" stroke="${accent}" stroke-width="2"/><circle cx="25" cy="22" r="2.5" fill="none" stroke="${stroke}" stroke-width="2"/>`,
  };
  return `<svg viewBox="0 0 36 36" width="32" height="32" aria-hidden="true"><rect x="3" y="3" width="30" height="30" rx="7" fill="#12323d" stroke="#3c6670" stroke-width="1.5"/>${shapes[kind] ?? shapes.seal}</svg>`;
}

/**
 * Pure records store (works in Node tests and browser).
 * @param {Pick<Storage, 'getItem' | 'setItem'> | null} storage
 */
export function createRecordsStore(storage) {
  /** @type {string[]} */
  let storedIds = [];
  if (storage) {
    try {
      storedIds = parseStored(storage.getItem(STORAGE_KEY));
    } catch {
      storedIds = [];
    }
  }
  const unlockedSet = new Set(storedIds);
  /** @type {Set<() => void>} */
  const listeners = new Set();

  function persist() {
    if (!storage) return;
    try {
      storage.setItem(STORAGE_KEY, serializeStored(storedIds));
    } catch {
      // Storage disabled or quota exceeded; stay functional in memory.
    }
  }

  /** @param {string} id */
  function unlock(id) {
    if (!id || unlockedSet.has(id)) return false;
    unlockedSet.add(id);
    storedIds.push(id);
    persist();
    for (const fn of listeners) fn();
    return true;
  }

  /**
   * Evaluate live game snapshots and unlock any earned records.
   * @param {{
   *   mode?: string,
   *   pool?: { time: number, speed: number, re: number, thrust: number, vort: number } | null,
   *   journey?: { reach: number, route: number, ending: number, sweeps: number } | null,
   *   wake?: { periods: number } | null,
   * }} snap
   */
  function sync(snap) {
    let changed = false;
    const { mode, pool, journey, wake } = snap;
    if (journey) {
      if (journey.reach >= 1) changed = unlock('reach-1') || changed;
      if (journey.reach >= 2) changed = unlock('reach-2') || changed;
      if (journey.reach >= 3) changed = unlock('reach-3') || changed;
      if (journey.reach >= 4) changed = unlock('reach-4') || changed;
      if (journey.reach >= 5) {
        changed = unlock('reach-5') || changed;
        if (journey.ending === 0) changed = unlock('ending-stay') || changed;
        if (journey.ending === 1) changed = unlock('ending-left') || changed;
        if (journey.sweeps === 0) changed = unlock('clean-upstream') || changed;
      }
      if (journey.route === 0) changed = unlock('choice-pipe') || changed;
      if (journey.route === 1) changed = unlock('choice-ditch') || changed;
    }
    if (pool && mode === 'swim') {
      if (pool.time >= 1.0 && pool.vort >= 1.5) changed = unlock('swim-stroke') || changed;
      if (pool.time >= 3.0 && pool.thrust <= 0 && pool.speed >= 0.05) {
        changed = unlock('swim-coast') || changed;
      }
      if (pool.re >= 15) changed = unlock('swim-re') || changed;
    }
    if (pool && mode === 'demo' && pool.time >= 4.0) {
      changed = unlock('demo-watch') || changed;
    }
    if (wake && wake.periods >= 1) {
      changed = unlock('wake-karman') || changed;
    }
    return changed;
  }

  /**
   * Build the public, redaction-safe view model for a language.
   * Locked entries NEVER contain their real title or description.
   * @param {Lang} lang
   */
  function viewModel(lang) {
    const dict = RECORDS_I18N[lang] ?? RECORDS_I18N.en;
    const knownUnlocked = CATALOG.filter((item) => unlockedSet.has(item.id)).length;
    const total = CATALOG.length;
    const percent = computePercent(knownUnlocked, total);
    const stage = computeTitleStage(knownUnlocked, total);
    const stageMeta = TITLE_STAGES[stage] ?? TITLE_STAGES[0];
    const shelves = SHELVES.map((shelf) => {
      const items = CATALOG.filter((item) => item.shelf === shelf.id).map((item) => {
        const unlocked = unlockedSet.has(item.id);
        const text = dict.items[item.id];
        return {
          id: item.id,
          icon: item.icon,
          unlocked,
          title: unlocked ? text.title : '???',
          body: unlocked ? text.desc : text.hint,
        };
      });
      return {
        id: shelf.id,
        title: dict.shelves[shelf.id],
        unlocked: items.filter((item) => item.unlocked).length,
        total: items.length,
        items,
      };
    });
    return {
      unlocked: knownUnlocked,
      total,
      percent,
      stage,
      stageCount: TITLE_STAGES.length,
      stageSrc: stageMeta.src,
      stageLabel: dict.stages[stage] ?? '',
      shelves,
    };
  }

  return {
    unlock,
    sync,
    viewModel,
    unlockedIds: () => storedIds.filter((id) => KNOWN_IDS.has(id)),
    rawStoredIds: () => [...storedIds],
    onChange: (/** @type {() => void} */ fn) => {
      listeners.add(fn);
      return () => listeners.delete(fn);
    },
  };
}

/**
 * Record Karman wake milestones from wake.html without mounting the full modal.
 * @param {number} periods
 */
export function recordWakePeriods(periods) {
  if (periods < 1) return;
  try {
    const store = createRecordsStore(window.localStorage);
    store.sync({ wake: { periods } });
  } catch {
    // Storage unavailable.
  }
}

/**
 * Mount the Records modal and lazy-loaded 5-stage title screen in the browser.
 * @param {{
 *   getLang: () => Lang,
 *   welcomeEl: HTMLElement,
 *   artEl: HTMLElement,
 *   artNextEl: HTMLElement,
 *   stageNoteEl: HTMLElement,
 *   buttons: HTMLButtonElement[],
 * }} options
 */
export function mountRecords(options) {
  let storage = null;
  try {
    storage = window.localStorage;
  } catch {
    storage = null;
  }
  const store = createRecordsStore(storage);
  let activeStage = -1;
  /** @type {number | null} */
  let previewStageIndex = null;
  let open = false;
  /** @type {HTMLElement | null} */
  let opener = null;

  const overlay = document.createElement('div');
  overlay.id = 'cs-records';
  overlay.className = 'csrec-overlay';
  overlay.setAttribute('role', 'dialog');
  overlay.setAttribute('aria-modal', 'true');
  overlay.setAttribute('aria-labelledby', 'csrec-heading');
  overlay.hidden = true;
  document.body.append(overlay);

  /** @param {number} idx @param {boolean} animate */
  function applyStage(idx, animate) {
    const clamped = Math.max(0, Math.min(TITLE_STAGES.length - 1, idx));
    const src = TITLE_STAGES[clamped].src;
    options.welcomeEl.dataset.stage = String(clamped);
    const dict = RECORDS_I18N[options.getLang()] ?? RECORDS_I18N.en;
    options.stageNoteEl.textContent = dict.stages[clamped] ?? '';
    if (clamped === activeStage) return;
    if (!animate || activeStage < 0) {
      options.artEl.style.backgroundImage = `url("./${src}")`;
      options.artNextEl.classList.remove('fade-in');
      options.artNextEl.style.backgroundImage = '';
      activeStage = clamped;
      return;
    }
    options.artNextEl.style.backgroundImage = `url("./${src}")`;
    options.artNextEl.classList.add('fade-in');
    activeStage = clamped;
    window.setTimeout(() => {
      if (activeStage === clamped) {
        options.artEl.style.backgroundImage = `url("./${src}")`;
        options.artNextEl.classList.remove('fade-in');
      }
    }, 650);
  }

  function renderModal() {
    const lang = options.getLang();
    const dict = RECORDS_I18N[lang] ?? RECORDS_I18N.en;
    const vm = store.viewModel(lang);
    overlay.innerHTML = `
      <div class="csrec-card">
        <div class="csrec-head">
          <div class="csrec-title-wrap">
            <h2 id="csrec-heading" class="csrec-heading">${dict.title}</h2>
            <div class="csrec-meta">
              <strong class="csrec-pct">${vm.percent}%</strong>
              <span class="csrec-count">${vm.unlocked} / ${vm.total}</span>
              <span class="csrec-stage">${vm.stageLabel}</span>
            </div>
          </div>
          <button type="button" class="csrec-close">${dict.close}</button>
        </div>
        <div class="csrec-bar" aria-hidden="true"><i class="csrec-bar-fill" style="width:${vm.percent}%"></i></div>
        <div class="csrec-body">
          ${vm.shelves
            .map(
              (shelf) => `
            <section class="csrec-shelf">
              <div class="csrec-shelf-head">
                <h3 class="csrec-shelf-title">${shelf.title}</h3>
                <span class="csrec-shelf-count">${shelf.unlocked} / ${shelf.total}</span>
              </div>
              <div class="csrec-grid">
                ${shelf.items
                  .map(
                    (item) => `
                  <article class="csrec-item ${item.unlocked ? 'unlocked' : 'locked'}">
                    <div class="csrec-icon">${iconSvg(item.icon, !item.unlocked)}</div>
                    <div class="csrec-copy">
                      <h4 class="csrec-item-title">${item.title}</h4>
                      <p class="csrec-item-desc">${item.body}</p>
                    </div>
                  </article>`,
                  )
                  .join('')}
              </div>
            </section>`,
            )
            .join('')}
        </div>
      </div>`;
    const closeBtn = overlay.querySelector('.csrec-close');
    if (closeBtn instanceof HTMLButtonElement) closeBtn.onclick = closeModal;
  }

  function refresh() {
    const lang = options.getLang();
    const vm = store.viewModel(lang);
    const dict = RECORDS_I18N[lang] ?? RECORDS_I18N.en;
    for (const btn of options.buttons) {
      btn.textContent = `${dict.button} (${vm.percent}%)`;
      btn.setAttribute('aria-label', `${dict.button} ${vm.unlocked}/${vm.total}`);
    }
    const targetStage = previewStageIndex ?? vm.stage;
    applyStage(targetStage, previewStageIndex === null && activeStage >= 0);
    if (open) renderModal();
  }

  /** @param {HTMLElement | null} [trigger] */
  function openModal(trigger = null) {
    opener = trigger;
    open = true;
    renderModal();
    overlay.hidden = false;
    const closeBtn = overlay.querySelector('.csrec-close');
    if (closeBtn instanceof HTMLButtonElement) closeBtn.focus({ preventScroll: true });
  }

  function closeModal() {
    if (!open) return;
    open = false;
    overlay.hidden = true;
    if (opener) opener.focus({ preventScroll: true });
  }

  overlay.addEventListener('click', (event) => {
    if (event.target === overlay) closeModal();
  });
  document.addEventListener('keydown', (event) => {
    if (open && event.key === 'Escape') {
      event.preventDefault();
      closeModal();
    }
  });
  for (const btn of options.buttons) {
    btn.onclick = () => openModal(btn);
  }
  store.onChange(refresh);
  refresh();

  return {
    sync: store.sync,
    refresh,
    open: () => openModal(null),
    close: closeModal,
    view: () => {
      const vm = store.viewModel(options.getLang());
      return {
        ...vm,
        open,
        previewStage: (/** @type {number | null} */ idx) => {
          previewStageIndex = idx;
          if (idx === null) refresh();
          else applyStage(idx, false);
        },
      };
    },
  };
}

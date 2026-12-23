// Screen words in English and Japanese (#68, C0 of #36).
// The language is chosen once per page load: `?lang=ja|en` first, then the browser's language list,
// English otherwise. The header button switches it for this tab only; nothing is saved.
// A key missing from the Japanese table falls back to the English words, so a screen whose words
// have not moved here yet keeps working in English (docs/i18n.md lists which child moves which screen).

/** @typedef {'en' | 'ja'} Lang */

/** @type {Record<Lang, Record<string, string>>} */
export const DICT = {
  en: {
    'lang.switch': '日本語',
    'lang.switchLabel': 'Show the words in Japanese',
    'lang.name': 'English',
    'cleared.reach': 'REACH CLEARED',
    'gauge.winded': 'WINDED',
    'cleared.spent': '{s} s in this reach · swept back {n}×',
    'summary.title': 'The way up',
    'summary.reaches': 'Reaches',
    'summary.time': 'Time swimming',
    'summary.sweeps': 'Swept back',
    'summary.route': 'Below the road',
    'summary.pipe': 'through the pipe',
    'summary.ditch': 'round by the ditch',
    'summary.silt': 'Silt',
    'summary.stayed': 'you stayed beside him',
    'summary.left': 'you left the reeds early',
    // C1 #76: header, title, free swim, side panel
    'brand.name': 'CURRENT SWIMMER',
    'brand.tag': 'A SMALL STUDY OF MOTION',
    'status.loading': 'LOADING WATER…',
    'status.failed': 'WATER COULD NOT LOAD',
    'status.failedNote': 'Reload to try again. This view needs its local physics.wasm file.',
    'status.title': 'READY TO EXPLORE',
    'status.paused': 'PAUSED · TAP THE WATER',
    'status.demo': 'SCRIPTED SWIM',
    'status.journey': 'UPSTREAM',
    'status.swim': 'IN THE WATER',
    'music.play': 'Play music',
    'music.mute': 'Mute music',
    'music.offTitle': 'Music off · M plays',
    'music.onTitle': 'Music on · M mutes',
    'pool.label': 'Swimming pool',
    'pool.title': '01 / THE POOL',
    'pool.canvas': 'Top view of the swimmer and the measured water flow',
    'title.eyebrow': 'LEAVE SOMETHING IN YOUR WAKE',
    'title.head1': 'A stroke',
    'title.head2': 'leaves a trace.',
    'title.lead1': 'Push the water. Let go.',
    'title.lead2': 'Watch the water push back.',
    'title.enter': 'Enter the water',
    'title.demo': 'Watch a swim',
    'title.upstream': 'Swim upstream',
    'title.upstreamNote': '· a story in five reaches',
    'title.foot': 'Tap the water to swim there · no score, no timer to beat',
    'swim.hint':
      'Tap the water to swim there. Hold to keep swimming. The dashed ring is the next mark.',
    'touch.label': 'Hold to steer and stroke',
    'touch.left': 'Left',
    'touch.leftLabel': 'Turn left',
    'touch.stroke': 'Stroke',
    'touch.strokeLabel': 'Beat the tail',
    'touch.right': 'Right',
    'touch.rightLabel': 'Turn right',
    'legend.ccw': 'Counter-clockwise',
    'legend.cw': 'Clockwise',
    'legend.auto': 'auto',
    'tool.pause': 'Pause',
    'tool.resume': 'Resume',
    'tool.reset': 'Reset water',
    'tool.vorticity': 'Vorticity',
    'tool.arrows': 'Flow arrows',
    'tool.disc': 'Model disc',
    'side.meet': 'MEET YOUR SWIMMER',
    'side.fishAlt': 'Original teal fish with ivory spine stripe and copper fins',
    'name.copperfin': 'Copperfin',
    'side.motto': 'A little effort. A lasting ripple.',
    'read.label': 'Live measurements',
    'read.title': 'LIVE MEASUREMENTS',
    'read.speed': 'Speed',
    'read.re': 'Reynolds number',
    'read.dimensionless': 'dimensionless',
    'read.peak': 'Peak',
    'read.plotLabel': 'Recent measured speed history',
    'read.recent': 'RECENT SPEED',
    'read.last': 'LAST 20 s',
    'stroke.ready': 'READY',
    'stroke.paused': 'PAUSED',
    'stroke.on': 'STROKING',
    'stroke.off': 'COASTING',
    'notes.title': 'Feel the difference',
    'notes.keys':
      'Hold {W} or {SPACE} to stroke. Steer with {A} / {D}. Release to coast through your own wake.',
    'notes.touch':
      '{P} pauses. On a touch screen, tap or hold the water to swim towards your finger, or hold the buttons.',
    'notes.about': 'About the model',
    'notes.model':
      'The fish is an illustration. Physics still uses a disc of diameter 0.06 in a unit-square pool, with 48 × 48 fluid cells and a fixed 0.02 s step. Turn on Model disc to see its size.',
    'notes.field':
      'ω is signed vorticity; arrows show water velocity. The heatmap rescales to the displayed ± range each frame. The background is decorative.',
    'notes.energy': 'Water energy: {e} · Max divergence: {d} (domain units)',
    'notes.wake': 'Behind a post: the Karman street →',
    'art.warning': 'Artwork unavailable. The model marker and measurements are still active.',
    'foot.model': 'INCOMPRESSIBLE FLOW / FREE-SLIP WALLS',
    'foot.motto': 'One pool. Every stroke changes it.',
    // C2 #77: Upstream HUD and controls
    'reach.0': 'Outlet pool',
    'reach.1': 'The culvert',
    'reach.2': 'Eddy stone to the drain',
    'reach.3': 'Warm water',
    'reach.4': 'Last reach',
    'hud.reach': '{n} / 5 · {name}',
    'hud.stamina': 'Stamina ',
    'hud.siltWith': 'Silt swims with you',
    'hud.siltBeside': 'Beside Silt in the reeds',
    'hud.siltStayed': 'Silt stayed in the reeds',
    'hud.sweeps': 'Swept back {n}×',
    'hud.hintHold':
      'Stay inside the orange ring until it fills. Tap inside the ring to drift there.',
    'hud.hintNext':
      'Next: swim to the dashed ring. Tap the water to swim there; hold to keep swimming.',
    'hud.holdWeir': 'Weir: hold in the ring till the lip fills',
    'hud.holdSilt': 'Hold in the ring beside Silt',
    'hud.holdLeft': '{what} · {s} s',
    'banner.cleared': 'Reach cleared',
    'banner.swept': 'Swept back',
    'tool.restartJourney': 'Start the journey again',
    'tool.confirmRestart': 'Tap again to restart',
  },
  ja: {
    'lang.switch': 'EN',
    'lang.switchLabel': '英語で表示する',
    'lang.name': '日本語',
    'cleared.reach': '区間を抜けた',
    'gauge.winded': '息切れ',
    'cleared.spent': 'この区間 {s} 秒・押し戻し {n} 回',
    'summary.title': 'のぼってきた道',
    'summary.reaches': '区間',
    'summary.time': '泳いだ時間',
    'summary.sweeps': '押し戻し',
    'summary.route': '道の下',
    'summary.pipe': '土管を抜けた',
    'summary.ditch': '溝を回った',
    'summary.silt': 'シルト',
    'summary.stayed': 'そばにいた',
    'summary.left': '先に葦を出た',
    // C1 #76: header, title, free swim, side panel
    'brand.name': 'カレント・スイマー',
    'brand.tag': '動きの小さな観察',
    'status.loading': '水を読みこみ中…',
    'status.failed': '水を読みこめませんでした',
    'status.failedNote': '読みこみ直してください。この画面には手元の physics.wasm が要ります。',
    'status.title': '泳ぎ出す準備ができた',
    'status.paused': '一時停止中・水をタップ',
    'status.demo': 'お手本の泳ぎ',
    'status.journey': 'アップストリーム',
    'status.swim': '水の中',
    'music.play': '音楽を流す',
    'music.mute': '音楽を消す',
    'music.offTitle': '音楽なし・M で流す',
    'music.onTitle': '音楽あり・M で消す',
    'pool.label': 'プール',
    'pool.title': '01 / プール',
    'pool.canvas': '泳ぐ魚と、測った水の流れを真上から見た図',
    'title.eyebrow': '泳いだあとに、何かを残そう',
    'title.head1': 'ひとかきが',
    'title.head2': '跡を残す。',
    'title.lead1': '水を押して、力を抜く。',
    'title.lead2': '水が押し返すのを見よう。',
    'title.enter': '水に入る',
    'title.demo': 'お手本を見る',
    'title.upstream': '川をのぼる',
    'title.upstreamNote': '・5 つの区間の物語',
    'title.foot': '水をタップするとそこへ泳ぐ・点数も制限時間もない',
    'swim.hint': '水をタップするとそこへ泳ぐ。押し続けると泳ぎ続ける。点線の輪が次の目印。',
    'touch.label': '押して向きを変え、ひとかきする',
    'touch.left': '左',
    'touch.leftLabel': '左に回る',
    'touch.stroke': 'ひとかき',
    'touch.strokeLabel': '尾びれでかく',
    'touch.right': '右',
    'touch.rightLabel': '右に回る',
    'legend.ccw': '左回り',
    'legend.cw': '右回り',
    'legend.auto': '自動',
    'tool.pause': '一時停止',
    'tool.resume': '再開',
    'tool.reset': '水を戻す',
    'tool.vorticity': '渦度',
    'tool.arrows': '流れの矢印',
    'tool.disc': '計算の円盤',
    'side.meet': 'きみの泳ぎ手',
    'side.fishAlt': '背に象牙色の筋、銅色のひれを持つ青緑の魚(独自の原画)',
    'name.copperfin': 'コッパーフィン',
    'side.motto': '小さな力で、長く残る波紋。',
    'read.label': 'いまの測定値',
    'read.title': 'いまの測定値',
    'read.speed': '速さ',
    'read.re': 'レイノルズ数',
    'read.dimensionless': '無次元',
    'read.peak': '最大',
    'read.plotLabel': '最近の速さの記録',
    'read.recent': '最近の速さ',
    'read.last': '直近 20 s',
    'stroke.ready': '準備',
    'stroke.paused': '停止',
    'stroke.on': 'かいている',
    'stroke.off': '流れに乗っている',
    'notes.title': 'ちがいを感じる',
    'notes.keys':
      '{W} か {SPACE} を押し続けてかく。{A} / {D} で向きを変える。離すと自分の航跡の上をすべる。',
    'notes.touch':
      '{P} で一時停止。タッチ画面では、水をタップか長押しすると指の方へ泳ぐ。ボタンを押し続けてもよい。',
    'notes.about': 'このモデルについて',
    'notes.model':
      '魚は絵です。計算は単位正方形のプールの中の直径 0.06 の円盤のまま、流体のマスは 48 × 48、時間の刻みは 0.02 s で一定です。「計算の円盤」を入れると大きさが見えます。',
    'notes.field':
      'ω は符号つきの渦度、矢印は水の速度です。色の濃さは毎フレーム、表示している ± の幅に合わせ直します。背景は飾りです。',
    'notes.energy': '水のエネルギー: {e}・最大の発散: {d}(領域の単位)',
    'notes.wake': '柱のうしろ: カルマン渦の列 →',
    'art.warning': '絵を読みこめませんでした。計算の目印と測定値はそのまま動いています。',
    'foot.model': '非圧縮の流れ / すべる壁',
    'foot.motto': 'プールはひとつ。ひとかきごとに変わる。',
    // C2 #77: Upstream HUD and controls
    'reach.0': '出口の池',
    'reach.1': '土管',
    'reach.2': '渦の石から排水口へ',
    'reach.3': 'ぬるい水',
    'reach.4': '最後の区間',
    'hud.reach': '{n} / 5・{name}',
    'hud.stamina': 'スタミナ ',
    'hud.siltWith': 'シルトがいっしょに泳ぐ',
    'hud.siltBeside': '葦の中でシルトのそば',
    'hud.siltStayed': 'シルトは葦に残った',
    'hud.sweeps': '押し戻し {n} 回',
    'hud.hintHold': 'オレンジの輪が満ちるまで中にとどまる。輪の中をタップするとそこへ寄る。',
    'hud.hintNext': '次: 点線の輪まで泳ぐ。水をタップするとそこへ泳ぎ、押し続けると泳ぎ続ける。',
    'hud.holdWeir': '堰: 縁が満ちるまで輪の中でこらえる',
    'hud.holdSilt': 'シルトのそばの輪の中でこらえる',
    'hud.holdLeft': '{what}・あと {s} s',
    'banner.cleared': '区間を抜けた',
    'banner.swept': '押し戻された',
    'tool.restartJourney': '旅を最初から',
    'tool.confirmRestart': 'もう一度押すと最初から',
  },
};

/** @type {readonly Lang[]} */
export const LANGS = ['en', 'ja'];

/**
 * The language for this page load.
 * @param {string} search location.search
 * @param {readonly string[]} languages navigator.languages
 * @returns {Lang}
 */
export function pickLang(search, languages) {
  const asked = new URLSearchParams(search).get('lang');
  if (asked === 'ja' || asked === 'en') return asked;
  for (const l of languages) {
    const base = l.toLowerCase().split('-')[0];
    if (base === 'ja' || base === 'en') return base;
  }
  return 'en';
}

/** @type {Lang} */
let current = 'en';
/** @type {Set<(lang: Lang) => void>} */
const listeners = new Set();

/** @returns {Lang} */
export const lang = () => current;

/**
 * Words for a key in the current language, the English words when the key has not moved yet,
 * and the key itself when neither table has it (so a missing key shows up on screen, not as blank).
 * @param {string} key
 * @returns {string}
 */
export function t(key) {
  return DICT[current][key] ?? DICT.en[key] ?? key;
}

/**
 * Words with `{KEY}` marks as text and <kbd> nodes, so a sentence can put its keys where its language wants them.
 * @param {string} words
 * @returns {(string | HTMLElement)[]}
 */
export function withKeys(words) {
  return words.split(/\{([^}]+)\}/).map((part, i) => {
    if (i % 2 === 0) return part;
    const k = document.createElement('kbd');
    k.textContent = part;
    return k;
  });
}

/**
 * Fill `{name}` marks in words.
 * @param {string} key
 * @param {Record<string, string>} values
 * @returns {string}
 */
export function tf(key, values) {
  return t(key).replace(/\{(\w+)\}/g, (m, name) => values[name] ?? m);
}

/**
 * Paint every element marked `data-i18n` (text), `data-i18n-kbd` (text with <kbd> keys), `data-i18n-alt`
 * (image alt) and `data-i18n-label` (aria-label and title).
 * Elements without a key keep their English words.
 * @param {ParentNode} root
 */
export function paint(root) {
  for (const el of root.querySelectorAll('[data-i18n]')) {
    if (el instanceof HTMLElement && el.dataset.i18n) el.textContent = t(el.dataset.i18n);
  }
  for (const el of root.querySelectorAll('[data-i18n-alt]')) {
    if (el instanceof HTMLImageElement && el.dataset.i18nAlt) el.alt = t(el.dataset.i18nAlt);
  }
  for (const el of root.querySelectorAll('[data-i18n-kbd]')) {
    if (el instanceof HTMLElement && el.dataset.i18nKbd)
      el.replaceChildren(...withKeys(t(el.dataset.i18nKbd)));
  }
  for (const el of root.querySelectorAll('[data-i18n-label]')) {
    if (el instanceof HTMLElement && el.dataset.i18nLabel) {
      const words = t(el.dataset.i18nLabel);
      el.setAttribute('aria-label', words);
      el.title = words;
    }
  }
}

/**
 * Switch the language for this tab: sets <html lang>, repaints the marked words and tells the listeners.
 * @param {Lang} next
 */
export function setLang(next) {
  current = next;
  document.documentElement.lang = next;
  paint(document);
  for (const f of listeners) f(next);
}

/** @param {(lang: Lang) => void} f called after every switch */
export function onLang(f) {
  listeners.add(f);
}

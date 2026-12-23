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
 * Paint every element marked `data-i18n` (text) and `data-i18n-label` (aria-label and title).
 * Elements without a key keep their English words.
 * @param {ParentNode} root
 */
export function paint(root) {
  for (const el of root.querySelectorAll('[data-i18n]')) {
    if (el instanceof HTMLElement && el.dataset.i18n) el.textContent = t(el.dataset.i18n);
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

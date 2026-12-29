// One page of a story scene carries one voice (#130). This file only cuts the words into pages; the words are in
// web/i18n.js and web/story.js, and what a scene changes stays in C. No DOM here, so node can check it.

/**
 * @typedef {'result' | 'say' | 'voice' | 'narrate' | 'system'} PageKind
 * say: somebody in the room. voice: somebody who is only heard. narrate: nobody speaks. system: how the game
 * changes. result: the summary of the way up.
 */
/**
 * @typedef {object} Page
 * @property {PageKind} kind
 * @property {string} who the speaker's key, '' when nobody speaks
 * @property {'left' | 'right' | ''} side
 * @property {string} text
 * @property {number} line index of the line it came from; the line count for the note and the result
 */
/**
 * @typedef {object} Cast
 * @property {'left' | 'right'} side where the speaker stands, the same in every scene
 * @property {string[] | null} here ids of the scenes the speaker is in the room for; null = always
 */

/** The longest page, in characters: about three lines on a phone held upright. */
export const PAGE_CHARS = { en: 118, ja: 54 };

/**
 * Cuts a line at the ends of its sentences and packs whole sentences into pages. A single longer sentence stays whole.
 * @param {string} text
 * @param {'en' | 'ja'} lang
 * @returns {string[]}
 */
export function chunks(text, lang) {
  const sentences =
    lang === 'ja'
      ? (text.match(/[^。!?]+[。!?]*[」』)]?\s*/g) ?? [text])
      : (text.match(/.+?(?:[.!?]+[”"’)]?(?=\s|$)\s*|$)/g) ?? [text]);
  /** @type {string[]} */
  const pages = [];
  let page = '';
  for (const sentence of sentences) {
    if (page && (page + sentence).trimEnd().length > PAGE_CHARS[lang]) {
      pages.push(page.trimEnd());
      page = '';
    }
    page += sentence;
  }
  if (page.trim()) pages.push(page.trimEnd());
  return pages;
}

/**
 * @param {object} scene
 * @param {string} scene.id
 * @param {string[][]} scene.lines [speaker key or '', words] in reading order
 * @param {string} [scene.note]
 * @param {boolean} [scene.result] the scene closes with a result card
 * @param {Record<string, Cast>} cast
 * @param {'en' | 'ja'} lang
 * @returns {Page[]}
 */
export function pagesOf({ id, lines, note, result }, cast, lang) {
  /** @type {Page[]} */
  const pages = [];
  for (const [line, [who, words]] of lines.entries()) {
    const role = who ? cast[who] : null;
    if (who && !role) throw new Error(`${id}: ${who} is not in the cast`);
    const kind = !role ? 'narrate' : !role.here || role.here.includes(id) ? 'say' : 'voice';
    for (const text of chunks(words, lang))
      pages.push({ kind, who, side: role ? role.side : '', text, line });
  }
  if (note) pages.push({ kind: 'system', who: '', side: '', text: note, line: lines.length });
  if (result) pages.push({ kind: 'result', who: '', side: '', text: '', line: lines.length });
  return pages;
}

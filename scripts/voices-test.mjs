// One page, one voice (#130): the pages of every scene, branch and ending in both languages. No browser.
//   node scripts/voices-test.mjs

import assert from 'node:assert/strict';
import { DICT } from '../web/i18n.js';
import { CAST, linesOf, SCENES, STORY } from '../web/story.js';
import { PAGE_CHARS, pagesOf } from '../web/voices.js';

/** @param {string} words */
const bare = (words) => words.replace(/\s+/g, '');
/** Every journey that changes the words: the way under the road, staying or leaving, the ending. */
const JOURNEYS = [0, 1].flatMap((route) => [0, 1].map((stay) => ({ route, stay, ending: stay })));
let total = 0,
  longest = 0;
for (const lang of /** @type {const} */ (['en', 'ja'])) {
  /** @type {Record<string, string>} */
  const words = DICT[lang];
  for (const id of SCENES) {
    const s = STORY[id];
    const variants = new Map(
      JOURNEYS.map((journey) => linesOf(s, journey)).map((lines) => [JSON.stringify(lines), lines]),
    );
    for (const keys of variants.values()) {
      const lines = keys.map(([who, key]) => [who, words[key]]),
        note = s.note && words[s.note],
        pages = pagesOf({ id, lines, note, result: Boolean(s.endings) }, CAST, lang);
      total += pages.length;
      longest = Math.max(longest, pages.length);
      for (const [i, [who, line]] of lines.entries()) {
        const mine = pages.filter((page) => page.line === i);
        assert.equal(bare(mine.map((page) => page.text).join('')), bare(line), `${id}: ${line}`);
        for (const page of mine) {
          const at = `${lang} ${id}: ${page.text}`;
          assert.equal(page.who, who, at);
          assert.equal(page.kind === 'narrate', who === '', at);
          assert.equal(page.side === '', who === '', at);
          // Speech inside narration would leave a reader guessing whose words they are.
          if (!who) assert.doesNotMatch(page.text, /[“”"「」]/, at);
          assert(page.text.length <= PAGE_CHARS[lang] * 1.2, `too long, ${at}`);
        }
      }
      assert.equal(pages.filter((page) => page.kind === 'system').length, note ? 1 : 0);
      assert.equal(pages.at(-1)?.kind === 'result', Boolean(s.endings));
    }
    assert(words[`story.${id}.title`], `${lang} ${id} has no title`);
  }
  for (const who of Object.keys(CAST)) assert(words[who], `${who} has no name in ${lang}`);
}
assert.throws(
  () => pagesOf({ id: 'x', lines: [['Nobody', 'Hello.']] }, CAST, 'en'),
  /not in the cast/,
);
process.stdout.write(`voices: ${total} pages, one voice each, at most ${longest} in a scene\n`);

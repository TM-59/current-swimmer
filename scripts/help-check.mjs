// Compares the numbers and button names on the how-to-play page (web/help_text.js) with the game's sources.
// Run: node scripts/help-check.mjs
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';

/** @param {string} file */
const read = (file) => readFileSync(new URL(`../${file}`, import.meta.url), 'utf8');
const { icons, text } = await import('../web/help_text.js');
const words = read('web/i18n.js');
const breath = read('src/journey.c').match(/stamina >= ([0-9.]+)f \* j->stamina_max/);
assert(breath, 'src/journey.c does not say when the breath is back');
const share = `${Math.round(100 * Number(breath[1]))} %`;
for (const lang of /** @type {const} */ (['ja', 'en'])) {
  assert(text[lang].lose.join(' ').includes(share), `${lang}: the breath is back at ${share}`);
  assert.equal(text[lang].loop.length, icons.length, `${lang}: one picture per step`);
}
assert.match(read('src/journey.h'), /J_REACHES = 5/, 'the page says five reaches');
// Every button and label the page names must exist under that name in the dictionary.
for (const name of [
  '川をのぼる',
  '左',
  '右',
  'ひとかき',
  '一時停止',
  '再開',
  '水に入る',
  'Swim upstream',
  'Left',
  'Right',
  'Stroke',
  'Pause',
  'Resume',
  'Enter the water',
])
  assert(words.includes(`'${name}'`), `no button or label is called ${name}`);
console.log('PASS help page matches the game');

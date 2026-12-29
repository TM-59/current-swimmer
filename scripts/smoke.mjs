// Local-only browser checks. Every screenshot comes from the built C/WASM app.

import assert from 'node:assert/strict';
import { existsSync } from 'node:fs';
import { mkdir, readFile, stat, writeFile } from 'node:fs/promises';
import { createServer } from 'node:http';
import { createRequire } from 'node:module';
import os from 'node:os';
import path from 'node:path';

const require = createRequire(import.meta.url);
/** @type {import('playwright').BrowserType | undefined} */
let chromium;
for (const name of [
  process.env.PLAYWRIGHT_MODULE,
  'playwright',
  path.resolve('../exam-coach/node_modules/playwright'),
].filter((name) => name !== undefined)) {
  try {
    ({ chromium } = require(name));
    break;
  } catch {}
}
if (!chromium)
  throw Error('Install the locked dev dependency with npm ci (Playwright + Chromium required).');
const libs = path.join(os.homedir(), '.local/lib/chromium-deps/usr/lib/x86_64-linux-gnu');
if (existsSync(libs))
  process.env.LD_LIBRARY_PATH =
    libs + (process.env.LD_LIBRARY_PATH ? `:${process.env.LD_LIBRARY_PATH}` : '');
/** @type {Record<string, string>} */
const types = {
  '.html': 'text/html',
  '.js': 'text/javascript',
  '.css': 'text/css',
  '.wasm': 'application/wasm',
  '.png': 'image/png',
  '.jpg': 'image/jpeg',
};
const server = createServer(async (req, res) => {
  try {
    const pathname = new URL(req.url ?? '/', 'http://localhost').pathname;
    assert(pathname.startsWith('/swim/'));
    const file = path.resolve('dist', decodeURIComponent(pathname.slice(6)) || 'index.html');
    assert(file.startsWith(path.resolve('dist') + path.sep));
    res.writeHead(200, { 'Content-Type': types[path.extname(file)] || 'application/octet-stream' });
    res.end(await readFile(file));
  } catch {
    if (!res.headersSent) res.writeHead(404);
    res.end();
  }
});
await new Promise((resolve) => server.listen(0, '127.0.0.1', () => resolve(undefined)));
const address = server.address();
if (!address || typeof address === 'string') throw new Error('the server has no port');
const url = `http://127.0.0.1:${address.port}/swim/`;
/** @type {string[]} */
const checks = [],
  /** @type {string[]} */
  errors = [],
  /** @type {string[]} */
  external = [];
const browser = await chromium.launch({ headless: true, args: ['--no-sandbox'] });
const images = 'docs/images';
await mkdir(images, { recursive: true });
await mkdir('out', { recursive: true });
/** @param {import('playwright').Page} page */
const inspect = async (page) => {
  const view = await page.evaluate(() => window.swimmerView);
  if (!view) throw new Error('the page has no swimmerView yet');
  return view;
};
/**
 * @param {import('playwright').Page} page
 * @param {number} time
 */
const waitTime = (page, time) =>
  page.waitForFunction((t) => (window.swimmerView?.state[9] ?? -1) >= t, time);
/** @param {import('playwright').Page} page */
const track = (page) => {
  page.on('pageerror', (e) => errors.push(String(e)));
  page.on('request', (req) => {
    if (new URL(req.url()).origin !== new URL(url).origin) external.push(req.url());
  });
};
/** @param {import('playwright').Locator} locator */
const boxOf = async (locator) => {
  const box = await locator.boundingBox();
  if (!box) throw new Error('the element is not visible');
  return box;
};
/**
 * @param {import('playwright').Page} page
 * @param {string} name
 */
const shot = async (page, name) => {
  const open = await page.locator('#scene').isVisible();
  if (open) {
    // An open scene is captured with its picture in place, not halfway through the fade.
    await page.locator('#scene-art.ready').waitFor({ state: 'attached' });
    await page.evaluate(() => {
      const box = document.getElementById('scene');
      for (const motion of box?.getAnimations({ subtree: true }) ?? []) motion.finish();
    });
  }
  // An open scene covers the screen, not the page.
  const file = { path: `${images}/${name}.jpg`, type: /** @type {const} */ ('jpeg'), quality: 86 };
  await page.screenshot({ ...file, fullPage: !open });
};
/**
 * Goes to the last page of the open scene, where its answers are.
 * @param {import('playwright').Page} page
 * @param {boolean} [skip] in one press; otherwise page after page with Next
 */
const toAnswers = async (page, skip = true) => {
  const button = page.locator(skip ? '#scene-options .skip' : '#scene-options .next');
  while (await button.count()) await button.click();
};
try {
  // Verify zero stage numbers or stage names in visible text, aria-label, or title across all 6
  // views (EN/JA x desktop 1280x720, portrait 390x844, landscape 812x375) on both title and Records modal.
  {
    const STAGE_RE =
      /(?:stage\s*\d|\u6bb5\u968e\s*\d|midnight\s+pond|cold\s+spring\s+ripples|dappled\s+morning|golden\s+caustics|sunlit\s+spring|\u771f\u591c\u4e2d\u306e\u6c60|\u51b7\u305f\u3044\u6e67\u6c34\u306e\u6ce2\u7d0b|\u6728\u6f0f\u308c\u65e5\u306e\u671d|\u91d1\u8272\u306e\u63fa\u3089\u3081\u304d|\u5149\u6e80\u3061\u308b\u6e67\u304d\u6c34)/i;
    /** @type {readonly [string, number, number, boolean][]} */
    const views = [
      ['pc', 1280, 720, false],
      ['portrait', 390, 844, true],
      ['landscape', 812, 375, true],
    ];
    for (const [label, width, height, isMobile] of views) {
      const ctx = await browser.newContext({
        viewport: { width, height },
        deviceScaleFactor: 1,
        isMobile,
        hasTouch: isMobile,
      });
      const pg = await ctx.newPage();
      track(pg);
      for (const lang of ['en', 'ja']) {
        await pg.goto(`${url}?lang=${lang}`);
        await pg.waitForFunction(() => window.swimmerView);
        const inspectStage = async (/** @type {string} */ phase) => {
          const res = await pg.evaluate(() => {
            const attrs = [];
            for (const el of document.querySelectorAll('[aria-label], [title]')) {
              const al = el.getAttribute('aria-label');
              const ti = el.getAttribute('title');
              if (al) attrs.push(`aria-label=${al}`);
              if (ti) attrs.push(`title=${ti}`);
            }
            const recBtn =
              document.getElementById('records-welcome')?.textContent?.trim() ??
              document.getElementById('records')?.textContent?.trim() ??
              '';
            return {
              text: document.body.textContent ?? '',
              attrs,
              recBtn,
              stageAttr: document.getElementById('welcome')?.dataset.stage ?? '',
            };
          });
          const textMatch = res.text.match(STAGE_RE);
          const attrMatch = res.attrs.find((a) => STAGE_RE.test(a)) ?? null;
          assert.ok(
            !textMatch && !attrMatch,
            `${label} ${lang} (${phase}): no stage number/name in text/aria/title (text=${textMatch?.[0] ?? 'none'}, attr=${attrMatch ?? 'none'})`,
          );
          assert.match(
            res.recBtn,
            /\(\d+%\)/,
            `${label} ${lang} (${phase}): Records button keeps percentage (${res.recBtn})`,
          );
          assert.equal(
            res.stageAttr,
            '0',
            `${label} ${lang} (${phase}): welcome stage attribute remains active`,
          );
        };
        await inspectStage('title');
        await pg.locator('#records-welcome').click();
        await pg.locator('#cs-records').waitFor({ state: 'visible' });
        await inspectStage('records-modal');
        await pg.locator('#cs-records .csrec-close').click();
        await pg.locator('#cs-records').waitFor({ state: 'hidden' });
      }
      await ctx.close();
    }
    checks.push('all 6 views (EN/JA x PC/portrait/landscape) hide stage text on title and Records');
  }
  const page = await browser.newPage({ viewport: { width: 1280, height: 800 } });
  track(page);
  /** @type {string[]} */
  const responseErrors = [];
  page.on('response', (r) => {
    if (r.status() >= 400) responseErrors.push(`${r.status()} ${r.url()}`);
  });
  await page.goto(url);
  await page.waitForFunction(() => window.swimmerView);
  let s = await inspect(page);
  assert.deepEqual(s.art, [true, true]);
  assert.equal(s.mode, 'title');
  assert.equal(s.state[9], 0);
  await shot(page, 'title');
  checks.push('title uses both decoded original assets; subpath loads all files');
  await page.locator('#start').click();
  await page.keyboard.down('w');
  await waitTime(page, 0.8);
  s = await inspect(page);
  assert(s.state[3] > 0.05 && s.state[0] > 0.3 && s.state[5] > 0);
  const beforeTurn = s.state[2];
  await page.keyboard.down('a');
  await waitTime(page, s.state[9] + 0.6);
  await page.keyboard.up('a');
  await page.keyboard.up('w');
  s = await inspect(page);
  assert(s.state[2] > beforeTurn + 0.5);
  await waitTime(page, s.state[9] + 0.4);
  s = await inspect(page);
  assert.equal(s.state[5], 0);
  assert(s.state[11] > 0);
  checks.push('stroke, turn and release drive measured C physics');
  await page.locator('#pause').click();
  const paused = await inspect(page);
  await page.waitForTimeout(250);
  assert.deepEqual((await inspect(page)).state, paused.state);
  checks.push('pause freezes all physical values');
  await shot(page, 'swim');
  await page.locator('#disc').check();
  await page.locator('#vorticity').uncheck();
  await shot(page, 'model');
  checks.push('field and model-disc controls render independent views');
  await page.locator('#pause').click();
  await page.keyboard.down('w');
  await waitTime(page, paused.state[9] + 0.3);
  await page.evaluate(() => window.dispatchEvent(new Event('blur')));
  s = await inspect(page);
  assert(s.paused && s.held.length === 0);
  await page.keyboard.up('w');
  checks.push('focus loss pauses and clears held input');
  await page.locator('#reset').click();
  await page.locator('#pause').click();
  s = await inspect(page);
  assert(s.state[9] < 0.15 && s.state[7] === 0 && s.trail <= 1);
  checks.push('reset clears water, measurements and history');
  await page.goto(url);
  await page.locator('#demo').click();
  await waitTime(page, 1);
  assert.equal((await inspect(page)).mode, 'demo');
  await page.keyboard.down('d');
  await page.keyboard.up('d');
  assert.equal((await inspect(page)).mode, 'swim');
  checks.push('scripted demo yields to manual controls');
  // Language (#68): ?lang= picks it, the header button switches it for this tab, nothing is saved.
  await page.goto(`${url}?lang=ja`);
  await page.waitForFunction(() => window.swimmerView);
  const langOf = () =>
    page.evaluate(() => ({
      html: document.documentElement.lang,
      gate: window.__tmGate?.lang(),
      button: document.getElementById('lang')?.textContent,
      stored:
        Object.keys(localStorage).filter((k) => k !== 'current-swimmer.records.v1').length +
        sessionStorage.length,
    }));
  assert.deepEqual(await langOf(), { html: 'ja', gate: 'ja', button: 'EN', stored: 0 });
  await page.locator('#lang').click();
  assert.deepEqual(await langOf(), { html: 'en', gate: 'en', button: '日本語', stored: 0 });
  await page.locator('#lang').click();
  assert.equal((await langOf()).html, 'ja');
  assert.equal(await page.locator('#upstream').isEnabled(), true);
  await page.goto(url);
  await page.waitForFunction(() => window.swimmerView);
  assert.equal((await langOf()).html, 'en');
  checks.push('?lang=ja and the header button switch <html lang> both ways; nothing is stored');
  // Scene words (#78): every English key has Japanese words, and an Upstream scene opens in Japanese
  // with its choice, then repaints in English when the header button switches the language.
  const { DICT } = await import(new URL('../web/i18n.js', import.meta.url).href);
  assert.deepEqual(
    Object.keys(DICT.en).filter((k) => !DICT.ja[k]),
    [],
    'every English key has Japanese words',
  );
  await page.goto(`${url}?lang=ja`);
  await page.waitForFunction(() => window.swimmerView);
  await page.locator('#upstream').click();
  await page.waitForFunction(() => window.swimmerView?.journey.scene === 'outlet');
  assert.match((await inspect(page)).journey.sceneText ?? '', /出口の板/);
  // The log lists what has been read, and the switch keeps the line on screen (#130).
  await page.locator('#scene-options .next').click();
  await page.locator('#scene-log').click();
  assert.equal(await page.locator('#scene-history .row').count(), 2);
  await page.locator('#scene-log').click();
  await page.locator('#lang').click();
  assert.match((await page.locator('#scene-text').textContent()) ?? '', /up past the culvert/);
  await page.locator('#lang').click();
  await toAnswers(page);
  assert.equal(
    await page.locator('#scene-options .answer').first().textContent(),
    'シルトについていく',
  );
  await page.locator('#lang').click();
  assert.match((await inspect(page)).journey.sceneText ?? '', /The board at the outlet/);
  assert.equal(await page.locator('#scene-options .answer').first().textContent(), 'Follow Silt');
  checks.push(
    'every scene key has Japanese words; a scene opens in Japanese and repaints in English',
  );
  // #72 (B1): the first swim of a page load teaches turn left, turn right, stroke and a tap, one at a time,
  // each with the player's own input; a reset does not repeat it, and nothing is stored.
  await page.goto(`${url}?lang=en`);
  await page.waitForFunction(() => window.swimmerView);
  await page.locator('#start').click();
  const coachStep = async () => (await page.locator('#coach-step').textContent()) ?? '';
  /** @param {string} key */
  const hold = async (key) => {
    await page.keyboard.down(key);
    await waitTime(page, (await inspect(page)).state[9] + 0.1);
    await page.keyboard.up(key);
  };
  assert.equal(await page.locator('#coach').isVisible(), true);
  assert.match(await coachStep(), /Turn left/);
  assert.equal(await page.locator('[data-control="left"]').getAttribute('class'), 'coach-target');
  await hold('d');
  assert.match(await coachStep(), /Turn left/, 'a different input does not advance the lesson');
  await hold('a');
  assert.match(await coachStep(), /Turn right/);
  await hold('d');
  assert.match(await coachStep(), /Stroke/);
  await hold('w');
  assert.match(await coachStep(), /tap the water/);
  const water = await page.locator('#water').boundingBox();
  if (!water) throw new Error('no water canvas');
  await page.mouse.click(water.x + water.width * 0.7, water.y + water.height * 0.3);
  await waitTime(page, (await inspect(page)).state[9] + 0.1);
  // The lesson is over; the free-swimming reading note (#74) follows in the same box until Got it.
  assert.equal(await page.locator('#coach-steps li').count(), 0);
  assert.match(await coachStep(), /measured values, not a score/);
  await page.locator('#coach-skip').click();
  assert.equal(await page.locator('#coach').isHidden(), true);
  await page.locator('#reset').click();
  assert.equal(await page.locator('#coach').isHidden(), true, 'read for this page load');
  assert.equal(
    await page.evaluate(
      () =>
        Object.keys(localStorage).filter((k) => k !== 'current-swimmer.records.v1').length +
        sessionStorage.length,
    ),
    0,
  );
  checks.push(
    'the first swim teaches left, right, stroke and a tap with real input, once per page load',
  );
  // #73 (B2): after the first-swim lesson, Upstream notes the ring, being winded and the breath coming back the
  // first time each appears; each ends on the state it explains or the player's own stroke.
  await page.goto(`${url}?lang=en`);
  await page.waitForFunction(() => window.swimmerView);
  await page.locator('#upstream').click();
  await toAnswers(page);
  await page.locator('#scene-options .answer').first().click();
  await page.locator('#coach-skip').click();
  const noteText = async () =>
    (await page.locator('#coach:not([hidden]) #coach-step').textContent()) ?? '';
  await page.waitForFunction(() => document.querySelector('#coach:not([hidden])') !== null);
  assert.match(await noteText(), /dashed ring/);
  assert.equal(await page.locator('#coach-skip').textContent(), 'Got it');
  // Swim away from the ring (so the reach does not end) with the stroke held until the breath runs out.
  await page.evaluate(() => {
    /**
     * @param {string} key
     * @param {boolean} down
     */
    const press = (key, down) =>
      window.dispatchEvent(new KeyboardEvent(down ? 'keydown' : 'keyup', { key }));
    window.__away = setInterval(() => {
      const v = window.swimmerView;
      if (!v) return;
      const [x, y, h] = v.state,
        want = Math.atan2(y - v.journey.mark[1], x - v.journey.mark[0]);
      const err = ((((want - h) % (2 * Math.PI)) + 3 * Math.PI) % (2 * Math.PI)) - Math.PI;
      press('a', err > 0.2);
      press('d', err < -0.2);
      press('w', v.journey.winded === 0);
    }, 20);
  });
  await page.waitForFunction(() => window.swimmerView?.journey.winded === 1, null, {
    timeout: 60000,
  });
  await page.evaluate(() => {
    clearInterval(window.__away);
    for (const key of ['a', 'd', 'w']) window.dispatchEvent(new KeyboardEvent('keyup', { key }));
  });
  assert.equal((await inspect(page)).journey.scene, null);
  await page.waitForFunction(() =>
    /Winded/.test(document.querySelector('#coach-step')?.textContent ?? ''),
  );
  assert.equal(await page.locator('#journey-hud .stamina.coach-target').count(), 1);
  await page.waitForFunction(() => window.swimmerView?.journey.winded === 0, null, {
    timeout: 60000,
  });
  await page.waitForFunction(() =>
    /Breath back/.test(document.querySelector('#coach-step')?.textContent ?? ''),
  );
  await shot(page, 'note-rested');
  await page.keyboard.down('w');
  await page.waitForFunction(() =>
    /dashed ring/.test(document.querySelector('#coach-step')?.textContent ?? ''),
  );
  await page.keyboard.up('w');
  await page.locator('#coach-skip').click();
  assert.equal(await page.locator('#coach').isHidden(), true);
  assert.equal(
    await page.evaluate(
      () =>
        Object.keys(localStorage).filter((k) => k !== 'current-swimmer.records.v1').length +
        sessionStorage.length,
    ),
    0,
  );
  checks.push(
    'Upstream notes the ring, winded and breath back once each, ended by the state or a stroke; nothing stored',
  );
  // #74 (B3): free swimming notes once that the panel shows measurements with units, not a score.
  await page.goto(`${url}?lang=ja`);
  await page.waitForFunction(() => window.swimmerView);
  await page.locator('#start').click();
  await page.locator('#coach-skip').click();
  await page.waitForFunction(() =>
    /レイノルズ数/.test(
      document.querySelector('#coach:not([hidden]) #coach-step')?.textContent ?? '',
    ),
  );
  assert.equal(await page.locator('.readings.coach-target').count(), 1);
  await shot(page, 'note-measure-ja');
  await page.locator('#coach-skip').click();
  assert.equal(await page.locator('#coach').isHidden(), true);
  assert.equal(await page.locator('.readings.coach-target').count(), 0);
  checks.push('free swimming notes the measured values and their units once (ja), with no score');
  // How to play stops the water and gives it back when the page closes.
  await page.locator('#help').click();
  assert.equal(await page.locator('#tmhelp').isVisible(), true);
  assert.equal(await page.locator('#tmhelp svg').count(), 5);
  assert.equal((await inspect(page)).paused, true);
  await page.waitForTimeout(400); // the page ignores a close within 0.3 s of opening
  await page.keyboard.press('Escape');
  assert.equal(await page.locator('#tmhelp').isHidden(), true);
  assert.equal((await inspect(page)).paused, false);
  checks.push('How to play stops the water, shows a picture per step and gives the water back');
  // #75 (B4): the step-by-step cards page re-reads every lesson, pauses the water, and practising again restarts the
  // first-swim lesson in free swimming only (it leaves a journey instead of feeding it).
  await page.locator('#howto-open').click();
  assert.equal(await page.locator('#howto').isVisible(), true);
  assert.equal(await page.locator('#howto section').count(), 3);
  assert.equal((await inspect(page)).paused, true);
  await page.locator('#howto-close').click();
  // The dialog's close event (a queued task) resumes the water.
  await page.waitForFunction(() => window.swimmerView?.paused === false);
  await page.locator('#howto-open').click();
  await page.locator('#howto-practise').click();
  assert.equal((await inspect(page)).mode, 'swim');
  assert.equal(await page.locator('#coach').isVisible(), true);
  assert.match((await page.locator('#coach-step').textContent()) ?? '', /左に回る/);
  await page.locator('#story').click();
  await toAnswers(page);
  await page.locator('#scene-options .answer').first().click();
  await page.locator('#howto-open').click();
  assert.equal(await page.locator('#howto-note').isVisible(), true);
  await shot(page, 'howto');
  await page.locator('#howto-practise').click();
  assert.equal((await inspect(page)).mode, 'swim');
  await page.locator('#story').click();
  s = await inspect(page);
  assert.equal(s.journey.scene, 'outlet');
  assert.equal(s.journey.time, 0);
  assert.equal(
    await page.evaluate(
      () =>
        Object.keys(localStorage).filter((k) => k !== 'current-swimmer.records.v1').length +
        sessionStorage.length,
    ),
    0,
  );
  checks.push(
    'how-to page: re-read in a modal that pauses; practise restarts the lesson in free swimming, leaving a journey',
  );
  assert.deepEqual(responseErrors, []);

  // Upstream: play the whole journey through the real UI with an in-page swimmer that only presses keys.
  await page.goto(url);
  await page.waitForFunction(() => window.swimmerView);
  await page.locator('#upstream').click();
  // #69: sample the reach-cleared celebration while the pilot swims (the highest reach it showed).
  await page.evaluate(() => {
    const w = /** @type {Window & { __clearedMax?: number }} */ (window);
    w.__clearedMax = 0;
    setInterval(() => {
      w.__clearedMax = Math.max(w.__clearedMax ?? 0, window.swimmerView?.journey.cleared ?? 0);
    }, 40);
  });
  await page.evaluate(() => {
    let resting = false;
    /**
     * @param {string} key
     * @param {boolean} down
     */
    const press = (key, down) =>
      window.dispatchEvent(new KeyboardEvent(down ? 'keydown' : 'keyup', { key }));
    window.__pilot = setInterval(() => {
      const v = window.swimmerView;
      if (!v) return;
      const j = v.journey;
      if (j.scene || v.paused) {
        for (const k of ['a', 'd', 'w']) press(k, false);
        return;
      }
      const [x, y, h] = v.state,
        want = Math.atan2(j.mark[1] - y, j.mark[0] - x);
      const err = ((((want - h) % (2 * Math.PI)) + 3 * Math.PI) % (2 * Math.PI)) - Math.PI;
      press('a', err > 0.12);
      press('d', err < -0.12);
      const level = j.stamina / j.staminaMax;
      if (level < 0.15) resting = true;
      else if (level > 0.65) resting = false;
      press('w', !resting);
    }, 20);
  });
  const seen = [],
    scene = async () => {
      await page.waitForFunction(() => window.swimmerView?.journey.scene, null, {
        timeout: 120000,
      });
      return inspect(page);
    };
  /** @param {number} option */
  const choose = async (option) => {
    // The outlet is read with Next, one voice a page; the others jump to their answers (#130).
    await toAnswers(page, (await inspect(page)).journey.scene !== 'outlet');
    await page.locator('#scene-options .answer').nth(option).click();
    await page.waitForFunction(
      () => !window.swimmerView?.journey.scene || window.swimmerView?.journey.scene === 'taste',
    );
  };
  s = await scene();
  assert.equal(s.journey.scene, 'outlet');
  assert.match(s.journey.sceneText ?? '', /Colder than your fins\./);
  seen.push('outlet');
  await choose(0);
  await waitTime(page, 1);
  await shot(page, 'journey');
  // #70: the corner gauge draws the stamina percent and the distance to the next mark from the C values.
  const gaugeTexts = await page.evaluate(() => (window.__tmGate?.texts() ?? []).map((x) => x.text));
  assert(
    gaugeTexts.some((x) => /^\d+%$/.test(x)) && gaugeTexts.some((x) => /^\d\.\d\d$/.test(x)),
    `corner gauge texts: ${gaugeTexts.join(' ')}`,
  );
  checks.push(
    'Upstream corner gauge: stamina percent and the distance to the next mark (domain units)',
  );
  checks.push('Upstream: HUD shows reach, stamina, Silt and the next mark while swimming');
  s = await scene();
  assert.equal(s.journey.scene, 'culvert');
  seen.push('culvert');
  await toAnswers(page);
  assert.deepEqual(await page.locator('#scene-options .answer').allTextContents(), [
    'Squeeze through the pipe (hard water, quick)',
    'Go round by the ditch (easy water, hold at the weir)',
  ]);
  // #73 (B2): the first two-way choice says nothing is picked for the player; no option is pressed for them.
  assert.match((await page.locator('#scene .scene-hint').textContent()) ?? '', /Nothing is picked/);
  assert.equal((await inspect(page)).journey.scene, 'culvert');
  await choose(0);
  s = await scene();
  assert.equal(s.journey.scene, 'eddy');
  assert.match(s.journey.sceneText ?? '', /shaking from the pipe/);
  seen.push('eddy');
  await choose(0);
  s = await scene();
  assert.equal(s.journey.scene, 'warm');
  seen.push('warm');
  await toAnswers(page);
  await page.locator('#scene-options .answer').first().click();
  await page.waitForFunction(() => window.swimmerView?.journey.scene === 'taste');
  s = await inspect(page);
  assert.match(s.journey.sceneText ?? '', /never warm/);
  seen.push('taste');
  await choose(0);
  s = await scene();
  assert.equal(s.journey.scene, 'reeds');
  seen.push('reeds');
  assert(
    (await page.locator('#scene.heavy').isVisible()) && (await page.locator('#banner').isHidden()),
  );
  assert.equal(s.journey.bannerShown, false);
  assert.equal(s.journey.cleared, 0);
  await shot(page, 'reeds');
  await toAnswers(page);
  assert.equal(await page.locator('#scene .scene-hint').count(), 0, 'the choice note shows once');
  const loud = s.journey.loud;
  await choose(1);
  s = await inspect(page);
  assert.equal(s.journey.silt, 0);
  assert.equal(s.journey.loud, loud);
  s = await scene();
  assert.equal(s.journey.scene, 'surge');
  seen.push('surge');
  assert(
    (await page.locator('#scene.heavy').isVisible()) && (await page.locator('#banner').isHidden()),
  );
  assert.match(s.journey.sceneText ?? '', /left the reeds early/);
  await choose(0);
  s = await scene();
  assert.equal(s.journey.scene, 'spring');
  seen.push('spring');
  assert.equal(s.journey.ending, 1);
  assert.match(s.journey.sceneText ?? '', /never looked back/);
  assert(
    (await page.locator('#scene.ending').isVisible()) && (await page.locator('#banner').isHidden()),
  );
  await toAnswers(page);
  await shot(page, 'spring');
  assert.equal(s.journey.cleared, 0);
  // #71: the ending's summary reads the journey: reaches, clock, sweeps, the pipe and leaving the reeds early.
  assert.deepEqual(await page.locator('#scene .summary dd').allTextContents(), [
    `${Math.min(5, s.journey.reach)} / 5`,
    `${s.journey.time.toFixed(1)} s`,
    `${s.journey.sweeps}×`,
    'through the pipe',
    'you left the reeds early',
  ]);
  checks.push('the ending summarises the way up from the journey values, with no banner');
  // #79: the ending and its summary repaint in Japanese and back (no new heavy-scene log, nothing stored).
  await page.locator('#lang').click();
  assert.match((await inspect(page)).journey.sceneText ?? '', /一度もふり返らなかった/);
  assert.deepEqual((await page.locator('#scene .summary dd').allTextContents()).slice(3), [
    '土管を抜けた',
    '先に葦を出た',
  ]);
  assert.equal(
    await page.locator('#scene-options .answer').first().textContent(),
    'もう一度のぼる',
  );
  await shot(page, 'spring-ja');
  await page.locator('#lang').click();
  assert.equal(
    await page.locator('#scene-options .answer').first().textContent(),
    'Swim upstream again',
  );
  checks.push('the ending and its summary repaint in Japanese and back');
  const clearedMax = await page.evaluate(
    () => /** @type {Window & { __clearedMax?: number }} */ (window).__clearedMax ?? 0,
  );
  assert(clearedMax >= 2, `reach-cleared celebration seen up to reach ${clearedMax}`);
  checks.push(
    `reach-cleared celebration shown through reach ${clearedMax}; none over the heavy scenes or the ending`,
  );
  assert(s.journey.heavy.length === 2 && s.journey.heavy.every((h) => h.banner === 0));
  await page.evaluate(() => clearInterval(window.__pilot ?? 0));
  checks.push(
    `Upstream played through in ${s.journey.time.toFixed(1)} s on the clock with ${s.journey.sweeps} sweeps: ${seen.join(' > ')}; heavy scenes reeds/surge with no banner`,
  );
  await toAnswers(page);
  await page.locator('#scene-options .answer').first().click();
  s = await inspect(page);
  assert.equal(s.journey.scene, 'outlet');
  assert(s.journey.time === 0);
  checks.push('Upstream restarts from the ending');

  const mobile = await browser.newContext({
    viewport: { width: 390, height: 844 },
    isMobile: true,
    hasTouch: true,
    deviceScaleFactor: 1,
  });
  const touch = await mobile.newPage();
  track(touch);
  await touch.goto(url);
  await touch.locator('#start').tap();
  const stroke = await boxOf(touch.locator('[data-control=stroke]'));
  const left = await boxOf(touch.locator('[data-control=left]'));
  const cdp = await mobile.newCDPSession(touch);
  /**
   * @param {{ x: number, y: number, width: number, height: number }} box
   * @param {number} id
   */
  const point = (box, id) => ({
    x: box.x + box.width / 2,
    y: box.y + box.height / 2,
    id,
    radiusX: 3,
    radiusY: 3,
    force: 1,
  });
  await cdp.send('Input.dispatchTouchEvent', {
    type: 'touchStart',
    touchPoints: [point(stroke, 1)],
  });
  await waitTime(touch, 0.5);
  await cdp.send('Input.dispatchTouchEvent', {
    type: 'touchStart',
    touchPoints: [point(stroke, 1), point(left, 2)],
  });
  s = await inspect(touch);
  await waitTime(touch, s.state[9] + 0.5);
  await cdp.send('Input.dispatchTouchEvent', { type: 'touchEnd', touchPoints: [] });
  await touch.waitForFunction(() => window.swimmerView?.held.length === 0);
  await touch.locator('#pause').tap();
  s = await inspect(touch);
  assert(s.state[3] > 0.05 && s.state[2] > 0.5 && s.held.length === 0);
  assert(await touch.evaluate(() => document.documentElement.scrollWidth <= innerWidth));
  await shot(touch, 'mobile');
  checks.push('390 px: simultaneous real touch strokes and steering; no horizontal overflow');
  await touch.goto(url);
  await touch.locator('#upstream').tap();
  await touch.waitForFunction(() => window.swimmerView?.journey.scene === 'outlet');
  const sizes390 = await touch.evaluate(() =>
    [...document.querySelectorAll('#scene p, #scene-options button')].map(
      (e) =>
        /** @type {[number, number, string]} */ ([
          parseFloat(getComputedStyle(e).fontSize),
          e.getBoundingClientRect().height,
          e.tagName,
        ]),
    ),
  );
  assert(
    sizes390.every(([font]) => font >= 14) &&
      sizes390.filter(([, , tag]) => tag === 'BUTTON').every(([, h]) => h >= 44),
  );
  assert(await touch.evaluate(() => document.documentElement.scrollWidth <= innerWidth));
  await toAnswers(touch);
  await touch.locator('#scene-options .answer').tap();
  await touch.waitForFunction(() => !window.swimmerView?.journey.scene);
  checks.push('390 px Upstream: scene text >= 14 px, buttons >= 44 px, no horizontal overflow');
  await mobile.close();

  // iPhone-sized screens, touch only: every visible word >= 14 CSS px, every target >= 44 x 44, the water > half the screen,
  // and a tap on the water (no keys, no buttons) swims Copperfin through the first reach of Upstream.
  /** @type {[string, { width: number, height: number }][]} */
  const phones = [
    ['portrait', { width: 375, height: 812 }],
    ['landscape', { width: 812, height: 375 }],
  ];
  for (const [orient, viewport] of phones) {
    const phone = await browser.newContext({
      viewport,
      isMobile: true,
      hasTouch: true,
      deviceScaleFactor: 3,
    });
    const p = await phone.newPage();
    track(p);
    await p.goto(url);
    await p.waitForFunction(() => window.__tmGate);
    const measure = () =>
      p.evaluate(() => {
        /** @param {Element} el */
        /** @param {Element} el */
        const seen = (el) => {
          const r = el.getBoundingClientRect(),
            cs = getComputedStyle(el);
          return (
            r.width > 0 &&
            r.height > 0 &&
            r.bottom > 0 &&
            r.right > 0 &&
            r.top < innerHeight &&
            r.left < innerWidth &&
            cs.visibility !== 'hidden' &&
            cs.display !== 'none'
          );
        };
        const small = [],
          tiny = [];
        const walk = document.createTreeWalker(document.body, NodeFilter.SHOW_TEXT);
        for (let n = walk.nextNode(); n; n = walk.nextNode()) {
          const el = n.parentElement;
          if (
            n.textContent?.trim() &&
            el &&
            !['SCRIPT', 'STYLE'].includes(el.tagName) &&
            seen(el) &&
            parseFloat(getComputedStyle(el).fontSize) < 14
          )
            small.push((n.textContent ?? '').trim().slice(0, 30));
        }
        for (const el of document.querySelectorAll(
          'button, a[href], input, summary, [role=button]',
        ))
          if (seen(el)) {
            const r = el.getBoundingClientRect();
            if (Math.min(r.width, r.height) < 44)
              tiny.push(el.id || (el.textContent ?? '').trim().slice(0, 20));
          }
        const water = document.getElementById('water'),
          gate = window.__tmGate;
        if (!water || !gate) throw new Error('missing #water or __tmGate');
        const c = water.getBoundingClientRect();
        return {
          small,
          tiny,
          area:
            (Math.min(c.width, innerWidth) * Math.min(c.height, innerHeight)) /
            (innerWidth * innerHeight),
          overflow: document.documentElement.scrollWidth > innerWidth,
          canvasText: gate.texts().map((t) => (t.px / gate.logical.h) * c.height),
        };
      });
    let m = await measure();
    assert.deepEqual(m.small, []);
    assert.deepEqual(m.tiny, []);
    assert(m.area >= 0.5 && !m.overflow, JSON.stringify(m));
    const tapHint = async () => {
      const h = await p.evaluate(() => window.__tmGate?.hint());
      if (!h) throw new Error('the gate gives no hint');
      const c = await p.evaluate((h) => {
        const water = document.getElementById('water'),
          gate = window.__tmGate;
        if (!water || !gate) throw new Error('missing #water or __tmGate');
        const r = water.getBoundingClientRect(),
          L = gate.logical;
        return { x: r.left + (h.x / L.w) * r.width, y: r.top + (h.y / L.h) * r.height };
      }, h);
      await p.touchscreen.tap(c.x, c.y);
    };
    await tapHint();
    await p.waitForFunction(() => window.__tmGate?.scene() === 'scene:outlet');
    // The hint goes from page to page of the scene and ends on its first answer (#130).
    while ((await p.evaluate(() => window.__tmGate?.scene())) === 'scene:outlet') await tapHint();
    await p.waitForFunction(() => window.__tmGate?.scene() === 'play');
    m = await measure();
    assert.deepEqual(m.small, []);
    assert.deepEqual(m.tiny, []);
    assert(!m.overflow);
    const x0 = (await inspect(p)).state[0];
    await tapHint();
    await p.waitForFunction(() => window.swimmerView?.aim);
    await p.waitForFunction(
      () => window.__tmGate?.goal() || window.swimmerView?.journey.scene,
      null,
      { timeout: 30000 },
    );
    s = await inspect(p);
    assert(s.journey.reach >= 1 && s.state[0] > x0, JSON.stringify(s.journey));
    m = await measure();
    assert(
      m.canvasText.every((px) => px >= 14),
      JSON.stringify(m.canvasText),
    );
    await toAnswers(p);
    await p.locator('#scene-options .answer').first().tap();
    await p.waitForFunction(() => window.__tmGate?.scene() === 'play');
    await p.locator('#reset').tap();
    assert.equal((await inspect(p)).journey.reach, 1); // a first tap only arms the restart
    await p.waitForFunction(
      () => document.getElementById('reset')?.textContent === 'Tap again to restart',
    );
    await shot(p, `phone-${orient}`);
    await phone.close();
    checks.push(
      `${viewport.width}x${viewport.height} touch only: text >= 14 px, targets >= 44 px, water ${Math.round(m.area * 100)} % of the screen; tapping the water clears the first reach; restart asks twice`,
    );
  }

  // M2 "Behind a post": the C wake in the browser. The hook advances the same C steps the page loop runs.
  const wakeUrl = `${url}wake.html`;
  /** @param {import('playwright').Page} p */
  const pageText = (p) =>
    p.evaluate(() => {
      /** @param {Element} el */
      const seen = (el) => {
        const r = el.getBoundingClientRect(),
          cs = getComputedStyle(el);
        return (
          r.width > 0 &&
          r.height > 0 &&
          cs.visibility !== 'hidden' &&
          cs.display !== 'none' &&
          !el.closest('[hidden]')
        );
      };
      const small = [],
        tiny = [];
      const walk = document.createTreeWalker(document.body, NodeFilter.SHOW_TEXT);
      for (let n = walk.nextNode(); n; n = walk.nextNode()) {
        const el = n.parentElement;
        if (
          n.textContent?.trim() &&
          el &&
          !['SCRIPT', 'STYLE'].includes(el.tagName) &&
          seen(el) &&
          parseFloat(getComputedStyle(el).fontSize) < 14
        )
          small.push((n.textContent ?? '').trim().slice(0, 30));
      }
      for (const el of document.querySelectorAll('button, a[href], input, summary, [role=button]'))
        if (seen(el)) {
          const r = el.getBoundingClientRect();
          if (Math.min(r.width, r.height) < 44)
            tiny.push(el.id || (el.textContent ?? '').trim().slice(0, 20));
        }
      return { small, tiny, overflow: document.documentElement.scrollWidth > innerWidth };
    });
  /**
   * @param {import('playwright').Page} p
   * @param {number} t
   */
  const runWake = (p, t) =>
    p.evaluate((t) => {
      const view = window.wakeView;
      if (!view) throw new Error('the page has no wakeView yet');
      while (view.state().t < t) view.advance(30);
      return view.state();
    }, t);
  /** @param {import('playwright').Page} p */
  const wakeState = async (p) => {
    const state = await p.evaluate(() => window.wakeView?.state());
    if (!state) throw new Error('the page has no wakeView yet');
    return state;
  };
  {
    const p = await browser.newPage({ viewport: { width: 1440, height: 900 } });
    track(p);
    /** @type {string[]} */
    const responses = [];
    p.on('response', (r) => {
      if (r.status() >= 400) responses.push(`${r.status()} ${r.url()}`);
    });
    await p.goto(url);
    await p.locator('a[href^="wake.html"]').click();
    await p.waitForFunction(() => window.wakeView);
    assert.deepEqual(responses, []);
    const t0 = (await wakeState(p)).t;
    await p.waitForTimeout(700);
    assert((await wakeState(p)).t > t0, 'the page loop advances the C wake by itself');
    let w = await runWake(p, 60);
    assert(
      w.periods >= 2 && w.st >= 0.16 && w.st <= 0.22 && w.cdMean > 1.3 && w.cdMean < 1.9,
      JSON.stringify(w),
    );
    await p.waitForTimeout(200);
    assert.match(
      (await p.locator('#wk-compare').textContent()) ?? '',
      /inside the band 0\.16–0\.22/,
    );
    assert(await p.locator('#wk-mark-st').isVisible());
    let m = await pageText(p);
    assert.deepEqual(m.small, []);
    assert.deepEqual(m.tiny, []);
    assert(!m.overflow);
    await shot(p, 'wake-150');
    checks.push(
      `wake.html Re 150 (6 cells/D, 60 D/U): St ${w.st.toFixed(3)} in 0.16–0.22, mean C_D ${w.cdMean.toFixed(2)}, ${w.periods} lift periods`,
    );
    await p.locator('#wk-preset-30').click();
    w = await runWake(p, 50);
    await p.waitForTimeout(200);
    assert(w.re === 30 && w.periods === 0 && w.clAmp < 0.01 && w.lr > 0.5, JSON.stringify(w));
    assert.match((await p.locator('#wk-regime').textContent()) ?? '', /STEADY/);
    await shot(p, 'wake-30');
    checks.push(
      `wake.html Re 30: no shedding (C_L amplitude ${w.clAmp.toFixed(4)}), closed wake ${w.lr.toFixed(2)} D`,
    );
    await p.locator('#wk-re').fill('100');
    w = await wakeState(p);
    assert(w.re === 100 && w.t < 1);
    checks.push('wake.html: the Re slider restarts the C wake at the chosen Re');
    await p.locator('#wk-pause').click();
    const frozen = (await wakeState(p)).t;
    await p.waitForTimeout(400);
    assert.equal((await wakeState(p)).t, frozen);
    checks.push('wake.html: pause stops the C steps');
    // #80: the wake page in Japanese, carried from the pool by ?lang=, and back to English by its button.
    await p.goto(`${url}?lang=ja`);
    assert.equal(await p.locator('.pool-link a').getAttribute('href'), 'wake.html?lang=ja');
    await p.locator('.pool-link a').click();
    await p.waitForFunction(() => window.wakeView);
    assert.equal(await p.evaluate(() => document.documentElement.lang), 'ja');
    assert.match((await p.locator('#wk-re-help').textContent()) ?? '', /つまみを動かすと/);
    assert.match((await p.locator('#wk-regime').textContent()) ?? '', /開始/);
    // #74 (B3): the page says how to read it: a separate solver, the slider, the buttons and the numbers.
    assert.equal(await p.locator('.wk-guide li').count(), 4);
    assert.match((await p.locator('.wk-guide').textContent()) ?? '', /泳ぎとは別の計算/);
    await p.locator('#lang').click();
    assert.match((await p.locator('#wk-re-help').textContent()) ?? '', /Moving the slider/);
    assert.match((await p.locator('.wk-guide').textContent()) ?? '', /A separate solver/);
    assert.equal(await p.locator('#wk-back').getAttribute('href'), 'index.html?lang=en');
    assert.equal(
      await p.evaluate(
        () =>
          Object.keys(localStorage).filter((k) => k !== 'current-swimmer.records.v1').length +
          sessionStorage.length,
      ),
      0,
    );
    checks.push(
      'wake.html: opens in the pool page language, switches with its own button, reads as a separate solver; nothing is stored',
    );
    await p.close();
    for (const viewport of [
      { width: 1024, height: 768 },
      { width: 1440, height: 900 },
    ]) {
      const q = await browser.newPage({ viewport });
      track(q);
      await q.goto(wakeUrl);
      await q.waitForFunction(() => window.wakeView);
      m = await pageText(q);
      assert.deepEqual(m.small, []);
      assert.deepEqual(m.tiny, []);
      assert(!m.overflow, `${viewport.width}: horizontal overflow`);
      await q.close();
    }
    /** @type {[string, { width: number, height: number }][]} */
    const wakePhones = [
      ['portrait', { width: 390, height: 844 }],
      ['landscape', { width: 844, height: 390 }],
    ];
    for (const [name, viewport] of wakePhones) {
      const ctx = await browser.newContext({
        viewport,
        isMobile: true,
        hasTouch: true,
        deviceScaleFactor: 2,
      });
      const q = await ctx.newPage();
      track(q);
      await q.goto(wakeUrl);
      await q.waitForFunction(() => window.wakeView);
      await q.locator('#wk-preset-200').tap();
      w = await runWake(q, 40);
      await q.waitForTimeout(200);
      m = await pageText(q);
      assert.deepEqual(m.small, []);
      assert.deepEqual(m.tiny, []);
      assert(!m.overflow, `${name}: horizontal overflow`);
      await shot(q, `wake-${name}`);
      await ctx.close();
      checks.push(
        `wake.html ${viewport.width}x${viewport.height} touch: text >= 14 px, targets >= 44 px, no horizontal overflow (Re 200 St ${w.st.toFixed(3)})`,
      );
    }
    checks.push(
      'wake.html 1024 and 1440 px wide: text >= 14 px, targets >= 44 px, no horizontal scroll',
    );
  }

  const fallback = await browser.newPage({ viewport: { width: 1280, height: 800 } });
  track(fallback);
  await fallback.route('**/assets/**', (route) => route.fulfill({ status: 404, body: '' }));
  await fallback.goto(url);
  await fallback.waitForFunction(() => window.swimmerView);
  assert.deepEqual((await inspect(fallback)).art, [false, false]);
  assert(await fallback.locator('#art-warning').isVisible());
  await fallback.locator('#start').click();
  await fallback.keyboard.down('w');
  await waitTime(fallback, 0.5);
  await fallback.keyboard.up('w');
  assert((await inspect(fallback)).state[3] > 0.05);
  checks.push('both assets missing: readable marker and C physics remain usable');
  await fallback.close();
  assert.deepEqual(errors, []);
  assert.deepEqual(external, []);
  checks.push('page errors 0; external requests 0');
  const sizes = [];
  for (const file of [
    'before',
    'title',
    'swim',
    'model',
    'mobile',
    'journey',
    'reeds',
    'spring',
    'spring-ja',
    'phone-portrait',
    'phone-landscape',
  ])
    sizes.push({
      file: `${images}/${file}.jpg`,
      bytes: (await stat(`${images}/${file}.jpg`)).size,
    });
  const summary = { checks, errors, externalRequests: external, images: sizes };
  await writeFile('out/smoke.json', `${JSON.stringify(summary, null, 2)}\n`);
  console.log(JSON.stringify(summary, null, 2));
} finally {
  await browser.close();
  await new Promise((resolve) => server.close(resolve));
}

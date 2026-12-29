// The reading panel of a story scene (#130): one voice at a time, the picture behind it, the lines already read.
// Nothing here is timed: a page waits until Next, an answer or Skip is pressed.

/** @typedef {import('./voices.js').Page} Page */
/**
 * @typedef {object} Shown
 * @property {string} title
 * @property {string} tone '', 'heavy' or 'ending'
 * @property {Page[]} pages
 * @property {string} hint one line on the last page about how to answer, or ''
 * @property {string[]} options
 * @property {HTMLElement | null} result the card of a 'result' page
 * @property {(option: number) => void} answer
 * @property {(() => void) | null} leave the way out beside the last answer, null while the run goes on
 * @property {() => string[][]} lines the scene's lines in the language of the moment, for the history
 */
/**
 * @param {object} parts
 * @param {HTMLElement} parts.box
 * @param {(key: string) => string} parts.label words of the panel itself
 * @param {(who: string) => string} parts.name
 * @param {(who: string) => string} parts.face address of the speaker's portrait
 */
export function createStoryView({ box, label, name, face }) {
  /** @param {string} id */
  const part = (id) => {
    const element = box.querySelector(`#${id}`);
    if (!(element instanceof HTMLElement)) throw new Error(`missing #${id}`);
    return element;
  };
  const title = part('scene-title'),
    count = part('scene-count'),
    art = part('scene-art'),
    text = part('scene-text'),
    options = part('scene-options'),
    log = part('scene-log'),
    history = part('scene-history');
  /** @type {Shown | null} */
  let shown = null;
  let at = 0,
    lastWho = '',
    picture = '';
  /** @type {{ lines: () => string[][], line: number }[]} */
  let read = [];

  /**
   * @param {string} tag
   * @param {string} className
   * @param {string} [words]
   */
  const make = (tag, className, words = '') => {
    const element = document.createElement(tag);
    element.className = className;
    element.textContent = words;
    return element;
  };
  /**
   * @param {string} words
   * @param {string} className
   * @param {() => void} press
   */
  const button = (words, className, press) => {
    const element = document.createElement('button');
    element.type = 'button';
    element.className = className;
    element.textContent = words;
    element.addEventListener('click', press);
    return element;
  };
  /** @type {Map<string, HTMLImageElement>} */
  const portraits = new Map();
  /**
   * The portrait of a speaker: one element for all of their pages, so that it does not blink when a page turns.
   * @param {string} who
   */
  function portrait(who) {
    const kept = portraits.get(who);
    if (kept) return kept;
    const head = document.createElement('img');
    head.className = 'voice-face';
    head.alt = '';
    head.src = face(who);
    head.addEventListener('error', () => {
      head.remove();
      portraits.delete(who);
    });
    portraits.set(who, head);
    return head;
  }
  /** @param {Page} page */
  function voice(page) {
    const frame = make('div', `sheet ${page.kind}`);
    if (page.side) frame.dataset.side = page.side;
    if (page.who) {
      const head = portrait(page.who);
      const tag = make('p', 'voice-name');
      tag.append(make('b', '', name(page.who)));
      if (page.who !== lastWho) tag.classList.add('turned');
      if (page.kind === 'voice') tag.append(' ', make('span', 'voice-from', label('sc-wire')));
      frame.append(head, tag);
    }
    if (page.kind === 'system') frame.append(make('p', 'voice-label', label('sc-note')));
    frame.append(make('p', 'voice-words', page.text));
    lastWho = page.who;
    return frame;
  }
  /** @param {number} next */
  function turn(next) {
    if (!shown) return;
    at = Math.max(0, Math.min(shown.pages.length - 1, next));
    draw();
  }
  function draw() {
    if (!shown) return;
    const now = shown,
      page = now.pages[at],
      last = at === now.pages.length - 1;
    title.textContent = now.title;
    count.textContent = `${at + 1} / ${now.pages.length}`;
    log.textContent = label('sc-log');
    history.hidden = true;
    box.className = [
      now.tone,
      `page-${page.kind}`,
      art.classList.contains('ready') ? 'has-art' : '',
    ].join(' ');
    if (page.line >= 0 && page.line < now.lines().length) {
      const from = read.at(-1);
      if (from?.lines !== now.lines || from.line < page.line)
        read.push({ lines: now.lines, line: page.line });
    }
    text.replaceChildren(page.kind === 'result' && now.result ? now.result : voice(page));
    options.replaceChildren();
    if (last) {
      if (now.hint) text.append(make('p', 'scene-hint', now.hint));
      now.options.forEach((words, option) => {
        options.append(
          button(words, option ? 'answer' : 'answer primary', () => now.answer(option)),
        );
      });
      if (now.leave) options.append(button(label('sc-leave'), 'answer leave', now.leave));
    } else
      options.append(
        button(label('sc-next'), 'next primary', () => turn(at + 1)),
        button(label('sc-skip'), 'skip', () => turn(now.pages.length - 1)),
      );
    options.dataset.kind = last ? 'answers' : 'reading';
    text.scrollTop = 0;
    const first = options.firstElementChild;
    if (first instanceof HTMLElement) first.focus({ preventScroll: true });
  }
  log.addEventListener('click', () => {
    history.hidden = !history.hidden;
    log.textContent = label(history.hidden ? 'sc-log' : 'sc-log-close');
    history.replaceChildren(
      ...read.map(({ lines, line }) => {
        const [who, words] = lines()[line],
          row = make('div', who ? 'row' : 'row narrate');
        row.append(make('b', '', who ? name(who) : ''), make('p', '', words));
        return row;
      }),
    );
    history.scrollTop = history.scrollHeight;
  });
  // A key held down turns one page only: without this a long Enter would run through the scene and answer it.
  box.addEventListener(
    'keydown',
    (e) => {
      if (e.repeat && (e.key === 'Enter' || e.key === ' ')) e.preventDefault();
    },
    true,
  );

  return {
    /** @param {Shown} scene */
    open(scene) {
      shown = scene;
      at = 0;
      lastWho = '';
      // The portraits of this scene are asked for now, so that a face is there when its page comes.
      for (const who of new Set(scene.pages.map((page) => page.who))) if (who) portrait(who);
      draw();
    },
    /**
     * The open scene in another language: the same line stays on screen, although the page numbers differ.
     * @param {Shown} scene
     */
    reword(scene) {
      const line = shown?.pages[at]?.line ?? -1;
      shown = scene;
      if (read.length) {
        const from = read.at(-1)?.lines;
        read = read.map((entry) =>
          entry.lines === from ? { ...entry, lines: scene.lines } : entry,
        );
      }
      turn(
        Math.max(
          0,
          scene.pages.findIndex((page) => page.line >= line),
        ),
      );
    },
    /** @param {string} src the picture of the scene, '' for none; it fades in when it arrives, reading never waits */
    picture(src) {
      if (src === picture) return;
      picture = src;
      art.classList.remove('ready');
      art.replaceChildren();
      if (!src) return;
      const image = new Image();
      image.alt = '';
      image.src = src;
      image
        .decode()
        .then(() => {
          if (picture !== src) return;
          art.append(image);
          art.classList.add('ready');
          box.classList.add('has-art');
        })
        .catch(() => {
          // No picture: the scene reads on the plain panel.
        });
    },
    /** A new night starts with an empty history. */
    forget() {
      read = [];
    },
    /** What is on screen, for the automated checks. */
    view() {
      const page = shown?.pages[at];
      return {
        page: at,
        pages: shown?.pages.length ?? 0,
        kind: page?.kind ?? null,
        who: page?.who ?? '',
        all: shown?.pages.map((p) => p.text).join('\n') ?? '',
        art: art.classList.contains('ready') ? picture : '',
      };
    },
  };
}

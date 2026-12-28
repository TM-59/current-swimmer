// The shared how-to-play page. The original is templates/game-help/help.js in project-context (rules: services/game-help.md).
// Copy it into the game's repository and do not change the copy; words and pictures belong to the game (help_text.js).
//
// TmHelp.mount({
//   text:   { ja: {...}, en: {...} }   goal: [line] / loop: [3 to 5 lines] / controls: [[action, PC, touch]] / lose: [line] / first: [3 lines] / unique: [[word, line]]
//   icons:  one picture per loop step (SVG content, viewBox 0 0 64 40)
//   lang:   () => 'ja' | 'en'          setLang: (code) => {}
//   button: () => the "How to play" button of the current screen (an element, or {x,y,w,h} in CSS px)
//   pause:  (on) => {}                 stop and resume the game
//   place:  () => whatever must be the same after closing   clock: () => game time or number of moves
//   play:   () => {}                   for the check: reach the playing screen the normal way
//   extra:  [{ text: {ja, en}, run }]  more buttons at the bottom (optional; pressing one closes the page, then runs it)
// })
/**
 * @typedef {'ja' | 'en'} HelpLang
 * @typedef {{ goal: string[], first: string[], loop: string[], controls: string[][], lose: string[], unique: string[][] }} HelpText
 * @typedef {{ x: number, y: number, w: number, h: number }} HelpRect
 * @typedef {{
 *   text: Record<HelpLang, HelpText>, icons: string[], lang: () => string, setLang: (code: HelpLang) => void,
 *   button: () => Element | HelpRect | null, pause: (on: boolean) => void, place: () => unknown, clock: () => number,
 *   play: () => void, extra?: { text: Record<HelpLang, string>, run: () => void }[]
 * }} HelpOptions
 */
(() => {
  /** @type {Record<HelpLang, Record<string, string>>} */
  const WORDS = {
    ja: {
      title: '遊び方',
      close: '閉じる',
      goal: '目指す事',
      loop: '1 回の流れ',
      controls: '操作',
      lose: 'うまくいかない時',
      first: '最初にやる事',
      unique: 'この作品の言葉',
      act: 'やる事',
      pc: 'PC',
      touch: 'スマホ',
    },
    en: {
      title: 'How to play',
      close: 'Close',
      goal: 'Goal',
      loop: 'How a round goes',
      controls: 'Controls',
      lose: 'When things go wrong',
      first: 'Do this first',
      unique: 'Words you will see',
      act: 'Action',
      pc: 'PC',
      touch: 'Phone',
    },
  };
  /** @type {(keyof HelpText)[]} */
  const ORDER = ['goal', 'first', 'loop', 'controls', 'lose', 'unique'];
  const CSS = `
#tmhelp{position:fixed;inset:0;z-index:1000;overflow-y:auto;overscroll-behavior:contain;touch-action:pan-y;-webkit-overflow-scrolling:touch;
  background:var(--tmhelp-bg,#10181c);color:var(--tmhelp-ink,#f2f5ee);font:16px/1.55 system-ui,-apple-system,"Hiragino Sans","Noto Sans JP",sans-serif;-webkit-text-size-adjust:100%;text-align:left}
#tmhelp[hidden]{display:none}
#tmhelp *{box-sizing:border-box;margin:0;padding:0}
#tmhelp .in{max-width:760px;margin:0 auto;padding:0 max(14px,env(safe-area-inset-right)) max(24px,env(safe-area-inset-bottom)) max(14px,env(safe-area-inset-left))}
#tmhelp .bar{position:sticky;top:0;z-index:1;display:flex;align-items:center;justify-content:space-between;gap:12px;padding:max(8px,env(safe-area-inset-top)) 56px 8px 0;background:var(--tmhelp-bg,#10181c)}
#tmhelp h2{font-size:21px;line-height:1.3}
#tmhelp h3{font-size:16px;color:var(--tmhelp-accent,#ffd76a);margin:18px 0 6px}
#tmhelp button{font:inherit;font-weight:700;min-width:88px;min-height:46px;padding:6px 16px;border:0;border-radius:10px;background:var(--tmhelp-accent,#ffd76a);color:#1b1b14;touch-action:manipulation}
#tmhelp .row{margin-top:18px}
#tmhelp ol{list-style:none;display:grid;gap:8px}
#tmhelp ol.loop{grid-template-columns:repeat(auto-fit,minmax(150px,1fr))}
#tmhelp ol.loop li{border:1px solid var(--tmhelp-line,rgba(255,255,255,.25));border-radius:10px;padding:8px}
#tmhelp ol.loop svg{display:block;width:100%;height:64px;margin-bottom:4px}
#tmhelp .n{display:inline-block;min-width:1.4em;font-weight:700;color:var(--tmhelp-accent,#ffd76a)}
#tmhelp table{width:100%;border-collapse:collapse}
#tmhelp th,#tmhelp td{padding:6px 8px 6px 0;vertical-align:top;text-align:left;font-size:15px;overflow-wrap:anywhere;border-bottom:1px solid var(--tmhelp-line,rgba(255,255,255,.25))}
#tmhelp dt{font-weight:700;margin-top:8px}
`;

  /** @param {HelpOptions} o */
  function mount(o) {
    const style = document.createElement('style');
    style.textContent = CSS;
    document.head.appendChild(style);
    const root = document.createElement('div');
    root.id = 'tmhelp';
    root.hidden = true;
    root.setAttribute('role', 'dialog');
    root.setAttribute('aria-modal', 'true');
    document.body.appendChild(root);
    /** @param {string} tag @param {string} [text] @param {string} [cls] */
    const el = (tag, text, cls) => {
      const e = document.createElement(tag);
      if (text !== undefined) e.textContent = text;
      if (cls) e.className = cls;
      return e;
    };
    /** @param {string} text @param {() => void} run */
    const button = (text, run) => {
      const b = document.createElement('button');
      b.type = 'button';
      b.textContent = text;
      b.addEventListener('click', run);
      return b;
    };
    let openedAt = 0;
    /** @type {HTMLElement | null} */
    let closeBtn = null;

    const body = {
      /** @param {string[]} list */
      lines: (list) => {
        const d = el('div');
        for (const t of list) d.appendChild(el('p', t));
        return d;
      },
      /** @param {string[]} list @param {string[]} [icons] */
      steps: (list, icons) => {
        const ol = el('ol', undefined, icons ? 'loop' : '');
        list.forEach((t, i) => {
          const li = el('li');
          if (icons)
            li.insertAdjacentHTML(
              'beforeend',
              `<svg viewBox="0 0 64 40" aria-hidden="true">${icons[i]}</svg>`,
            );
          li.appendChild(el('span', `${i + 1}. `, 'n'));
          li.appendChild(document.createTextNode(t));
          ol.appendChild(li);
        });
        return ol;
      },
      /** @param {string[][]} rows @param {Record<string, string>} w */
      table: (rows, w) => {
        const t = el('table');
        [[w.act, w.pc, w.touch], ...rows].forEach((r, i) => {
          const tr = el('tr');
          for (const c of r) tr.appendChild(el(i ? 'td' : 'th', c));
          t.appendChild(tr);
        });
        return t;
      },
      /** @param {string[][]} list */
      words: (list) => {
        const dl = el('dl');
        for (const [t, d] of list) {
          dl.appendChild(el('dt', t));
          dl.appendChild(el('dd', d));
        }
        return dl;
      },
    };

    function render() {
      const lang = o.lang() === 'ja' ? 'ja' : 'en';
      const w = WORDS[lang],
        t = o.text[lang];
      root.textContent = '';
      root.lang = lang;
      root.setAttribute('aria-label', w.title);
      const box = el('div', undefined, 'in'),
        bar = el('div', undefined, 'bar');
      bar.appendChild(el('h2', w.title));
      closeBtn = button(w.close, close);
      bar.appendChild(closeBtn);
      box.appendChild(bar);
      for (const id of ORDER) {
        const s = el('section');
        s.dataset.help = id;
        s.appendChild(el('h3', w[id]));
        const b =
          id === 'loop'
            ? body.steps(t.loop, o.icons)
            : id === 'first'
              ? body.steps(t.first)
              : id === 'controls'
                ? body.table(t.controls, w)
                : id === 'unique'
                  ? body.words(t.unique)
                  : body.lines(t[id]);
        b.dataset.body = id;
        s.appendChild(b);
        box.appendChild(s);
      }
      for (const x of o.extra || []) {
        const row = el('div', undefined, 'row');
        row.appendChild(
          button(x.text[lang], () => {
            if (close()) x.run();
          }),
        );
        box.appendChild(row);
      }
      root.appendChild(box);
    }

    function open() {
      if (!root.hidden) return;
      o.pause(true);
      render();
      root.hidden = false;
      root.scrollTop = 0;
      openedAt = performance.now();
    }
    /** @returns {boolean} whether the page is closed now */
    function close() {
      // Ignore the same finger movement that opened the page
      if (!root.hidden && performance.now() - openedAt < 300) return false;
      if (root.hidden) return true;
      root.hidden = true;
      o.pause(false);
      return true;
    }
    window.addEventListener(
      'keydown',
      (e) => {
        if (root.hidden) return;
        e.stopImmediatePropagation(); // keep the keys away from the game while the page is open
        if (e.key === 'Escape') close();
      },
      true,
    );

    /** @param {Element | HelpRect | null} t */
    const rect = (t) => {
      if (!t) return null;
      if (!(t instanceof Element)) return t;
      const r = t.getBoundingClientRect();
      return r.width > 0 && r.height > 0 ? { x: r.x, y: r.y, w: r.width, h: r.height } : null;
    };
    const page = /** @type {any} */ (window);
    page.__tmHelp = {
      button: () => (root.hidden ? rect(o.button()) : null),
      closeButton: () => (root.hidden ? null : rect(closeBtn)),
      isOpen: () => !root.hidden,
      root: () => root,
      sections: () =>
        Object.fromEntries(
          [...root.querySelectorAll('[data-body]')].map((e) => [
            e.getAttribute('data-body'),
            e.textContent,
          ]),
        ),
      place: () => JSON.stringify(o.place()),
      clock: () => o.clock(),
      /** @param {HelpLang} code */
      lang: (code) => o.setLang(code),
      play: () => o.play(),
    };
    return { open, close };
  }
  /** @type {any} */ (window).TmHelp = { mount };
})();

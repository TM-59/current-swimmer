// Words for "Upstream". The scenes open where the C journey (src/journey.c) says; their words are the story.* keys of web/i18n.js.
/**
 * A line of a scene: who speaks (a name key of web/i18n.js, '' for narration) and the words' table key, or a
 * function of the two choices that returns the key.
 * @typedef {[string, string | ((route: number, stay: number) => string)]} Line
 */
/**
 * @typedef {object} Story
 * @property {Line[]} [lines]
 * @property {Line[][]} [endings]
 * @property {string} [note] how the game works, never part of what somebody says
 * @property {string[]} options
 * @property {boolean} [heavy]
 */
/** @type {Record<string, Story>} */
export const STORY = {
  outlet: {
    lines: [
      ['', 'story.outlet.0'],
      ['name.silt', 'story.outlet.1'],
      ['name.silt', 'story.outlet.2'],
      ['name.copperfin', 'story.outlet.3'],
    ],
    note: 'story.outlet.4',
    options: ['story.outlet.opt0'],
  },
  culvert: {
    lines: [
      ['', 'story.culvert.0'],
      ['name.silt', 'story.culvert.1'],
      ['name.silt', 'story.culvert.2'],
      ['name.copperfin', 'story.culvert.3'],
    ],
    options: ['story.culvert.opt0', 'story.culvert.opt1'],
  },
  eddy: {
    lines: [
      [
        '',
        /** @param {number} route */
        (route) => (route === 1 ? 'story.eddy.0ditch' : 'story.eddy.0pipe'),
      ],
      ['', 'story.eddy.1'],
      ['name.silt', 'story.eddy.2'],
      ['name.copperfin', 'story.eddy.3'],
    ],
    options: ['story.eddy.opt0'],
  },
  warm: {
    lines: [
      ['name.copperfin', 'story.warm.0'],
      ['', 'story.warm.1'],
    ],
    options: ['story.warm.opt0'],
  },
  taste: {
    lines: [
      ['name.silt', 'story.taste.0'],
      ['name.silt', 'story.taste.1'],
      ['name.silt', 'story.taste.2'],
      ['name.copperfin', 'story.taste.3'],
      ['name.silt', 'story.taste.4'],
    ],
    options: ['story.taste.opt0'],
  },
  reeds: {
    heavy: true,
    lines: [
      ['', 'story.reeds.0'],
      ['name.silt', 'story.reeds.1'],
      ['name.silt', 'story.reeds.2'],
      ['name.copperfin', 'story.reeds.3'],
      ['name.silt', 'story.reeds.4'],
    ],
    options: ['story.reeds.opt0', 'story.reeds.opt1'],
  },
  surge: {
    heavy: true,
    lines: [
      ['', 'story.surge.0'],
      ['', 'story.surge.1'],
      ['name.copperfin', 'story.surge.2'],
      [
        '',
        /**
         * @param {number} _route
         * @param {number} stay
         */
        (_route, stay) => (stay === 1 ? 'story.surge.3left' : 'story.surge.3stayed'),
      ],
    ],
    options: ['story.surge.opt0'],
  },
  spring: {
    endings: [
      [
        ['', 'story.spring.cold'],
        ['', 'story.spring.stay1'],
        ['', 'story.spring.stay2'],
        ['', 'story.spring.stay3'],
      ],
      [
        ['', 'story.spring.cold'],
        ['', 'story.spring.left1'],
        ['', 'story.spring.left2'],
        ['', 'story.spring.left3'],
      ],
    ],
    options: ['story.spring.opt0'],
  },
};
export const SCENES = ['outlet', 'culvert', 'eddy', 'warm', 'taste', 'reeds', 'surge', 'spring'];

/**
 * Who speaks, and on which side of the panel: the same side in every scene. Both are always in the water you see.
 * @type {Record<string, import('./voices.js').Cast>}
 */
export const CAST = {
  'name.copperfin': { side: 'left', here: null },
  'name.silt': { side: 'right', here: null },
};
/**
 * The lines of a scene on this journey, [speaker's key or '', key of the words].
 * @param {Story} s
 * @param {{ route: number, stay: number, ending: number }} journey
 * @returns {string[][]}
 */
export function linesOf(s, { route, stay, ending }) {
  const lines = s.endings ? s.endings[ending === 1 ? 1 : 0] : (s.lines ?? []);
  return lines.map(([who, words]) => [
    who,
    typeof words === 'function' ? words(route, stay) : words,
  ]);
}

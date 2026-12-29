// Types of the WebAssembly module that `make web` (scripts/build-web.sh) builds as dist/physics.js
// from the C sources (the EXPORTED_FUNCTIONS list). Used only by `tsc --checkJs`; nothing is emitted.

/** Pointers are byte offsets into HEAPF32's buffer. */
interface SwimmerModule {
  HEAPF32: Float32Array;
  _view_init(): number;
  _view_step(turn: number, stroke: number): void;
  _view_state(): number;
  _view_field(): number;
  _jw_init(): number;
  _jw_step(turn: number, stroke: number): void;
  _jw_answer(option: number): number;
  _jw_state(): number;
  _jw_field(): number;
  _wv_init(reynolds: number, cellsPerDiameter: number): number;
  _wv_step(steps: number): void;
  _wv_state(): number;
  _wv_field(): number;
  _wv_trace(): number;
  _wv_trace_count(): number;
  _wv_trace_dt(): number;
}

/** Loaded by the classic script dist/physics.js before web/app.js and web/wake.js run. */
declare function createSwimmer(): Promise<SwimmerModule>;

/** One heavy scene as it opened: whether a banner or a loud readout was still showing. */
interface HeavyEntry {
  id: string;
  banner: number;
  loud: number;
  bannerShown: boolean;
}

/** window.swimmerView: read-only diagnostics of web/app.js for scripts/smoke.mjs. */
interface SwimmerView {
  mode: string;
  paused: boolean;
  art: boolean[];
  /** The C state of the running mode (see state() in web/app.js). */
  state: number[];
  held: string[];
  trail: number;
  aim: boolean;
  journey: {
    scene: string | null;
    reach: number;
    banner: number;
    bannerShown: boolean;
    /** The reach count shown by the reach-cleared celebration, 0 when none is showing (#69). */
    cleared: number;
    stamina: number;
    staminaMax: number;
    mark: number[];
    time: number;
    sweeps: number;
    silt: number;
    route: number;
    stay: number;
    ending: number;
    loud: number;
    hold: number[];
    /** 1 while winded (jw_state[21]): strokes do nothing until the stamina is back past 35 %. */
    winded: number;
    heavy: HeavyEntry[];
    /** the words of every page of the open scene */
    sceneText: string;
    /** the page of the open scene (web/story-view.js view()), null when no scene is open */
    story: StoryShown | null;
  };
  /** The music player (web/bgm.js) for scripts/bgm-smoke.mjs. */
  music: BgmView;
}

/** What the reading panel shows (web/story-view.js). */
interface StoryShown {
  page: number;
  pages: number;
  kind: string | null;
  who: string;
  /** the words of every page of the scene, one page a line */
  all: string;
  /** address of the picture on screen, '' while there is none */
  art: string;
}

/** What the music player asks for and what it plays (web/bgm.js). */
interface BgmView {
  cue: { track: string; gain: number };
  want: string | null;
  playing: string;
  gain: number;
  muted: boolean;
  unlocked: boolean;
  running: boolean;
  fetched: string[];
  loaded: string[];
  failed: string[];
  /** Output RMS in dBFS. */
  level: number;
}

/** The C wake readout of web/wake.js (src/wake_web.c, by name). */
interface WakeReadout {
  t: number;
  re: number;
  cd: number;
  cl: number;
  st: number;
  cdMean: number;
  clAmp: number;
  periods: number;
  nx: number;
  ny: number;
  n: number;
  lr: number;
  div: number;
  from: number;
  sweeps: number;
}

/** window.wakeView: the wake page's readout and controls for scripts/smoke.mjs. */
interface WakeView {
  state(): WakeReadout;
  advance(steps: number): void;
  start(re: number): void;
  roshko(re: number): number;
}

/** Common test hook of the playability gate (read-only; canvas pixels). */
interface TmGate {
  version: number;
  readonly logical: { w: number; h: number };
  scene(): string;
  goal(): boolean;
  texts(): { text: string; px: number }[];
  targets(): unknown[];
  player(): { x: number; y: number } | null;
  hint(): { x: number; y: number } | null;
  /** The language the screen words are shown in ('en' or 'ja', #68). */
  lang(): string;
}

type HelpLang = 'ja' | 'en';
/** What web/help.js asks of the game; its header explains each entry. */
interface HelpOptions {
  text: Record<HelpLang, object>;
  icons: string[];
  lang: () => string;
  setLang: (lang: HelpLang) => void;
  button: () => Element | null;
  pause: (on: boolean) => void;
  place: () => unknown;
  clock: () => number;
  play: () => void;
  extra?: { text: Record<HelpLang, string>; run: () => void }[];
}

interface Window {
  /** The shared how-to-play page (web/help.js). */
  readonly TmHelp: { mount(options: HelpOptions): { open(): void; close(): void } };
  readonly swimmerView?: SwimmerView;
  readonly recordsView?: {
    unlocked: number;
    total: number;
    percent: number;
    stage: number;
    stageCount: number;
    stageSrc: string;
    open: boolean;
    previewStage(idx: number | null): void;
  };
  wakeView?: WakeView;
  __tmGate?: TmGate;
  /** The interval of the in-page pilot of scripts/smoke.mjs. */
  __pilot?: ReturnType<typeof setInterval>;
  __away?: ReturnType<typeof setInterval>;
}

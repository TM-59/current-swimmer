// Words and pictures of the how-to-play page. The numbers come from src/journey.c (scripts/help-check.mjs compares them).
const FISH = '#5fd0c0';
const FIN = '#e39a62';
const RING = '#f4ead2';
const WATER = '#8fc4e8';
/** @param {number} x @param {number} y */
const fish = (x, y) =>
  `<g transform="translate(${x} ${y})"><path d="M-7 0l-8-6v12z" fill="${FIN}"/><ellipse rx="9" ry="5" fill="${FISH}"/><circle cx="5" cy="-1" r="1.2" fill="#10181c"/></g>`;
/** @param {number} x @param {number} y */
const ring = (x, y) =>
  `<circle cx="${x}" cy="${y}" r="8" fill="none" stroke="${RING}" stroke-width="2" stroke-dasharray="4 3"/>`;
const current = `<path d="M60 8H46M50 4l-4 4 4 4M60 32H46M50 28l-4 4 4 4" fill="none" stroke="${WATER}" stroke-width="2"/>`;

export const icons = [
  `<rect x="8" y="7" width="48" height="17" rx="4" fill="none" stroke="${RING}" stroke-width="2"/><path d="M14 13h36M14 18h24" stroke="${RING}" stroke-width="2"/><rect x="14" y="28" width="36" height="8" rx="3" fill="${FISH}"/>`,
  `${ring(50, 20)}${fish(18, 20)}<path d="M30 20h8M35 16l4 4-4 4" fill="none" stroke="${RING}" stroke-width="2"/>`,
  `${current}${fish(28, 20)}<path d="M12 33h28" stroke="${RING}" stroke-width="5"/><path d="M12 33h10" stroke="${FIN}" stroke-width="5"/>`,
  `${ring(34, 18)}${fish(34, 18)}<path d="M34 4a14 14 0 0 1 14 14" fill="none" stroke="${FIN}" stroke-width="3"/>`,
  `${fish(16, 20)}<path d="M30 20h16M40 14l6 6-6 6" fill="none" stroke="${RING}" stroke-width="2.5"/><path d="M54 6v28" stroke="${WATER}" stroke-width="3"/>`,
];

export const text = {
  ja: {
    goal: [
      '魚のコッパーフィンを泳がせ、流れに逆らって川をのぼる。',
      '物語「川をのぼる」には 5 つの区間がある。点線の輪をたどると、次の区間へ進む。',
    ],
    first: [
      '「川をのぼる」を押し、話を読んで答えを押す。',
      '点線の輪のあたりを押す。魚が自分で向きを変え、そこへ泳ぐ。',
      '息切れの前に手を離し、スタミナが戻るまで待つ。',
    ],
    loop: [
      '話を読み、答えを押す',
      '点線の輪へ泳ぐ',
      'スタミナが減ったら、かくのをやめて休む',
      'だいだいの弧が出たら、輪の中でこらえる',
      '輪を全部たどり、次の区間へ',
    ],
    controls: [
      [
        '行きたい所へ泳ぐ',
        '水をクリック(押し続けると泳ぎ続ける)',
        '水をタップ(押し続けると泳ぎ続ける)',
      ],
      ['向きを変える', 'A・D か ←・→', '「左」「右」を押し続ける'],
      ['前へ進む', 'W か スペース', '「ひとかき」を押し続ける'],
      ['一時停止・再開', 'P', '「一時停止」「再開」'],
    ],
    lose: [
      'ゲームオーバーは無い。流されても、その場から続けられる。',
      '大きく流されると「押し戻し」に数える。その後は、流れが少し弱くなる。',
      '息切れすると、かいても進まない。スタミナが 35 % まで戻ると、また泳げる。',
      '何も保存しない。頁を閉じると最初からになる。',
    ],
    unique: [
      ['点線の輪', '次に行く場所。右下の計器の矢印が、輪のある方を指す。'],
      ['だいだいの弧', '輪の中にいる時間。ひと回りするまで、外へ出ない。'],
      ['スタミナ', '泳ぐ力。かくと減り、何もしないと増える。'],
      ['シルト', 'いっしょに川をのぼる仲間の魚。'],
      ['水に入る', '話の無い、自由に泳ぐ池。水の動きをゆっくり眺められる。'],
    ],
  },
  en: {
    goal: [
      'Swim Copperfin the fish up a river, against the current.',
      'The story, Swim upstream, has five reaches. Follow the dashed rings to get to the next one.',
    ],
    first: [
      'Press Swim upstream, read the talk and press an answer.',
      'Press the water near the dashed ring. Copperfin turns and swims there.',
      'Let go before Copperfin is out of breath, and wait for the stamina to come back.',
    ],
    loop: [
      'Read the talk and press an answer',
      'Swim to the dashed ring',
      'Stamina low? Stop and rest',
      'If an orange arc appears, stay inside the ring',
      'Reach every ring and the next reach begins',
    ],
    controls: [
      [
        'Swim to a place',
        'Click the water (hold to keep swimming)',
        'Tap the water (hold to keep swimming)',
      ],
      ['Turn', 'A and D, or ← and →', 'Hold Left or Right'],
      ['Swim forward', 'W or Space', 'Hold Stroke'],
      ['Pause or resume', 'P', 'Pause or Resume'],
    ],
    lose: [
      'There is no game over. If the current carries you off, go on from where you are.',
      'Being carried far back is counted as Swept back. The current is a little weaker after that.',
      'Out of breath, strokes do nothing. You can swim again when the stamina is back to 35 %.',
      'Nothing is saved. Closing the page starts over.',
    ],
    unique: [
      ['Dashed ring', 'Where to go next. The arrow in the gauge at the bottom right points to it.'],
      ['Orange arc', 'How long you have stayed in the ring. Stay until it closes.'],
      ['Stamina', 'The strength to swim. Strokes use it and resting refills it.'],
      ['Silt', 'The other fish, who swims up the river with you.'],
      ['Enter the water', 'A pool without a story. Swim as you like and watch the water move.'],
    ],
  },
};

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
    // C1 #76: header, title, free swim, side panel
    'brand.name': 'CURRENT SWIMMER',
    'brand.tag': 'A SMALL STUDY OF MOTION',
    'status.loading': 'LOADING WATER…',
    'status.failed': 'WATER COULD NOT LOAD',
    'status.failedNote': 'Reload to try again. This view needs its local physics.wasm file.',
    'status.title': 'READY TO EXPLORE',
    'status.paused': 'PAUSED · TAP THE WATER',
    'status.demo': 'SCRIPTED SWIM',
    'status.journey': 'UPSTREAM',
    'status.swim': 'IN THE WATER',
    'music.play': 'Play music',
    'music.mute': 'Mute music',
    'music.offTitle': 'Music off · M plays',
    'music.onTitle': 'Music on · M mutes',
    'pool.label': 'Swimming pool',
    'pool.title': '01 / THE POOL',
    'pool.canvas': 'Top view of the swimmer and the measured water flow',
    'title.eyebrow': 'LEAVE SOMETHING IN YOUR WAKE',
    'title.head1': 'A stroke',
    'title.head2': 'leaves a trace.',
    'title.lead1': 'Push the water. Let go.',
    'title.lead2': 'Watch the water push back.',
    'title.enter': 'Enter the water',
    'title.demo': 'Watch a swim',
    'title.upstream': 'Swim upstream',
    'title.upstreamNote': '· a story in five reaches',
    'records.open': 'Records',
    'title.foot': 'Tap the water to swim there · no score, no timer to beat',
    'swim.hint':
      'Tap the water to swim there. Hold to keep swimming. The dashed ring is the next mark.',
    'touch.label': 'Hold to steer and stroke',
    'touch.left': 'Left',
    'touch.leftLabel': 'Turn left',
    'touch.stroke': 'Stroke',
    'touch.strokeLabel': 'Beat the tail',
    'touch.right': 'Right',
    'touch.rightLabel': 'Turn right',
    'legend.ccw': 'Counter-clockwise',
    'legend.cw': 'Clockwise',
    'legend.auto': 'auto',
    'tool.pause': 'Pause',
    'tool.resume': 'Resume',
    'tool.reset': 'Reset water',
    'tool.vorticity': 'Vorticity',
    'tool.arrows': 'Flow arrows',
    'tool.disc': 'Model disc',
    'side.meet': 'MEET YOUR SWIMMER',
    'side.fishAlt': 'Original teal fish with ivory spine stripe and copper fins',
    'name.copperfin': 'Copperfin',
    'side.motto': 'A little effort. A lasting ripple.',
    'read.label': 'Live measurements',
    'read.title': 'LIVE MEASUREMENTS',
    'read.speed': 'Speed',
    'read.re': 'Reynolds number',
    'read.dimensionless': 'dimensionless',
    'read.peak': 'Peak',
    'read.plotLabel': 'Recent measured speed history',
    'read.recent': 'RECENT SPEED',
    'read.last': 'LAST 20 s',
    'stroke.ready': 'READY',
    'stroke.paused': 'PAUSED',
    'stroke.on': 'STROKING',
    'stroke.off': 'COASTING',
    'notes.title': 'Feel the difference',
    'notes.keys':
      'Hold {W} or {SPACE} to stroke. Steer with {A} / {D}. Release to coast through your own wake.',
    'notes.touch':
      '{P} pauses. On a touch screen, tap or hold the water to swim towards your finger, or hold the buttons.',
    'notes.about': 'About the model',
    'notes.model':
      'The fish is an illustration. Physics still uses a disc of diameter 0.06 in a unit-square pool, with 48 × 48 fluid cells and a fixed 0.02 s step. Turn on Model disc to see its size.',
    'notes.field':
      'ω is signed vorticity; arrows show water velocity. The heatmap rescales to the displayed ± range each frame. The background is decorative.',
    'notes.energy': 'Water energy: {e} · Max divergence: {d} (domain units)',
    'notes.wake': 'Behind a post: the Karman street →',
    'art.warning': 'Artwork unavailable. The model marker and measurements are still active.',
    'foot.model': 'INCOMPRESSIBLE FLOW / FREE-SLIP WALLS',
    'foot.motto': 'One pool. Every stroke changes it.',
    // C2 #77: Upstream HUD and controls
    'reach.0': 'Outlet pool',
    'reach.1': 'The culvert',
    'reach.2': 'Eddy stone to the drain',
    'reach.3': 'Warm water',
    'reach.4': 'Last reach',
    'hud.reach': '{n} / 5 · {name}',
    'hud.stamina': 'Stamina ',
    'hud.siltWith': 'Silt swims with you',
    'hud.siltBeside': 'Beside Silt in the reeds',
    'hud.siltStayed': 'Silt stayed in the reeds',
    'hud.sweeps': 'Swept back {n}×',
    'hud.hintHold':
      'Stay inside the orange ring until it fills. Tap inside the ring to drift there.',
    'hud.hintNext':
      'Next: swim to the dashed ring. Tap the water to swim there; hold to keep swimming.',
    'hud.holdWeir': 'Weir: hold in the ring till the lip fills',
    'hud.holdSilt': 'Hold in the ring beside Silt',
    'hud.holdLeft': '{what} · {s} s',
    'banner.cleared': 'Reach cleared',
    'banner.swept': 'Swept back',
    'tool.restartJourney': 'Start the journey again',
    'tool.confirmRestart': 'Tap again to restart',
    // C3 #78: Upstream scene lines and choices (the ending is C4 #79)
    // #130: the reading panel of a scene
    'sc-next': 'Next',
    'sc-skip': 'Skip to the end',
    'sc-leave': 'Leave for a free swim',
    'sc-log': 'Log',
    'sc-log-close': 'Close the log',
    'sc-note': 'How to swim',
    'story.outlet.title': 'The board at the outlet',
    'story.culvert.title': 'Two ways under the road',
    'story.eddy.title': 'Behind the stone',
    'story.warm.title': 'Warm water',
    'story.taste.title': 'What Silt tastes',
    'story.reeds.title': 'Among the reeds',
    'story.surge.title': 'The last board',
    'story.spring.title': 'The mouth of the spring',
    'name.silt': 'Silt',
    'story.outlet.0': 'The board at the outlet lifts with a groan. The pond begins to leave.',
    'story.outlet.1': "The spring's up past the culvert. Cold water. Colder than your fins.",
    'story.outlet.2': "Push when I push. Rest when I rest. Don't race me.",
    'story.outlet.3': 'I can keep up. Watch.',
    'story.outlet.4':
      'Tap the water and Copperfin swims there; hold to keep swimming. Reach the dashed ring to clear each of the five reaches.',
    'story.outlet.opt0': 'Follow Silt',
    'story.culvert.0': 'Below the road the stream splits in two.',
    'story.culvert.1': "Pipe's short. It squeezes the water, and the water squeezes you.",
    'story.culvert.2':
      "The ditch goes round by the field. It's slack and easy on the fins, but halfway round there's a weir. You hold still at the lip till it fills, and the pond keeps draining while you hold.",
    'story.culvert.3': 'Sit still while the pond drains?',
    'story.culvert.opt0': 'Squeeze through the pipe (hard water, quick)',
    'story.culvert.opt1': 'Go round by the ditch (easy water, hold at the weir)',
    'story.eddy.0ditch': 'The weir took its time. The pond took more of itself while they waited.',
    'story.eddy.0pipe': "Copperfin's fins are still shaking from the pipe.",
    'story.eddy.1': 'Behind a stone the water folds back on itself. In the fold, nothing pulls.',
    'story.eddy.2': 'Here. Breathe.',
    'story.eddy.3': "It's like the water forgot about us.",
    'story.eddy.opt0': 'Rest, then go on',
    'story.warm.0': "It's warm! The current's gone! We made it, Silt!",
    'story.warm.1': 'Copperfin turns a full circle just because it can.',
    'story.warm.opt0': 'Call Silt over',
    'story.taste.0': 'Warm.',
    'story.taste.1': 'The spring is never warm. This is the glasshouse drain.',
    'story.taste.2': "Thin water. Your breath won't come back in it.",
    'story.taste.3': 'Then why did you let me cheer?',
    'story.taste.4': "You were happy. I'm old, not cruel.",
    'story.taste.opt0': 'Swim on through the warm water',
    'story.reeds.0': 'Past the drain, Silt slows, then stops among the reed stems.',
    'story.reeds.1': "That's my fins done.",
    'story.reeds.2': 'You know it now. Push, then let go. Let the water carry you between strokes.',
    'story.reeds.3': "I'm not leaving you in a ditch that's drying up.",
    'story.reeds.4': "Reeds hold water longest. I'll be wet till the rain.",
    'story.reeds.opt0':
      'Stay beside Silt until he breathes easier (the last board comes out while you wait)',
    'story.reeds.opt1': 'Leave now, before the second board comes out',
    'story.surge.0': 'A second groan behind you. The last board is out.',
    'story.surge.1': 'Where the pond was, there is mud and sky.',
    'story.surge.2': 'That was home. You could have waited one more day.',
    'story.surge.3left':
      'You left the reeds early. The worst of the flood is still behind the stone.',
    'story.surge.3stayed':
      'You stayed until his gills moved slow and even. The board came out while you waited, and the whole flood is in front of you.',
    'story.surge.opt0': 'Keep swimming',
    // B1 #72: the first-swim lesson
    'coach.left': 'Turn left: hold A or ↶ Left. Copperfin turns; it does not swim yet.',
    'coach.right': 'Turn right: hold D or Right ↷.',
    'coach.stroke': 'Stroke: hold W, SPACE or Stroke. Release to coast through your own wake.',
    'coach.tap': 'Now tap the water: Copperfin turns and strokes towards the point by itself.',
    'coach.short.left': 'Left',
    'coach.short.right': 'Right',
    'coach.short.stroke': 'Stroke',
    'coach.short.tap': 'Tap the water',
    'coach.skip': 'Skip the lesson',
    // B2 #73: first-time notes in Upstream
    'note.ok': 'Got it',
    'note.ring':
      'Swim into the dashed ring yourself. Each ring you reach takes you further upstream; the arrow in the gauge at the bottom right points to it.',
    'note.hold':
      'A wide ring with an orange arc: stay inside while the arc goes round. The current keeps pushing, so stroke a little to stay in.',
    'note.winded':
      'Winded: the bar turned orange and strokes do nothing. Stop pressing and coast; the bar refills.',
    'note.rested':
      'Breath back: past 35 % you can stroke again. Short strokes with coasting in between keep the bar up.',
    'note.choice':
      'A choice. Nothing is picked for you and no answer is wrong; press the one you want.',
    // B4 #75: the how-to page
    'help.open': 'How to play',
    'howto.title': 'Step-by-step cards',
    'howto.first': 'The first swim',
    'howto.upstream': 'Swim upstream',
    'howto.readings': 'Reading the water',
    'howto.practise': 'Practise the first swim again',
    'howto.close': 'Close',
    'howto.journey':
      'Practice runs in free swimming, never in the journey: practising leaves this journey, and Swim upstream starts it again from the outlet.',
    // B3 #74: reading free swimming and the wake page
    'note.measure':
      'The measurements panel shows measured values, not a score: speed in domain units per second, the Reynolds number Re (no unit) and the peak |ω| in 1/s. Stroke and watch them rise; coast and watch them fall.',
    'wake.guide.title': 'How to read this page',
    'wake.guide.solver':
      'A separate solver: water flows past a fixed post in a channel. Copperfin and the pool are not in it.',
    'wake.guide.slider': 'The slider sets Re = U D / ν and starts the water again from rest.',
    'wake.guide.buttons': '‖ Pause stops the steps; Start again restarts at the same Re.',
    'wake.guide.numbers':
      'The MEASURED numbers come from this run and are set against the band from the literature.',
    // C4 #79: the ending
    'story.spring.cold': 'The water turns cold all at once. Colder than your fins.',
    'story.spring.stay1':
      'Copperfin pushes once, then lets go, and the spring carries it the last length.',
    'story.spring.stay2': "When it left the reeds, Silt's gills were moving slow and even.",
    'story.spring.stay3':
      'Now it waits at the mouth of the spring for whatever small thing comes up the pipe next. It pushes when the water pushes, and rests when it rests.',
    'story.spring.left1': 'Copperfin pushes, then lets go, and the spring takes the last length.',
    'story.spring.left2':
      "It never looked back to see whether Silt's gills were still moving. The light held. That was the trade.",
    'story.spring.left3':
      'It keeps to the mouth of the spring alone, listening for a second tail in the dark water. None comes.',
    'story.spring.opt0': 'Swim upstream again',
    // C5 #80: the wake page (wake.html, wake.js)
    'wake.tag': 'BEHIND A POST · THE KARMAN STREET',
    'wake.back': '← Back to the pool',
    'wake.panel': 'Flow past a cylinder',
    'wake.title': '02 / BEHIND A POST',
    'wake.canvas': 'Vorticity of the water flowing past a cylinder, left to right',
    'wake.caption1':
      'Water enters at the left at speed U and leaves at the right. The black disc is the post, diameter D = 1, at x = 4 D in a channel 16 D long and 8 D high. Colour is vorticity ω:',
    'wake.ccw': 'orange ↺ counter-clockwise',
    'wake.cw': 'blue ↻ clockwise',
    'wake.caption2': ', scale tanh(ω / 1.5 U/D).',
    'wake.reHelp': 'Re = U D / ν. Moving the slider starts the water again from rest.',
    'wake.restart': 'Start again',
    'wake.forces': 'FORCES ON THE POST',
    'wake.last80': 'last 80 D/U',
    'wake.forcesLabel': 'Drag and lift coefficients against time',
    'wake.drag': 'drag (along the flow)',
    'wake.lift': 'lift (across the flow)',
    'wake.shown': '{n} D/U shown',
    'wake.readLabel': 'Measured against the literature',
    'wake.measured': 'MEASURED',
    'wake.regime.start': 'STARTING',
    'wake.regime.load': 'COULD NOT LOAD',
    'wake.regime.memory': 'OUT OF MEMORY',
    'wake.regime.until': 'STARTING (UNTIL 20 D/U)',
    'wake.regime.shedding': 'SHEDDING',
    'wake.regime.steady': 'STEADY: TWIN EDDIES',
    'wake.regime.settling': 'SETTLING',
    'wake.st': 'Strouhal number',
    'wake.cd': 'Mean drag',
    'wake.cl': 'Lift swing',
    'wake.amplitude': 'amplitude',
    'wake.lr': 'Closed wake',
    'wake.eddyLength': 'eddy length',
    'wake.bandLabel': 'Strouhal number against the literature band',
    'wake.band1':
      "Green: the band 0.16–0.22 for Re 100–200. Grey line: Roshko's 1954 fit 0.212 (1 − 21.2 / Re)",
    'wake.band2': '; outside 50 < Re < 150 it is extrapolated. Orange: this run.',
    'wake.compare.wait': 'Measuring starts after 20 D/U, over the newest half of the record.',
    'wake.compare.shed':
      "St {st} over {p} lift periods: {where} the band 0.16–0.22; {pct} % from Roshko's fit. Mean drag {cd}; the domain and projection affect this value (see Limits).",
    'wake.inside': 'inside',
    'wake.outside': 'outside',
    'wake.compare.attached':
      'No swing: below Re about 47 the two eddies stay attached. Closed wake {lr} D long.',
    'wake.compare.growing': 'The swing is still growing; shedding starts slowly near Re 50.',
    'wake.howTitle': 'How it is computed',
    'wake.how':
      'The same C code as {./current-swimmer --karman}, compiled to WebAssembly: a staggered grid, MacCormack advection, a pressure solve to 1 × 10⁻⁴ U/D and a volume-penalised post. The force includes the removed momentum and the pressure impulse on the post.',
    'wake.limits': 'Limits',
    'wake.limitsText':
      'The browser uses 6 cells per diameter (the checks of {make test}); the handbook measures 6 to 16. The channel walls block 1/8 of the width. At Re 100 the solid-aware projection and a larger domain reduce the measured drag; its value still depends on the wall shape and resolution. The often-quoted open-water drag has not been checked against its original source. Above Re about 190 a real wake turns three-dimensional; this one cannot.',
    'wake.theory': 'Theory: page 5 of the handbook',
    'wake.footModel': 'FLOW PAST A CYLINDER / INFLOW · OUTFLOW · FREE-SLIP SIDES',
    'wake.footMotto': 'The post never moves. The water decides when to swing.',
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
    // C1 #76: header, title, free swim, side panel
    'brand.name': 'カレント・スイマー',
    'brand.tag': '動きの小さな観察',
    'status.loading': '水を読みこみ中…',
    'status.failed': '水を読みこめませんでした',
    'status.failedNote': '読みこみ直してください。この画面には手元の physics.wasm が要ります。',
    'status.title': '泳ぎ出す準備ができた',
    'status.paused': '一時停止中・水をタップ',
    'status.demo': 'お手本の泳ぎ',
    'status.journey': 'アップストリーム',
    'status.swim': '水の中',
    'music.play': '音楽を流す',
    'music.mute': '音楽を消す',
    'music.offTitle': '音楽なし・M で流す',
    'music.onTitle': '音楽あり・M で消す',
    'pool.label': 'プール',
    'pool.title': '01 / プール',
    'pool.canvas': '泳ぐ魚と、測った水の流れを真上から見た図',
    'title.eyebrow': '泳いだあとに、何かを残そう',
    'title.head1': 'ひとかきが',
    'title.head2': '跡を残す。',
    'title.lead1': '水を押して、力を抜く。',
    'title.lead2': '水が押し返すのを見よう。',
    'title.enter': '水に入る',
    'title.demo': 'お手本を見る',
    'title.upstream': '川をのぼる',
    'title.upstreamNote': '・5 つの区間の物語',
    'records.open': '記録',
    'title.foot': '水をタップするとそこへ泳ぐ・点数も制限時間もない',
    'swim.hint': '水をタップするとそこへ泳ぐ。押し続けると泳ぎ続ける。点線の輪が次の目印。',
    'touch.label': '押して向きを変え、ひとかきする',
    'touch.left': '左',
    'touch.leftLabel': '左に回る',
    'touch.stroke': 'ひとかき',
    'touch.strokeLabel': '尾びれでかく',
    'touch.right': '右',
    'touch.rightLabel': '右に回る',
    'legend.ccw': '左回り',
    'legend.cw': '右回り',
    'legend.auto': '自動',
    'tool.pause': '一時停止',
    'tool.resume': '再開',
    'tool.reset': '水を戻す',
    'tool.vorticity': '渦度',
    'tool.arrows': '流れの矢印',
    'tool.disc': '計算の円盤',
    'side.meet': 'きみの泳ぎ手',
    'side.fishAlt': '背に象牙色の筋、銅色のひれを持つ青緑の魚(独自の原画)',
    'name.copperfin': 'コッパーフィン',
    'side.motto': '小さな力で、長く残る波紋。',
    'read.label': 'いまの測定値',
    'read.title': 'いまの測定値',
    'read.speed': '速さ',
    'read.re': 'レイノルズ数',
    'read.dimensionless': '無次元',
    'read.peak': '最大',
    'read.plotLabel': '最近の速さの記録',
    'read.recent': '最近の速さ',
    'read.last': '直近 20 s',
    'stroke.ready': '準備',
    'stroke.paused': '停止',
    'stroke.on': 'かいている',
    'stroke.off': '流れに乗っている',
    'notes.title': 'ちがいを感じる',
    'notes.keys':
      '{W} か {SPACE} を押し続けてかく。{A} / {D} で向きを変える。離すと自分の航跡の上をすべる。',
    'notes.touch':
      '{P} で一時停止。タッチ画面では、水をタップか長押しすると指の方へ泳ぐ。ボタンを押し続けてもよい。',
    'notes.about': 'このモデルについて',
    'notes.model':
      '魚は絵です。計算は単位正方形のプールの中の直径 0.06 の円盤のまま、流体のマスは 48 × 48、時間の刻みは 0.02 s で一定です。「計算の円盤」を入れると大きさが見えます。',
    'notes.field':
      'ω は符号つきの渦度、矢印は水の速度です。色の濃さは毎フレーム、表示している ± の幅に合わせ直します。背景は飾りです。',
    'notes.energy': '水のエネルギー: {e}・最大の発散: {d}(領域の単位)',
    'notes.wake': '柱のうしろ: カルマン渦の列 →',
    'art.warning': '絵を読みこめませんでした。計算の目印と測定値はそのまま動いています。',
    'foot.model': '非圧縮の流れ / すべる壁',
    'foot.motto': 'プールはひとつ。ひとかきごとに変わる。',
    // C2 #77: Upstream HUD and controls
    'reach.0': '出口の池',
    'reach.1': '土管',
    'reach.2': '渦の石から排水口へ',
    'reach.3': 'ぬるい水',
    'reach.4': '最後の区間',
    'hud.reach': '{n} / 5・{name}',
    'hud.stamina': 'スタミナ ',
    'hud.siltWith': 'シルトがいっしょに泳ぐ',
    'hud.siltBeside': '葦の中でシルトのそば',
    'hud.siltStayed': 'シルトは葦に残った',
    'hud.sweeps': '押し戻し {n} 回',
    'hud.hintHold': 'オレンジの輪が満ちるまで中にとどまる。輪の中をタップするとそこへ寄る。',
    'hud.hintNext': '次: 点線の輪まで泳ぐ。水をタップするとそこへ泳ぎ、押し続けると泳ぎ続ける。',
    'hud.holdWeir': '堰: 縁が満ちるまで輪の中でこらえる',
    'hud.holdSilt': 'シルトのそばの輪の中でこらえる',
    'hud.holdLeft': '{what}・あと {s} s',
    'banner.cleared': '区間を抜けた',
    'banner.swept': '押し戻された',
    'tool.restartJourney': '旅を最初から',
    'tool.confirmRestart': 'もう一度押すと最初から',
    // C3 #78: Upstream scene lines and choices (the ending is C4 #79)
    // #130: the reading panel of a scene
    'sc-next': '次へ',
    'sc-skip': '最後まで飛ばす',
    'sc-leave': '終えて自由に泳ぐ',
    'sc-log': '履歴',
    'sc-log-close': '履歴を閉じる',
    'sc-note': '泳ぎ方',
    'story.outlet.title': '出口の板',
    'story.culvert.title': '道の下の分かれ道',
    'story.eddy.title': '石のうしろ',
    'story.warm.title': 'あたたかい水',
    'story.taste.title': 'シルトの見立て',
    'story.reeds.title': '葦のあいだ',
    'story.surge.title': '最後の板',
    'story.spring.title': '泉の口',
    'name.silt': 'シルト',
    'story.outlet.0': '出口の板がきしんで持ち上がる。池の水が流れ出す。',
    'story.outlet.1': '泉は土管の先だ。冷たい水だ。おまえのひれより冷たい。',
    'story.outlet.2':
      'わしが水をかいたら、おまえもかけ。わしが休んだら、おまえも休め。競うんじゃない。',
    'story.outlet.3': 'ついていけるよ。見てて。',
    'story.outlet.4':
      '水をタップするとコッパーフィンがそこへ泳ぐ。押し続けると泳ぎ続ける。点線の輪に届くと区間を抜ける。区間は 5 つ。',
    'story.outlet.opt0': 'シルトについていく',
    'story.culvert.0': '道の下で、流れがふたつに分かれる。',
    'story.culvert.1': '土管は近道だ。だが、狭いぶん水がきつい。体を締めつけてくる。',
    'story.culvert.2':
      '溝は畑のほうを回る。流れがゆるくて、ひれには楽だ。だが途中に堰がある。縁まで水が満ちるのを、じっと待つことになる。そのあいだも池は減っていく。',
    'story.culvert.3': '池が減っていくのに、じっとしてるの?',
    'story.culvert.opt0': '土管をすり抜ける(きつい水・速い)',
    'story.culvert.opt1': '溝を回る(楽な水・堰でこらえる)',
    'story.eddy.0ditch': '堰では時間がかかった。待っているあいだに、池の水はまた減った。',
    'story.eddy.0pipe': 'コッパーフィンのひれは、土管のせいでまだ震えている。',
    'story.eddy.1': '石のうしろで、水が折り返している。その内側には、引っぱる流れがない。',
    'story.eddy.2': 'ここだ。ひと息つけ。',
    'story.eddy.3': '水がぼくたちのことを忘れたみたい。',
    'story.eddy.opt0': '休んでから進む',
    'story.warm.0': 'あったかい! 流れがない! 着いたよ、シルト!',
    'story.warm.1': 'コッパーフィンは、わけもなくくるりとひと回りする。',
    'story.warm.opt0': 'シルトを呼ぶ',
    'story.taste.0': 'ぬるいな。',
    'story.taste.1': '泉がぬるいことはない。これは温室の排水だ。',
    'story.taste.2': '空気の薄い水だ。ここで休んでも、息は戻らない。',
    'story.taste.3': 'じゃあ、どうして喜ばせておいたの?',
    'story.taste.4': 'うれしそうだったからな。わしは年寄りだが、意地悪ではない。',
    'story.taste.opt0': 'ぬるい水を抜けて泳ぐ',
    'story.reeds.0': '排水口を過ぎると、シルトの泳ぎが遅くなり、葦の茎のあいだで止まる。',
    'story.reeds.1': 'わしのひれは、ここまでだ。',
    'story.reeds.2': 'もう分かっただろう。かいたら、力を抜け。次にかくまでは、水に運んでもらえ。',
    'story.reeds.3': '干上がっていく溝に、置いていったりしない。',
    'story.reeds.4': '葦の根もとには、いちばん遅くまで水が残る。雨が降るまで、濡れていられる。',
    'story.reeds.opt0': 'シルトの息が落ち着くまでそばにいる(待つあいだに最後の板が抜ける)',
    'story.reeds.opt1': 'ふたつ目の板が抜ける前に、いま出る',
    'story.surge.0': 'うしろで、ふたつ目のきしむ音。最後の板が抜けた。',
    'story.surge.1': '池があった所には、泥と空しかない。',
    'story.surge.2': 'あそこが家だったのに。あと一日、待ってくれてもよかったのに。',
    'story.surge.3left': '早めに葦を出た。流れのいちばん激しいところは、まだ石のうしろだ。',
    'story.surge.3stayed':
      'シルトのえらがゆっくり落ち着くまで、そばにいた。待つあいだに板が抜け、流れのすべてが前から押し寄せてくる。',
    'story.surge.opt0': '泳ぎ続ける',
    // B1 #72: the first-swim lesson
    'coach.left': '左に回る: A か ↶ 左 を押す。コッパーフィンは向きを変えるだけで、まだ進まない。',
    'coach.right': '右に回る: D か 右 ↷ を押す。',
    'coach.stroke': 'ひとかき: W か SPACE か ひとかき を押す。離すと自分の航跡の上をすべる。',
    'coach.tap': '水をタップする: コッパーフィンがその点へ向きを変え、自分でかいて進む。',
    'coach.short.left': '左',
    'coach.short.right': '右',
    'coach.short.stroke': 'ひとかき',
    'coach.short.tap': '水をタップ',
    'coach.skip': '練習を飛ばす',
    // B2 #73: first-time notes in Upstream
    'note.ok': 'わかった',
    'note.ring':
      '点線の輪まで自分で泳ぐ。輪に着くたびに上流へ進む。右下の計器の矢印が輪の向きを指す。',
    'note.hold':
      'だいだいの弧のある大きな輪: 弧がひと回りするまで中にとどまる。流れは押し続けるので、少しずつかいて中に残る。',
    'note.winded':
      '息切れ: 計器がだいだい色になり、かいても進まない。押すのをやめてすべると、計器が戻る。',
    'note.rested':
      '息が戻った: 35 % を超えると、またかける。短くかいて間にすべると、計器が減りにくい。',
    'note.choice': '選ぶ場面。どちらも自動では決まらず、まちがいもない。進みたい方を押す。',
    // B4 #75: the how-to page
    'help.open': '遊び方',
    'howto.title': '手順の札',
    'howto.first': '最初の水',
    'howto.upstream': '川をのぼる',
    'howto.readings': '水の読み方',
    'howto.practise': '最初の水をもう一度練習する',
    'howto.close': '閉じる',
    'howto.journey':
      '練習は旅の中ではなく自由泳ぎで行う。練習するとこの旅を出て、「川をのぼる」で出口から始め直す。',
    // B3 #74: reading free swimming and the wake page
    'note.measure':
      '測定値の欄は点数ではなく測った値: 速さ(領域の単位/秒)・レイノルズ数 Re(単位なし)・|ω| の最大(1/秒)。かくと上がり、すべると下がるのを見る。',
    'wake.guide.title': 'この頁の読み方',
    'wake.guide.solver':
      '泳ぎとは別の計算: 水路の中で、動かない柱の横を水が流れる。コッパーフィンとプールは入っていない。',
    'wake.guide.slider': 'つまみで Re = U D / ν を決めると、水は静止から流れ直す。',
    'wake.guide.buttons': '‖ 一時停止で計算が止まり、「最初から」で同じ Re のまま流れ直す。',
    'wake.guide.numbers': '「測定」の数は、この計算から測った値で、文献の幅と並べて示す。',
    // C4 #79: the ending
    'story.spring.cold': '水が急に冷たくなる。ひれよりも冷たい。',
    'story.spring.stay1': 'コッパーフィンは一度かいて力を抜き、最後のひと区切りは泉が運ぶ。',
    'story.spring.stay2': '葦を出たとき、シルトのえらはゆっくり、落ち着いて動いていた。',
    'story.spring.stay3':
      'いまは泉の口で、次に土管をのぼってくる小さな誰かを待っている。水が押せば押し、水が休めば休みながら。',
    'story.spring.left1': 'コッパーフィンはかいて力を抜き、最後のひと区切りを泉にまかせる。',
    'story.spring.left2':
      'シルトのえらがまだ動いているか、一度もふり返らなかった。日は暮れずにもった。それと引きかえだった。',
    'story.spring.left3':
      'ひとりで泉の口にとどまり、暗い水の中に、もうひとつの尾の音を探して耳を澄ます。聞こえてこない。',
    'story.spring.opt0': 'もう一度のぼる',
    // C5 #80: the wake page (wake.html, wake.js)
    'wake.tag': '柱のうしろ・カルマン渦の列',
    'wake.back': '← プールに戻る',
    'wake.panel': '円柱を過ぎる流れ',
    'wake.title': '02 / 柱のうしろ',
    'wake.canvas': '左から右へ円柱を過ぎる水の渦度',
    'wake.caption1':
      '水は左から速さ U で入り、右から出る。黒い円が柱で、直径 D = 1、長さ 16 D・高さ 8 D の水路の x = 4 D にある。色は渦度 ω:',
    'wake.ccw': '橙 ↺ 左回り',
    'wake.cw': '青 ↻ 右回り',
    'wake.caption2': '、目盛りは tanh(ω / 1.5 U/D)。',
    'wake.reHelp': 'Re = U D / ν。つまみを動かすと、水は止まった所から流れ直す。',
    'wake.restart': '最初から',
    'wake.forces': '柱にかかる力',
    'wake.last80': '直近 80 D/U',
    'wake.forcesLabel': '抗力係数と揚力係数の時間の変化',
    'wake.drag': '抗力(流れの向き)',
    'wake.lift': '揚力(流れを横切る向き)',
    'wake.shown': '{n} D/U を表示',
    'wake.readLabel': '文献の値と比べた測定',
    'wake.measured': '測定',
    'wake.regime.start': '開始',
    'wake.regime.load': '読みこめませんでした',
    'wake.regime.memory': 'メモリが足りません',
    'wake.regime.until': '開始(20 D/U まで)',
    'wake.regime.shedding': '渦の放出',
    'wake.regime.steady': '定常: 双子の渦',
    'wake.regime.settling': '落ち着きかけ',
    'wake.st': 'ストローハル数',
    'wake.cd': '平均の抗力',
    'wake.cl': '揚力の振れ',
    'wake.amplitude': '振幅',
    'wake.lr': '閉じた後流',
    'wake.eddyLength': '渦の長さ',
    'wake.bandLabel': '文献の帯と比べたストローハル数',
    'wake.band1':
      '緑: Re 100〜200 の帯 0.16〜0.22。灰色の線: Roshko(1954)の当てはめ 0.212 (1 − 21.2 / Re)',
    'wake.band2': '。50 < Re < 150 の外は外挿。橙: この回。',
    'wake.compare.wait': '測定は 20 D/U の後に、記録の新しい半分で始まる。',
    'wake.compare.shed':
      '揚力 {p} 周期で St {st}: 帯 0.16〜0.22 の{where}。Roshko の当てはめとの差 {pct} %。平均の抗力 {cd}。この値は領域と射影の影響を受ける(「限界」を参照)。',
    'wake.inside': '内側',
    'wake.outside': '外側',
    'wake.compare.attached':
      '振れなし: Re がおよそ 47 より下では、ふたつの渦は付いたまま。閉じた後流の長さ {lr} D。',
    'wake.compare.growing': '振れはまだ育っている。Re 50 の近くでは放出がゆっくり始まる。',
    'wake.howTitle': '計算のしかた',
    'wake.how':
      '{./current-swimmer --karman} と同じ C のコードを WebAssembly にしたもの: 食い違い格子、MacCormack の移流、圧力を 1 × 10⁻⁴ U/D まで解き、柱は体積ペナルティで置く。力には、取り除いた運動量と柱にかかる圧力の力積を含む。',
    'wake.limits': '限界',
    'wake.limitsText':
      'ブラウザは直径あたり 6 マス({make test} の確かめと同じ)、手引きは 6〜16 マスで測る。水路の壁は幅の 1/8 をふさぐ。Re 100 では、固体を考えた射影と広い領域で、測る抗力が下がる。値はまだ壁の形と解像度による。よく引かれる開いた水の抗力は、元の出典と照らしていない。Re がおよそ 190 を超えると本物の後流は三次元になるが、この計算はならない。',
    'wake.theory': '理論: 手引きの 5 頁',
    'wake.footModel': '円柱を過ぎる流れ / 流入・流出・すべる側壁',
    'wake.footMotto': '柱は動かない。いつ振れるかは水が決める。',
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
 * Words with `{KEY}` marks as text and <kbd> nodes, so a sentence can put its keys where its language wants them.
 * @param {string} words
 * @returns {(string | HTMLElement)[]}
 */
export function withKeys(words) {
  return words.split(/\{([^}]+)\}/).map((part, i) => {
    if (i % 2 === 0) return part;
    const k = document.createElement('kbd');
    k.textContent = part;
    return k;
  });
}

/**
 * Fill `{name}` marks in words.
 * @param {string} key
 * @param {Record<string, string>} values
 * @returns {string}
 */
export function tf(key, values) {
  return t(key).replace(/\{(\w+)\}/g, (m, name) => values[name] ?? m);
}

/**
 * Paint every element marked `data-i18n` (text), `data-i18n-kbd` (text with <kbd> keys), `data-i18n-alt`
 * (image alt) and `data-i18n-label` (aria-label and title).
 * Elements without a key keep their English words.
 * @param {ParentNode} root
 */
export function paint(root) {
  for (const el of root.querySelectorAll('[data-i18n]')) {
    if (el instanceof HTMLElement && el.dataset.i18n) el.textContent = t(el.dataset.i18n);
  }
  for (const el of root.querySelectorAll('[data-i18n-alt]')) {
    if (el instanceof HTMLImageElement && el.dataset.i18nAlt) el.alt = t(el.dataset.i18nAlt);
  }
  for (const el of root.querySelectorAll('[data-i18n-kbd]')) {
    if (el instanceof HTMLElement && el.dataset.i18nKbd)
      el.replaceChildren(...withKeys(t(el.dataset.i18nKbd)));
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

/**
 * @typedef {object} RecordCopy
 * @property {string} title
 * @property {string} desc
 * @property {string} hint
 */
/**
 * @typedef {object} RecordsLocale
 * @property {string} button
 * @property {string} title
 * @property {string} close
 * @property {Record<'story' | 'pool', string>} shelves
 * @property {Record<string, RecordCopy>} items
 */
/** @type {Record<Lang, RecordsLocale>} */
export const RECORDS_I18N = {
  en: {
    button: 'Records',
    title: 'Waterside Records',
    close: 'Close',
    shelves: {
      story: 'Upstream',
      pool: 'Fluid Pool & Wake',
    },
    items: {
      'reach-1': {
        title: 'Outlet Cleared',
        desc: 'Swam out of the draining outlet pool alongside Silt.',
        hint: 'Finish the first reach of the upstream story.',
      },
      'reach-2': {
        title: 'Past the Culvert',
        desc: 'Crossed below the road through either the pipe or the flooded ditch.',
        hint: 'Finish the second reach below the road.',
      },
      'reach-3': {
        title: 'Rested in the Eddy',
        desc: 'Cleared the third reach after catching your breath behind the stone.',
        hint: 'Finish the third reach past the resting stone.',
      },
      'reach-4': {
        title: 'Through the Warm Drain',
        desc: 'Pushed past the greenhouse runoff despite slow stamina recovery.',
        hint: 'Finish the fourth reach through slow-recovering water.',
      },
      'reach-5': {
        title: 'Cold Spring Reached',
        desc: 'Made it through the surge of the fifth reach into fresh spring water.',
        hint: 'Finish the fifth and final reach upstream.',
      },
      'choice-pipe': {
        title: 'Narrow Pipe',
        desc: 'Braved the stronger jet inside the culvert pipe below the road.',
        hint: 'Choose the direct narrow path at the first branch.',
      },
      'choice-ditch': {
        title: 'Flooded Ditch',
        desc: 'Took the slack outer ditch and held steady at the weir.',
        hint: 'Choose the slower side path at the first branch.',
      },
      'ending-stay': {
        title: 'Beside Silt',
        desc: 'Held in the reeds until Silt caught his breath before reaching the spring.',
        hint: 'Reach the end after choosing to wait in the reeds.',
      },
      'ending-left': {
        title: 'Alone to the Spring',
        desc: 'Left the reeds early to beat the second sluice board to the spring.',
        hint: 'Reach the end after leaving the reeds right away.',
      },
      'clean-upstream': {
        title: 'Never Swept Back',
        desc: 'Completed all five reaches without being swept back once.',
        hint: 'Finish all five reaches with zero pushbacks.',
      },
      'swim-stroke': {
        title: 'First Trace',
        desc: 'Drove a visible vorticity wake in free-swim water.',
        hint: 'Enter free water and beat the tail to spin up eddies.',
      },
      'swim-coast': {
        title: 'Gliding in Wake',
        desc: 'Released the tail and coasted forward through your own flow.',
        hint: 'Stop stroking in free water while carrying forward speed.',
      },
      'swim-re': {
        title: 'Swirling Reynolds',
        desc: 'Built enough speed in the pool to reach Reynolds number 15 or higher.',
        hint: 'Build strong speed in free water until Re climbs past 15.',
      },
      'demo-watch': {
        title: 'Observed Swim',
        desc: 'Watched the scripted demonstration carve alternating wakes in the pool.',
        hint: 'Watch the preset swim demonstration run for a few seconds.',
      },
      'wake-karman': {
        title: 'Vortex Street',
        desc: 'Measured a full alternating shedding period behind the cylinder post.',
        hint: 'Open the Karman street page and wait for one full lift cycle.',
      },
    },
  },
  ja: {
    button: '記録',
    title: '水辺の記録',
    close: '閉じる',
    shelves: {
      story: '物語「上流へ」',
      pool: '水池と後流',
    },
    items: {
      'reach-1': {
        title: '水門の池を抜けた',
        desc: 'シルトと歩調を合わせ、最初の区間を泳ぎ切った。',
        hint: '物語の第 1 区間を泳ぎ切る。',
      },
      'reach-2': {
        title: '道の下を越えた',
        desc: '土管か溝のいずれかを選び、第 2 区間を抜けた。',
        hint: '道の下を通る第 2 区間を泳ぎ切る。',
      },
      'reach-3': {
        title: 'よどみで息を整えた',
        desc: '石のうしろのよどみで休み、第 3 区間を泳ぎ切った。',
        hint: '石の裏を越えて第 3 区間を泳ぎ切る。',
      },
      'reach-4': {
        title: 'ぬるい排水を越えた',
        desc: '回復の遅いぬるい水をしのぎ、第 4 区間を抜けた。',
        hint: '体力の戻りが鈍い第 4 区間を泳ぎ切る。',
      },
      'reach-5': {
        title: '冷たい湧き水へ',
        desc: '二枚目の板が抜けた激流を越え、五つ目の区間を終えた。',
        hint: '最後の第 5 区間を泳ぎ切る。',
      },
      'choice-pipe': {
        title: '狭い土管',
        desc: '流れの速い土管を真っ直ぐ突っ切る道を選んだ。',
        hint: '最初の分岐で流れの強い真っ直ぐな道を選ぶ。',
      },
      'choice-ditch': {
        title: '水浸しの溝',
        desc: '流れの緩い溝へ回り、堰の前でこらえ切った。',
        hint: '最初の分岐で流れの緩い回り道を選ぶ。',
      },
      'ending-stay': {
        title: 'シルトのそばで',
        desc: '葦のあいだでシルトと寄り添ってから湧き水へたどり着いた。',
        hint: '葦で待ってから結末を迎える。',
      },
      'ending-left': {
        title: 'ひとりで湧き水へ',
        desc: '葦を早く発ち、二枚目の板より先に湧き水へたどり着いた。',
        hint: '葦をすぐ発って結末を迎える。',
      },
      'clean-upstream': {
        title: '押し戻しなし',
        desc: '五つの区間すべてを、一度も押し戻されずに泳ぎ切った。',
        hint: '押し戻しゼロで全五区間を終える。',
      },
      'swim-stroke': {
        title: '最初の渦の跡',
        desc: '自由な池で尾を振り、確かな渦度を残した。',
        hint: '自由な池に入り、尾を振って渦を起こす。',
      },
      'swim-coast': {
        title: '後流を滑る',
        desc: '尾を止めたまま、自分の起こした流れの中を前へ滑った。',
        hint: '自由な池で速度を乗せたまま尾を止めて滑る。',
      },
      'swim-re': {
        title: '高まるレイノルズ数',
        desc: '池で勢いを乗せ、レイノルズ数 15 以上に達した。',
        hint: '自由な池で速度を上げ、Re を 15 以上にする。',
      },
      'demo-watch': {
        title: '泳ぎを眺めた',
        desc: '見本の泳ぎが左右の渦を刻む様子を見届けた。',
        hint: '見本の泳ぎを数秒あいだ眺める。',
      },
      'wake-karman': {
        title: 'カルマン渦列',
        desc: '杭のうしろで交互に渦が剥がれる一周期以上を測った。',
        hint: '杭のうしろの頁を開き、揚力の振動が 1 周期進むまで待つ。',
      },
    },
  },
};

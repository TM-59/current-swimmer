#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
if ! command -v emcc >/dev/null 2>&1; then
  # emcc runs from an installed SDK without its environment script: the SDK's .emscripten
  # configuration is found next to it.
  sdk="${EMSDK:-$HOME/.local/emsdk}"
  if [[ ! -x "$sdk/upstream/emscripten/emcc" ]]; then
    echo 'Emscripten required: put emcc on PATH, or set EMSDK to an installed SDK.' >&2
    exit 1
  fi
  PATH="$sdk/upstream/emscripten:$PATH"
fi
mkdir -p dist/assets
emcc src/fluid.c src/swimmer.c src/view.c src/journey.c src/journey_web.c src/wake.c src/wake_web.c -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror -lm \
  --no-entry -sMODULARIZE=1 -sEXPORT_NAME=createSwimmer -sENVIRONMENT=web,node \
  -sFILESYSTEM=0 -sINITIAL_MEMORY=16777216 \
  '-sEXPORTED_FUNCTIONS=["_view_init","_view_step","_view_state","_view_field","_jw_init","_jw_step","_jw_answer","_jw_state","_jw_field","_wv_init","_wv_step","_wv_state","_wv_field","_wv_trace","_wv_trace_count","_wv_trace_dt"]' \
  '-sEXPORTED_RUNTIME_METHODS=["HEAPF32"]' -o dist/physics.js
cp web/index.html web/wake.html web/style.css web/app.js web/bgm.js web/i18n.js web/help.js web/help_text.js web/wake.js web/records.js web/story.js web/story-view.js web/voices.js dist/
mkdir -p dist/bgm
cp web/bgm/* dist/bgm/
cp assets/hero-fish.png assets/pond.jpg assets/title-stage-*.jpg assets/scene-*.jpg assets/face-*.jpg assets/collection.webp dist/assets/
python3 - <<'PY'
from pathlib import Path
files = sorted(p for p in Path('dist').rglob('*') if p.is_file())
size = sum(p.stat().st_size for p in files)
for p in files:
    print(f'{p}: {p.stat().st_size:,} B')
print(f'Browser distribution: {size:,} B ({len(files)} files)')
if size > 10_000_000:
    raise SystemExit('Browser distribution exceeds 10 MB')
PY

#!/bin/bash
# Serve Source/ui/public with js/juce/index.js swapped for the ~100-line stub.
# The page under test is otherwise BYTE-IDENTICAL to production — no import map,
# no edited HTML — so what renders here is what renders in the WebView.
#
# Usage: tests/ui-stub/serve-stub.sh [port] [root]
set -euo pipefail

PORT="${1:-8731}"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PUBLIC="$(cd "$HERE/../../Source/ui/public" && pwd)"
ROOT="${2:-$(mktemp -d)/ui-stub-root}"

rm -rf "$ROOT"
mkdir -p "$ROOT"
cp -R "$PUBLIC"/. "$ROOT"/
cp "$HERE/juce-stub.js" "$ROOT/js/juce/index.js"

# preset-manager.js is NOT under Source/ui/public — CMake embeds it straight from
# the shared module tree, and getResource() serves it at /js/preset-manager.js.
# Without this line app.js's `await import("./preset-manager.js")` 404s and the
# whole bar is missing from the stub render. Copying it here keeps the script's
# promise: what is served is byte-identical to what the resource provider serves.
cp "$HERE/../../../../modules/persistence/preset-manager/js/preset-manager.js" \
   "$ROOT/js/preset-manager.js"

# v1.22.0 — the bundled EB Garamond face is not under Source/ui/public either:
# CMake embeds the stylesheet and three woff2 files from modules/ui/eb-garamond
# and getResource() serves them at /css/eb-garamond.css and /fonts/. Without
# these lines the stylesheet 404s and the stub renders on Times, not the face
# the resource provider serves.
EBG="$HERE/../../../../modules/ui/eb-garamond"
mkdir -p "$ROOT/fonts"
cp "$EBG/css/eb-garamond.css" "$ROOT/css/eb-garamond.css"
cp "$EBG/fonts/EBGaramond-Regular.woff2" "$EBG/fonts/EBGaramond-Italic.woff2" \
   "$EBG/fonts/EBGaramond-Bold.woff2" "$ROOT/fonts/"

# v1.23.1 — the shared fluted dial stylesheet is not under Source/ui/public either:
# CMake embeds it from modules/ui/fluted-dial and getResource() serves it at
# /css/fluted-dial.css. Without these lines the dials render unstyled in the stub.
DIAL_CSS="$HERE/../../../../modules/ui/fluted-dial/css/fluted-dial.css"
[ -f "$DIAL_CSS" ] || { echo "missing $DIAL_CSS" >&2; exit 1; }
cp "$DIAL_CSS" "$ROOT/css/fluted-dial.css"

echo "Serving $ROOT on http://localhost:$PORT"
exec python3 -m http.server "$PORT" --directory "$ROOT" --bind 127.0.0.1

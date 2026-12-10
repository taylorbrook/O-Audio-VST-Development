#!/bin/bash
# Serve Source/ui/public with js/juce/index.js swapped for the stub, plus the
# shared fluted-dial stylesheet (v1.7.4) at css/fluted-dial.css — it lives in
# modules/ui/fluted-dial, outside the public folder, and the resource provider
# serves it at that URL. The page under test is otherwise BYTE-IDENTICAL to
# production — no import map, no edited HTML — so what renders here is what
# renders in the WebView.
#
# Unlike O-ReverseDelay's copy of this script, no separate preset-manager.js
# copy step is needed: O-Tapestop vendors the module at
# Source/ui/public/modules/preset-manager.js, which the resource provider
# serves at that same path, so the tree copy below already covers it.
#
# Usage: tests/ui-stub/serve-stub.sh [port] [root]
set -euo pipefail

PORT="${1:-8741}"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PUBLIC="$(cd "$HERE/../../Source/ui/public" && pwd)"
DIAL_CSS="$(cd "$HERE/../../../../modules/ui/fluted-dial/css" && pwd)/fluted-dial.css"
ROOT="${2:-$(mktemp -d)/ui-stub-root}"

rm -rf "$ROOT"
mkdir -p "$ROOT"
cp -R "$PUBLIC"/. "$ROOT"/
cp "$HERE/juce-stub.js" "$ROOT/js/juce/index.js"
[ -f "$DIAL_CSS" ] || { echo "fluted-dial stylesheet missing: $DIAL_CSS" >&2; exit 1; }
cp "$DIAL_CSS" "$ROOT/css/fluted-dial.css"

echo "Serving $ROOT on http://localhost:$PORT"
exec python3 -m http.server "$PORT" --directory "$ROOT" --bind 127.0.0.1

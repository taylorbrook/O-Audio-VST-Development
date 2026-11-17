#!/usr/bin/env bash
# TOOL-04: generator passes every schema 1.1.0 field through to the index entry,
# and each new domain value validates. Runs against a TEMP root; never touches the real tree.
# Env FIXTURE overrides the fixture (used by the negative control).
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SCRIPTS="$(cd "$HERE/.." && pwd)"
FIXTURE="${FIXTURE:-$SCRIPTS/fixtures/research/valid-reference.md}"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
mkdir -p "$TMP/research"
cp "$FIXTURE" "$TMP/research/all-fields.md"
for d in licensing ci testing i18n accessibility host-quirks; do
  sed "s/^domain: .*/domain: $d/" "$FIXTURE" > "$TMP/research/domain-$d.md"
done
python3 "$SCRIPTS/generate-resource-index.py" --root "$TMP" >"$TMP/gen.out" 2>"$TMP/gen.err"
rc=$?
if [ $rc -ne 0 ]; then echo "FAIL generator exit $rc"; cat "$TMP/gen.err"; exit 1; fi
python3 - "$TMP" <<'PY'
import json, sys
tmp = sys.argv[1]
idx = json.load(open(f"{tmp}/.claude/resource-index.json"))
docs = {d["path"]: d for d in idx["documents"]}
fails = 0
def case(name, ok, detail=""):
    global fails
    print(("PASS " if ok else "FAIL ") + name + ("" if ok else f"  {detail}"))
    fails += (not ok)
case("index version is 1.1.0", idx["version"] == "1.1.0", idx["version"])
e = docs.get("research/all-fields.md")
case("all-fields doc is indexed", e is not None, "missing from index")
if e:
    expect = {
        "status": "as-built-noted",
        "superseded_by": ["research/README.md"],
        "stale_reason": "Fixture field, set only to cover the schema.",
        "plugins": ["O-ParametricEQ"],
        "promoted_from": ".planning/research/AUDIT-2026-11-17.md@8f348be1",
        "last_verified": "2026-11-17",
        "juce_version": "8.0.15",
    }
    for k, v in expect.items():
        case(f"passthrough {k}", e.get(k) == v, f"got {e.get(k)!r}")
for d in ["licensing", "ci", "testing", "i18n", "accessibility", "host-quirks"]:
    x = docs.get(f"research/domain-{d}.md")
    case(f"domain {d} validates and is indexed", x is not None and x["domain"] == d,
         "skipped or wrong domain")
sys.exit(1 if fails else 0)
PY

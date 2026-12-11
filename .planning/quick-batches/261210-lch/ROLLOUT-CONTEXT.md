# Fluted-dial rollout — shared context for every batch item (locked 2026-12-10)

Follow-up to quick 261210-h2m. Read its SUMMARY first:
`.planning/quick/261210-h2m-recently-we-revised-the-look-of-the-dial/261210-h2m-SUMMARY.md`
(module contract, both tracer recipes, census table, batch list) and its PLAN (the commit and probe procedures).

Reference commits: module `6765f2f3` (modules/ui/fluted-dial 1.0.0), seed-knob recipe O-Tapestop 1.7.4 `a63ca01a`,
vine-arc recipe O-Comp 1.11.5 `70d41f78`.

## User decisions (do not revisit)

1. Every rotary knob in the suite becomes the fluted dial from `modules/ui/fluted-dial`. Value arcs (vine, SVG track/fill,
   CSS `--arc`) are removed, O-ReverseDelay's included.
2. The look is delivered by the shared module. Per-plugin drag, value entry, readouts, ARIA and parameter binding stay as
   they are; only the rotation write is re-pointed at `--fd-rot`.
3. Default placement when the dot scale does not fit: draw a SMALLER dial at the SAME centre inside the UNCHANGED click
   area (O-Comp's "placement B"). No dot closer than 1.0 px to any other painted box in en, fr and zh-Hans, in every
   pane/tab/state that shows a dial. Knob centres, captions, readouts and hit boxes do not move (0 px delta vs before).
4. Hover: a hover lift may scale the dial BODY and CAP only, never the dot scale. Where a plugin scales the whole knob on
   hover, move the transform so the scale stays still.
5. Palette: map `--fd-*` tokens to the plugin's own palette tokens; where the plugin has no equivalent, the module's wheat
   fallback stays (as in O-Comp).
6. Per plugin: patch version bump (CMakeLists), CHANGELOG entry in `## [X.Y.Z]` bracket form, `.planning/STATUS.md`,
   PLUGINS.md row, registry `used_by` row for the module. NO tags, no push.

## Non-negotiable process rules

- Stability first. Run every gate on the unmodified tree first and record the baseline; after the change the counts must
  match. Never weaken a gate. Gates: `node scripts/check-ui-labels.js --plugin <Name>`, `node scripts/check-i18n.js --strict-v2`,
  and every plugin-local `tests/ui_*` check. Hand-built gate trees / stub servers must serve `/css/fluted-dial.css`.
- Probes: before/after renders at 1x and 4x in en, fr, zh-Hans; rect-delta check (0 px); dot clearance check; interaction
  check (drag turns only the index, double-click entry, Alt-click reset, wheel if present, host→UI update). Screenshots go
  to `plugins/<Name>/.planning/improvements/261210-fluted-dial/` (untracked).
- Build + install each converted plugin with `./scripts/build-and-install.sh <Name>` (never overlapping another ninja/cmake
  run — use the exact-process waiter from the 261210-h2m plan), then `auval -a | grep -i <name>` and confirm the installed
  binary contains the new stylesheet.
- Shared checkout: another Claude session works here (O-AmbiComp, .claude/agent-memory, glossary scripts, foreign hunks in
  modules/registry.yaml). Every commit is built in a temp index from HEAD with only this item's paths, PLUGINS.md and
  registry blobs rebuilt from HEAD plus only this item's lines, `update-ref` guarded on the old HEAD; re-check
  `git branch --show-current` and `git status --short` immediately before each commit. Never `git add -A` / `commit -a`.
  Never run `scripts/regen-registry-used-by.sh` wholesale.
- Submodule guard: abort any commit that includes a path at or under `plugins/O-Orbit/libs/SAF`.
- One commit per plugin (plus one for a module version change). Do not commit PLAN/SUMMARY/STATE docs — the coordinator does.
- Long commands run in the background (600 s watchdog).
- If one plugin in a batch cannot be converted cleanly, leave it untouched (restore its paths), convert the rest, and
  report it in the SUMMARY with the reason — do not ship a degraded conversion.

## Further user decisions (asked and answered 2026-12-10, binding for every batch)

7. BIPOLAR dials keep their size and their centre-detent triangle; the dot scale omits its centre (top) dot on those dials.
   This needs a `--no-centre` flag on `modules/ui/fluted-dial/tools/dial-scale.js` (one small module commit by whichever
   item reaches a bipolar dial first; keep the selftest green). Do NOT shrink a dial to clear the triangle.
8. STEPPED dials that show one pip per step keep their pips and get NO dot scale: fluted body, cap and index only.
9. A dial with something sitting directly on it (O-simpleGrain's Attack under the ADSR toggle, 0 px gap) keeps the same drawn
   size as its class and simply omits the dots that would come within 1.0 px of the obstruction. Nothing moves, no dial is
   drawn smaller than its neighbours, and the plugin is NOT skipped. Apply the same rule to equivalent one-off cases
   elsewhere and report each one in the SUMMARY.
10. INDEX LINE and DOT SCALE are brown ink everywhere (the plugin's `--brown-text` / text-ink token, as in O-Tapestop and
    O-AnalogSaturation), never the plugin's old stem colour.
11. Sizes are set per size class, not per dial (consistency within a row), as in O-Comp.

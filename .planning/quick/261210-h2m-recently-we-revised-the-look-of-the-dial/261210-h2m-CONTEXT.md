# Quick 261210-h2m — CONTEXT (user decisions, locked 2026-12-10)

Request: "recently we revised the look of the dials - I would like to make these consistent across all plugins".

The revised look is the O-AnalogSaturation 2.0.1 fluted dial (commit 2cd66e16: fluted wheat rim, ink index line,
dot scale, body does not rotate), already hand-ported to O-AnalogEQ 1.5.8 (21dd5b25) and O-Marimba 1.16.6 (dfa68b24).

Decisions (asked and answered by the user):
1. Scope: ALL rotary knobs in the suite, both old styles — the "seed" conic knob with rotating `.knob-stem`
   and the SVG "vine arc" knob (`.knob-vine`). The vine-arc plugins lose the value arc.
2. Delivery: a SHARED CSS module under modules/ui (rim, cap, index line, dot scale) that every plugin links.
   Per-plugin drag / value-entry / readout code stays as is. The three already-ported plugins move onto the module too.
3. Rollout: TRACER first — one plugin of each old style — then stop and show screenshots. The remaining
   plugins are converted in batches only after the user's OK. Patch version bump per plugin, no tags.

Scope of THIS quick task: the shared module + the two tracer plugins + a census/rollout list for the rest.
The batches are follow-up work, not part of this task.

---
phase: 31-dsp-technique-gap-docs
plan: 01b
type: execute
# D-25 wave 1 runs as execution waves 1-2: 31-01 (pin, versions, test script), then 31-01b (manifest completion at
# the same PIN). Split from 31-01 for the context budget; the D-25 wave 2 doc batches start at execution wave 3.
wave: 2
depends_on: [31-01]
files_modified:
  - .planning/phases/31-dsp-technique-gap-docs/31-MANIFEST.md
autonomous: true
requirements: [DSP-01, DSP-02, DSP-03, DSP-04, DSP-05, DSP-06, DSP-07, DSP-08, DSP-09]

estimate:
  tokens: 90000
  raw_tokens: 90000
  tasks: 2
  confidence: low

must_haves:
  truths:
    - "Per D-21, D-05, D-06: 31-MANIFEST.md holds the Docs table (the eleven D-01 file names), Versions and tags at PIN for every candidate plugin and the five modules, Technique introductions at PIN (including the version that introduced O-MultiBandCompressor MS_MODE, PD-5), Lead corrections (every RESEARCH Pitfall 3 row plus the D-19 consumer count, each confirmed / refuted / changed), one Sources and one Candidates section per doc, the DSP-05 digest split and the Skipped files"
    - "Every manifest `in` path resolves at PIN (git cat-file -e), none is untracked or modified in `git status --porcelain`, every `verified` candidate's grep token is found in its path at PIN, and the verified candidates cover the nine SC1 plugins"
    - "Per D-21: every read is at the PIN 31-01 recorded; this plan never re-pins and never edits the PIN line, the versions header or the Skipped section"
    - "Per PD-14: a candidate whose PLUGINS.md row shows an in-progress stage is recorded `dropped` with the reason 'in development at PIN; not shipped'"
    - "After each of this plan's commits the phase test script still exits 1 on the pre-doc tree with exactly eleven FAIL lines, all 'missing file', so the completed manifest still parses"
    - "Per D-28: each of this plan's commits names exactly one file, the manifest"
  prohibitions:
    - statement: "MUST NOT change any file under plugins/ or modules/, or edit an existing research doc"
      status: resolved
      verification: test
    - statement: "MUST NOT open, stage or quote nielsen-dafx26.txt; every read goes through git at PIN, which never sees it"
      status: resolved
      verification: test
  artifacts:
    - path: .planning/phases/31-dsp-technique-gap-docs/31-MANIFEST.md
      provides: "Docs table, remaining versions rows, technique introductions, lead corrections, eleven Sources and eleven Candidates sections, DSP-05 digest split"
      contains: "## Candidates: DSP-"
  key_links:
    - from: .claude/scripts/tests/test-phase31-gap-docs.sh
      to: .planning/phases/31-dsp-technique-gap-docs/31-MANIFEST.md
      via: "VERSIONS parses the versions rows this plan adds (A2 Shipped-cell cross-check); the pre-doc run proves the completed file still parses"
    - from: .planning/phases/31-dsp-technique-gap-docs/31-MANIFEST.md
      to: PLUGINS.md
      via: "candidate spellings and the PD-14 in-progress stage marker"
---

<objective>
D-25 wave 1 of Phase 31, second half (execution wave 2): complete the source manifest at the PIN that 31-01 recorded. That means the Docs table, versions rows for every further candidate, technique introductions, lead corrections, eleven Sources and eleven Candidates sections, and the DSP-05 digest split.

Purpose: CONTEXT's scout leads were taken at an older commit, and eight of them are already wrong at HEAD (RESEARCH Pitfall 3). The manifest re-verifies them once at the PIN, so no doc plan cites a wrong path or a grep-only plugin (D-05, D-21). This work was split from 31-01 so that each plan fits inside the 100k smart zone.

Output: `31-MANIFEST.md` completed. Plans 31-02 .. 31-16 read it.
</objective>

<execution_context>
@~/.claude/gsd-core/workflows/execute-plan.md
@~/.claude/gsd-core/templates/summary.md
</execution_context>

<context>
@.planning/phases/31-dsp-technique-gap-docs/31-CONTEXT.md
</context>

<context_budget>
Estimate 90k tokens (chars/4 over what the executor reads and writes; `estimate-calibration` returned factor 1, sample_count 0, so confidence is `low` by derivation). Breakdown:
- Static, about 38k tokens: this plan (27k characters), `execute-plan.md` (40k), `summary.md` (12k), `31-CONTEXT.md` (32k), `.planning/PROJECT.md` (17k), `.planning/STATE.md` lines 1-52 (3k), `CLAUDE.md` (9k), and the two 31-01 sections below (10k).
- Task 1, about 16k: RESEARCH §"Source inventory per doc" and Pitfall 3 (23k characters, read once here), PLUGINS.md (8k), the generator (8k), DSP-01a evidence and file lists (8k), writes (4k), assertion and test runs (5k), commit (1k), the manifest at 31-01 state (5k).
- Task 2, about 37k: candidate evidence for about 70 candidates (60k characters at the capped read below), file lists for ten docs (20k), CHANGELOG entries (5k), lead-correction checks (6k), versions reads (4k), writes (37k), assertions, test run and one fix cycle (11k), SUMMARY (4k).
These read rules hold the estimate:
- `31-01-PLAN.md` (54k characters) is never read whole. Read only `sed -n '/^<planner_decisions>/,/^<\/planner_decisions>/p'` and `sed -n '/^<manifest_spec>/,/^<\/manifest_spec>/p'` on it.
- `.planning/STATE.md` is 166k characters: read lines 1-52 only.
- `31-RESEARCH.md` is read by section only, once, in Task 1: `sed -n '/^## Source inventory per doc/,/^## Existing research overlap/p'` and `sed -n '/^### Pitfall 3/,/^### Pitfall 4/p'`.
- Candidate evidence comes from a scratchpad script in two passes. Pass 1 lists files only (`git grep -l` per item 7 scope rule). Pass 2 reads `git grep -n -C3 -E <tokens> <PIN> -- <path> | head -40` per candidate. A further targeted `git show "${PIN}:<path>" | sed -n '<a>,<b>p'` range is read only when those lines cannot settle the verdict. Plugin source files are never opened whole.
- CHANGELOGs are never read whole (O-MicrotonalSampler's runs about 4.2k lines). Run `git grep -n -E '^## \[|<token>' <PIN> -- <CHANGELOG>` first, then read one entry by range.
- After Task 1, the manifest is not read back whole. Task 2 reads only its Docs table and the DSP-01a sections as the worked pattern; the assertion commands check the rest.
</context_budget>

<manifest_spec>
Shared rules and items 1, 3 and 9 are in `31-01-PLAN.md` `<manifest_spec>`; read that section per `<context_budget>`. They cover: the generator reads at PIN only, consumer counts use `':(glob)plugins/*/CMakeLists.txt'`, and `used_by` is never evidence. Item 3's version, CHANGELOG-head, tag and Published rules apply to every versions row this plan adds. 31-01 wrote items 1, 3 and 9. This plan inserts items 2 and 4-8 in item order. The items below were moved unchanged from 31-01, and the numbering is shared:
2. `## Docs`: `| Req | File | Profile | Type | Plan(s) | Target lines |`, eleven rows in D-01 order (DSP-01a, 01b, 01c, 02 .. 09); Profile and Type per PD-6 and PD-7; Plan(s): 01a 31-02, 01b 31-03, 01c 31-04, 07 31-05, 08 31-06, 02 31-08, 03 31-09, 04 31-10, 09 31-11, 05 `31-07, 31-12, 31-13 (digests); 31-14 (doc)`, 06 31-15; Target lines 150-400.
4. `## Technique introductions at PIN`: `| Plugin | Technique | Introduced in | Evidence (path (grep token)) |`. At least: O-MultiBandCompressor MS_MODE (PD-5), O-Comp external sidechain, O-MultiBandCompressor sidechain LPF clamp, O-MultiBandCompressor stereo-link rectify-before-sum, O-MicrotonalSampler CC dynamic crossfade, O-MicrotonalSampler keyswitch opt-in. A row the CHANGELOG at PIN cannot settle says `unsettled` with the reason.
5. `## Lead corrections`: `| # | Lead (source) | At PIN | Verdict |`, Verdict one of confirmed / refuted / changed. Rows: every RESEARCH Pitfall 3 row (MBC `Source/DSP/`; `LagrangeInterpolation.h` under `Source/dsp/`; vu-meter in O-ParametricEQ; processor meter ballistics; analog-eq-unit `make*` in `process()` plus the String concatenation; note-expression consumers 13 + 2 render harnesses vs CONTEXT D-19's 15; stock-synthesiser count among the nine with O-simpleBeatmaker comment-only; M/S introduced in 1.7.0; no streaming; no true-peak) and the CONTEXT D-07 lead "both EQ implementations are RBJ biquads plus tanh with no pre-warp".
6. Eleven `## Sources: <REQ> <file>` sections: `| Path | Role | In/Out | Reason |`, Role from PD-2's repo roles. Seed each from CONTEXT canonical refs and RESEARCH §"Source inventory per doc", with every path corrected to what exists at PIN. In: shipped code, module files, CHANGELOG, CMakeLists.txt, plugin `.planning/research/ARCHITECTURE.md`, stage RESEARCH / SUMMARY / VERIFICATION of the stage that built the technique, shipped tests and gate scripts. Out with a reason: PLAN.md and CONTEXT.md ("pre-build plan"), STATUS files, JSON critic reports, editor-only sources (except DSP-07, whose ballistics live in `Source/ui/public/index.html`). DSP-05 in-rows also carry the digest Reader (section 8).
7. Eleven `## Candidates: <REQ>` sections: `| Plugin | Verdict | Evidence | Note |`. Verdict exactly `verified` or `dropped`. A candidate with an in-progress PLUGINS.md stage is `dropped` per PD-14. Evidence for a verified row is exactly one backticked path then ` (grep ` + one backticked token + `)`, the token found by `git grep -F` in that path at PIN; a dropped row gives the reason in Note. Scope per doc:
   - DSP-01a: `git grep -l -E 'LinkwitzRiley|makeAllPass|Linkwitz' <PIN> -- 'plugins/*/Source'`; keep only band-splitting crossovers.
   - DSP-01b: O-Comp, O-MultiBandCompressor, `modules/effects/compressor-unit` (D-10: a row only when its detector or key filtering verifiably shares code or design), plus any plugin declaring a sidechain input bus (`git grep -l -E 'withInput *\( *"Sidechain|isSidechain|getBusBuffer *\([^)]*1' <PIN> -- 'plugins/*/Source'`) whose detector filters the key.
   - DSP-01c: the sixteen D-06 plugins. Kept only when the source encodes and decodes M/S; Note records the gain law (`0.5`, `1/sqrt2` or other) and the encode/decode tokens; "stereo width" naming, mono sums and comment-only hits are dropped.
   - DSP-02: O-simpleSubtractive plus every plugin with a PolyBLEP/BLAMP residual (`git grep -l -i -E 'polyblep|blamp' <PIN> -- 'plugins/*/Source'`); kept only when it band-limits an audible oscillator (leads O-Prism, O-Strata `SubOscillator`).
   - DSP-03: PD-4 rule over `git grep -l -E 'StateVariableTPT|SvfZDF|TPT' <PIN> -- 'plugins/*/Source'`; check at least O-simpleSubtractive, O-simpleWavetable, O-Prism, O-Strata, O-IntonationPad.
   - DSP-04: O-simpleAdditive plus any plugin running a summed sine partial bank as its voice (modal resonator banks are DSP-09 or mallet territory: dropped with reason).
   - DSP-05: O-MicrotonalSampler, O-simpleSampler, O-simpleBeatmaker, plus any plugin that plays back loaded sample files through a voice (`git grep -l -E 'AudioFormatReader|readFromAudioReader' <PIN> -- 'plugins/*/Source'`; granular instruments are dropped with a reason pointing to the Phase 30 granular docs).
   - DSP-06: every plugin whose `Source/` subclasses or instantiates the stock JUCE synthesiser, `juce::MPESynthesiser` or `WtSynthesiser` (comment-only hits dropped: lead O-simpleBeatmaker). Note: synth class; steal-hook tokens (`findFreeVoice`, `findVoiceToSteal`, `setNoteStealingEnabled`) found; per-note path (stock / MPE / NE when the plugin's CMakeLists.txt links `note-expression`).
   - DSP-07: O-Comp, O-MultiBandCompressor, O-AnalogEQ, O-ParametricEQ, O-AnalogSaturation, O-Marimba, `modules/metering/vu-meter`. Note: where the level is computed (processor block peak) and where ballistics run (WebView JS, or none), with tokens. True-peak / LUFS probe `git grep -i -l -E 'true.?peak|BS\.?1770|LUFS' <PIN> -- 'plugins/*/Source'` recorded as a Lead corrections row.
   - DSP-08: O-AnalogEQ, O-Marimba (via `modules/effects/analog-eq-unit`); any other `analog-eq-unit` consumer from CMake include dirs.
   - DSP-09: O-simplePhysicalModelSynth plus any plugin with a Karplus-Strong string loop (`git grep -l -i -E 'karplus' <PIN> -- 'plugins/*/Source'`); waveguide-only bow/reed/wind models are dropped with a reason pointing to their existing docs.
8. `## DSP-05 digest split`: `| Path | Role | Reader | Read mode |`, Reader exactly `31-07` (O-MicrotonalSampler), `31-12` (O-simpleSampler) or `31-13` (O-simpleBeatmaker); Read mode `full` or `by section: <grep tokens>` (anything over 600 lines, and every CHANGELOG, is by section).
</manifest_spec>

<tasks>

<task type="tracer">
  <name>Task 1: DSP-01a end to end - Docs table, DSP-01a candidates and sources, their versions rows, assertion script and the pre-doc test run, committed</name>
  <files>.planning/phases/31-dsp-technique-gap-docs/31-MANIFEST.md</files>
  <read_first>
    - .planning/phases/31-dsp-technique-gap-docs/31-MANIFEST.md (31-01 state: PIN line, versions table, Skipped)
    - .planning/phases/31-dsp-technique-gap-docs/31-01-PLAN.md (`<planner_decisions>` and `<manifest_spec>` only, by the sed ranges in `<context_budget>`)
    - this plan's `<manifest_spec>`
    - .planning/phases/31-dsp-technique-gap-docs/31-RESEARCH.md (§"Source inventory per doc" and §"Common Pitfalls" Pitfall 3 only)
    - PLUGINS.md (plugin spellings and the in-progress stage marker for PD-14)
  </read_first>
  <action>
Per D-21: read PIN from the manifest's `PIN:` line. Every read in this plan is at that PIN, through `git ls-tree`, `git show` or `git grep`. Never re-pin, and never touch the PIN line, the versions header or the Skipped section.
Per D-02, D-03, D-05 and `<manifest_spec>`: write the generator in the session scratchpad. It inserts item 2 (the Docs table, eleven rows, PD-6 profiles and PD-7 types) after the pinned sentence. It runs the DSP-01a scope rule from item 7 and writes `## Sources: DSP-01a research/linkwitz-riley-multiband-crossovers.md` (item 6) and `## Candidates: DSP-01a` (item 7) between the versions table and Skipped. It adds an item 3 versions row for any DSP-01a candidate not already in the table. Decide each verdict by what the code does, not by the hit (D-05). A band-splitting crossover is verified. Any other Linkwitz or allpass use is dropped with the reason.
Write the assertion script in the scratchpad. It takes a section-name filter so Task 2 can rerun it over the whole file. It checks: every in-row resolves at PIN; no in-row is dirty or untracked; every verified Evidence token is found at PIN; the Docs table names the eleven D-01 files. Run it on DSP-01a. Then run the phase test script. It must still exit 1 with only the eleven missing-file FAIL lines, which proves the inserted sections break neither PIN nor VERSIONS parsing.
Commit (re-check `git branch --show-current` and `git status --short` first): `git add .planning/phases/31-dsp-technique-gap-docs/31-MANIFEST.md` then `git commit -m "docs(31-01b): docs table and DSP-01a sources and candidates at the phase pin" -- .planning/phases/31-dsp-technique-gap-docs/31-MANIFEST.md`.
  </action>
  <verify>
    <automated>python3 -c "import re,subprocess,sys;t=open('.planning/phases/31-dsp-technique-gap-docs/31-MANIFEST.md').read();pin=re.search(r'(?m)^PIN: \x60([0-9a-f]{12})\x60$',t).group(1);g=lambda h:(re.search(r'(?ms)^## '+h+r'[^\n]*\n.*?(?=^## |\Z)',t) or [''])[0];s=g('Sources: DSP-01a');c=g('Candidates: DSP-01a');d=g('Docs');ins=re.findall(r'(?m)^\| \x60([^\x60]+)\x60 \| [^|]+ \| in \|',s);bad=[p for p in ins if subprocess.run(['git','cat-file','-e',pin+':'+p],stderr=subprocess.DEVNULL).returncode];ver=re.findall(r'(?m)^\| (O-[A-Za-z0-9-]+) \| verified \| \x60([^\x60]+)\x60 \(grep \x60([^\x60]+)\x60\)',c);miss=[(n,k) for n,p,k in ver if subprocess.run(['git','grep','-q','-F','-e',k,pin,'--',p]).returncode];names=[n for n,_,_ in ver];files=set(re.findall(r'research/[a-z0-9-]+\.md',d));print(pin,'in',len(ins),'unresolved',bad,'verified',names,'token-miss',miss,'docs',len(files));sys.exit(bool(bad or miss) or len(ins)<3 or 'O-MultiBandCompressor' not in names or not len(files)==11)"  # [HEAD=error:1 EXPECT==0] (manifest absent at HEAD)</automated>
    <fails_when>non-zero exit: a DSP-01a in-row unresolved at PIN, a verified token not found at PIN, fewer than 3 DSP-01a in-rows, O-MultiBandCompressor not verified for DSP-01a, or a Docs table that does not name exactly eleven research files</fails_when>
    <automated>O=$(bash .claude/scripts/tests/test-phase31-gap-docs.sh 2>&1); rc=$?; printf '%s\n' "$O" | grep -E '^FAIL|^FAILED' | head -20; [ "$rc" -eq 1 ] && printf '%s\n' "$O" | awk '/^FAIL / && /missing file/{n++} END{exit n!=11}' && ! printf '%s\n' "$O" | grep '^FAIL ' | grep -v 'missing file' | grep -q .  # [HEAD=error:1 EXPECT==0] (script absent at HEAD: bash exits 127)</automated>
    <fails_when>non-zero exit: the test script no longer exits 1 with exactly the eleven missing-file FAIL lines (the edited manifest broke PIN or VERSIONS parsing, or a control failed)</fails_when>
    <automated>c=$(git log -1 --format=%H -- .planning/phases/31-dsp-technique-gap-docs/31-MANIFEST.md) && test "$(git show --name-only --no-renames --format= "$c")" = ".planning/phases/31-dsp-technique-gap-docs/31-MANIFEST.md" && s=$(git log -1 --format=%s "$c") && printf '%s\n' "$s" | grep -q '^docs(31-01b): '  # [HEAD=error:1 EXPECT==0] (no manifest commit at HEAD)</automated>
    <fails_when>non-zero exit: the newest manifest commit names another path or lacks the (31-01b) scope</fails_when>
  </verify>
  <acceptance_criteria>
    - The Docs table holds the eleven D-01 file names with PD-6 profiles and PD-7 types
    - `## Sources: DSP-01a ...` and `## Candidates: DSP-01a` exist; every DSP-01a in-row resolves at PIN; O-MultiBandCompressor is verified with a token found at PIN
    - The PIN line, the versions header and the Skipped section are byte-identical to 31-01's commit (`git diff "$B"..HEAD -- .planning/phases/31-dsp-technique-gap-docs/31-MANIFEST.md` shows only added lines, where B is the 31-01 manifest commit from `git log --format=%H -1 --grep='^docs(31-01): phase pin'`)
    - The pre-doc test run still shows exactly eleven FAIL lines, all "missing file"
    - One commit, naming only the manifest
  </acceptance_criteria>
  <done>The generator, the assertion script and the test-script parse are proven on one doc at the PIN and committed.</done>
</task>

<task type="auto">
  <name>Task 2: Remaining ten docs - candidates, sources, versions rows, technique introductions, lead corrections, DSP-05 digest split; full assertions; committed</name>
  <files>.planning/phases/31-dsp-technique-gap-docs/31-MANIFEST.md</files>
  <read_first>
    - .planning/phases/31-dsp-technique-gap-docs/31-MANIFEST.md (the Docs table and the DSP-01a sections only, as the worked pattern)
    - this plan's `<manifest_spec>` items 4-8 and `<planner_decisions>` PD-4, PD-5, PD-8, PD-14 (already read in Task 1; no re-read)
    - .planning/phases/31-dsp-technique-gap-docs/31-CONTEXT.md (`<canonical_refs>` "Sources to distil"; D-05, D-06, D-07, D-09, D-10, D-18, D-19, D-20; already in context)
  </read_first>
  <action>
Per D-21, D-05, D-06 and `<manifest_spec>`: extend the Task 1 generator to DSP-01b, -01c, -02, -03, -04, -05, -06, -07, -08 and -09, inserting every section in item order. Candidate verdicts follow the scope rules in item 7, and each is decided by what the code does, not by the hit (D-05). The sixteen M/S plugins each get a gain-law Note (D-06). The DSP-03 rows apply PD-4. The DSP-06 rows carry synth class, steal hooks and per-note path (D-18, D-19). The DSP-07 rows say where the level and the ballistics are computed (the D-09 lead corrected). In-progress plugins are dropped per PD-14. Add an item 3 versions row for every further candidate, verified or dropped, and record each CMake/CHANGELOG disagreement in a Note line.
Write item 4 and settle PD-5: run `git log -S MS_MODE --oneline <PIN> -- plugins/O-MultiBandCompressor/Source/PluginProcessor.cpp`, then read that CHANGELOG entry at PIN. Write item 5 with a verdict for every RESEARCH Pitfall 3 lead, the D-19 count and the D-07 lead. Write item 8 per PD-8.
Rerun the Task 1 assertion script over the whole file, then the commands below. Then run the phase test script; it must still show only the eleven missing-file FAILs. Record in the SUMMARY: in and out counts per doc, verified and dropped counts per doc, the lead-correction verdicts, and every difference from the CONTEXT or RESEARCH leads.
Commit (re-check branch and status first): `git add .planning/phases/31-dsp-technique-gap-docs/31-MANIFEST.md` then `git commit -m "docs(31-01b): source manifest at the phase pin" -- .planning/phases/31-dsp-technique-gap-docs/31-MANIFEST.md`.
  </action>
  <verify>
    <automated>python3 -c "import re,subprocess,sys;t=open('.planning/phases/31-dsp-technique-gap-docs/31-MANIFEST.md').read();pin=re.search(r'(?m)^PIN: \x60([0-9a-f]{12})\x60$',t).group(1);ins=re.findall(r'(?m)^\| \x60([^\x60]+)\x60 \| [^|]+ \| in \|',t);bad=[p for p in ins if subprocess.run(['git','cat-file','-e',pin+':'+p],stderr=subprocess.DEVNULL).returncode];ver=re.findall(r'(?m)^\| (O-[A-Za-z0-9-]+) \| verified \| \x60([^\x60]+)\x60 \(grep \x60([^\x60]+)\x60\)',t);miss=[(n,k) for n,p,k in ver if subprocess.run(['git','grep','-q','-F','-e',k,pin,'--',p]).returncode];sc1={'O-Comp','O-MultiBandCompressor','O-AnalogEQ','O-MicrotonalSampler','O-simpleSubtractive','O-simpleAdditive','O-simpleSampler','O-simpleBeatmaker','O-simplePhysicalModelSynth'};gap=sorted(sc1-{n for n,_,_ in ver});print(pin,'in',len(ins),'unresolved',bad[:5],'verified',len(ver),'token-miss',miss[:5],'sc1-gap',gap);sys.exit(bool(bad or miss or gap) or len(ins)<60 or len(ver)<20)"  # [HEAD=error:1 EXPECT==0] (manifest absent at HEAD)</automated>
    <fails_when>non-zero exit: an unresolved in-row, a verified row whose token is not found at PIN, an SC1 plugin with no verified row, fewer than 60 in-rows or fewer than 20 verified rows</fails_when>
    <automated>python3 -c "import re,subprocess,sys;t=open('.planning/phases/31-dsp-technique-gap-docs/31-MANIFEST.md').read();rows=set(re.findall(r'(?m)^\| \x60([^\x60]+)\x60 \| [^|]+ \| in \|',t));st=[l[3:] for l in subprocess.run(['git','status','--porcelain'],capture_output=True,text=True).stdout.splitlines()];hit=sorted(rows & set(st));print('in-rows dirty or untracked:',hit);sys.exit(bool(hit) or 'nielsen-dafx26.txt' not in t.split('## Skipped')[-1])"  # [HEAD=error:1 EXPECT==0]</automated>
    <fails_when>non-zero exit: an in-row is untracked or modified, or the Skipped section does not name the paper path</fails_when>
    <automated>M=.planning/phases/31-dsp-technique-gap-docs/31-MANIFEST.md; for h in '## Docs' '## Versions and tags at PIN' '## Technique introductions at PIN' '## Lead corrections' '## DSP-05 digest split' '## Skipped'; do grep -q "^$h" "$M" || { echo "missing $h"; exit 1; }; done; awk '/^## Sources: DSP-/{s++} /^## Candidates: DSP-/{c++} END{exit !(s==11 && c==11)}' "$M" && ! grep -E '^\| `[^`]+` \| [^|]+ \| (31-[0-9]+) \|' "$M" | grep -v -E '\| 31-(07|12|13) \|' | grep -q . && echo sections-ok  # [HEAD=error:1 EXPECT==0]</automated>
    <fails_when>prints "missing", "sections-ok" absent, or non-zero exit (a section absent, not exactly eleven Sources or Candidates sections, or a digest-split Reader other than 31-07, 31-12, 31-13)</fails_when>
    <automated>O=$(bash .claude/scripts/tests/test-phase31-gap-docs.sh 2>&1); rc=$?; [ "$rc" -eq 1 ] && printf '%s\n' "$O" | awk '/^FAIL / && /missing file/{n++} END{exit n!=11}' && ! printf '%s\n' "$O" | grep '^FAIL ' | grep -v 'missing file' | grep -q . && c=$(git log -1 --format=%H -- .planning/phases/31-dsp-technique-gap-docs/31-MANIFEST.md) && test "$(git show --name-only --no-renames --format= "$c")" = ".planning/phases/31-dsp-technique-gap-docs/31-MANIFEST.md" && s=$(git log -1 --format=%s "$c") && printf '%s\n' "$s" | grep -q '^docs(31-01b): source manifest'  # [HEAD=error:1 EXPECT==0] (script and manifest absent at HEAD)</automated>
    <fails_when>non-zero exit: the completed manifest breaks the pre-doc test run, or the newest manifest commit names another path or is not the 31-01b source-manifest commit</fails_when>
  </verify>
  <acceptance_criteria>
    - Every in-row resolves at PIN and none is dirty; the paper is listed under Skipped by path only
    - Every verified candidate row is anchored by a token found at PIN, and SC1 is covered
    - Lead corrections has a verdict for every RESEARCH Pitfall 3 row, the D-19 count and the D-07 lead. Technique introductions either settles the MS_MODE version or marks it `unsettled`
    - Every digest-split Reader is 31-07, 31-12 or 31-13
    - The pre-doc test run still shows exactly eleven FAIL lines, all "missing file"
    - `git show --stat --no-renames` of each 31-01b commit names only the manifest
  </acceptance_criteria>
  <done>Every doc plan has a frozen, pin-resolved source list, a verified plugin set with evidence, and version and tag facts.</done>
</task>

</tasks>

<threat_model>
## Trust Boundaries

| Boundary | Description |
|----------|-------------|
| shared checkout -> commits | Other sessions hold uncommitted edits under `plugins/`, `modules/registry.yaml` and `.claude/agent-memory/*`, and may commit concurrently |
| working tree -> manifest | Untracked third-party text (the DAFx paper) sits inside a plugin tree the generator scans |
| manifest -> every doc plan | The Sources and Candidates sections decide what each doc may cite and which plugins it lists |

## STRIDE Threat Register

| Threat ID | Category | Component | Severity | Disposition | Mitigation Plan |
|-----------|----------|-----------|----------|-------------|-----------------|
| T-31-05 | Tampering | grep-only plugin rows published as users of a technique | medium | mitigate | Verified rows carry an evidence token read in context at PIN (D-05); doc plans re-check in table J |
| T-31-48 | Tampering | manifest commits in the shared checkout | high | mitigate | Single-path commits naming only the manifest; branch and status re-checked before each; `git show --name-only --no-renames` check in verify |
| T-31-49 | Information disclosure | DAFx paper text reaching the manifest | high | mitigate | The generator reads only through git at PIN, which never sees the untracked file; the paper's path stays under Skipped, written by 31-01 |
| T-31-50 | Repudiation | a manifest source that cannot be reproduced | medium | mitigate | The assertion script proves every in-row resolves at PIN and none is dirty or untracked; the PIN line is never edited here |
| T-31-SC | Tampering | npm/pip/cargo installs | high | accept | No package is installed; git and python3 are already present |
</threat_model>

<verification>
- Task 1 and Task 2 assertion commands exit 0
- `bash .claude/scripts/tests/test-phase31-gap-docs.sh` exits 1 with only the eleven missing-file FAILs after each commit
- `git diff "$B"..HEAD -- .planning/phases/31-dsp-technique-gap-docs/31-MANIFEST.md` adds lines only (B = the 31-01 manifest commit); the PIN line, the versions header and Skipped are unchanged
</verification>

<success_criteria>
- The manifest is complete at the 31-01 PIN: Docs, versions, technique introductions, lead corrections, eleven Sources and eleven Candidates sections, the DSP-05 digest split, Skipped (D-21, D-05, D-06)
- Two commits, each naming only the manifest (D-28)
- The phase test script parses the completed manifest unchanged
</success_criteria>

<output>
Create `.planning/phases/31-dsp-technique-gap-docs/31-01b-SUMMARY.md` when done.
</output>

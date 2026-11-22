---
phase: 33-close-out-drift-guard-enforcement
plan: 12b
type: execute
# Split from 33-12 for the context budget (the 31-01b precedent). D-18 wave 2 (content) still ends with 33-13;
# 33-12b runs as execution wave 13 and every later plan moved one execution wave later.
wave: 13
depends_on: [33-12]
files_modified:
  - .planning/phases/33-close-out-drift-guard-enforcement/33-MANIFEST.md
  - research/repo-modernization-audit-2026-09-21.md
  - research/O-Contrabass-body-acoustics.md
  - research/framework-updates-2026-07.md
  - research/logic-pro-multichannel-octaphonic-dbap.md
  - research/microtonal-dorico-integration.md
  - research/wavetable-synthesis-o-intonationpad.md
  - research/wavetable-synthesis-o-prism.md
autonomous: true
requirements: [LINT-04]

estimate:
  tokens: 45000
  raw_tokens: 45000
  tasks: 2
  confidence: low

must_haves:
  truths:
    - "Per RV29.IN-01 (content half), scope addition SA-2 in 33-MANIFEST `## Scope additions` (not named in CONTEXT; justified there): the 25 absolute home-directory paths in seven research docs are gone: repo paths become repo-relative backticked paths that exist at HEAD (a path absent at HEAD becomes plain text marked as removed, so `repo-path-missing` stays clean), the local JUCE checkout is named as the `JUCE_DIR` checkout; `git grep -c` for the home-path pattern over research/ is 0"
    - "Only the hit lines change: each doc's commit rewrites exactly the lines that held a home path at the PIN (`git show --numstat` reads `<n> <n>` where n is that doc's PIN hit-line count)"
    - "RV29.IN-01's census row names SA-2 in Detail and ends Outcome `fixed` with the seven shas; the lint-rule half stays 33-15's (SA-3)"
    - "Per PD-15: one commit per doc naming only it; the corpus check exits 0"
  prohibitions:
    - statement: "MUST NOT write an absolute home-directory path, user name or machine path into any tracked file"
    - statement: "MUST NOT change any line of the seven docs other than its home-path hit lines"
  artifacts:
    - path: .planning/phases/33-close-out-drift-guard-enforcement/33-MANIFEST.md
      provides: "RV29.IN-01 census row: Outcome fixed, the seven doc commit shas, SA-2 named"
      contains: "RV29.IN-01"
  key_links:
    - from: research/wavetable-synthesis-o-prism.md
      to: plugins/O-Prism/Source/dsp/WavetableGenerator.cpp
      via: "the rewritten repo-relative backticked path resolves at HEAD (repo-path-missing clean)"
    - from: .planning/phases/33-close-out-drift-guard-enforcement/33-MANIFEST.md
      to: research/repo-modernization-audit-2026-09-21.md
      via: "RV29.IN-01 Evidence records each doc's single-file commit sha"
---

<objective>
Remove the 25 absolute home-directory paths from seven research docs (RV29.IN-01, content half).

This is scope addition SA-2: CONTEXT does not name it. 33-MANIFEST `## Scope additions` justifies it. The repo has been public since 2026-08-03, the paths disclose a user name and machine layout, and 29-REVIEW-DISPOSITION defers IN-01 to Phase 33. The lint-rule half is 33-15's (SA-3). The work was split from 33-12 for the context budget.

Purpose: 33-15's `home-path-absolute` error rule can land only on a corpus with 0 hits.
Output: seven single-doc commits, the RV29.IN-01 outcome, zero home paths in research/.
</objective>

<execution_context>
@~/.claude/gsd-core/workflows/execute-plan.md
@~/.claude/gsd-core/templates/summary.md
</execution_context>

<context>
@.planning/phases/33-close-out-drift-guard-enforcement/33-MANIFEST.md
@research/README.md
</context>

<tasks>

<task type="tracer">
  <name>Task 1: One doc end to end - repo-modernization-audit-2026-09-21.md (4 hit lines: JUCE checkout, subpaths, the hard-coded-home finding)</name>
  <files>research/repo-modernization-audit-2026-09-21.md, .planning/phases/33-close-out-drift-guard-enforcement/33-MANIFEST.md</files>
  <read_first>
    - `git grep -n -E '/Users/[^/ ]+/' -- research/` output (the 25 lines; read the user name only from this output, never write it)
    - research/README.md (## Citations: repo-path form)
    - .planning/phases/33-close-out-drift-guard-enforcement/33-MANIFEST.md (## Scope additions row SA-2; ## Backlog census row RV29.IN-01)
  </read_first>
  <action>
Per RV29.IN-01 and SA-2: run PD-14 on the doc. Rewrite each hit line in place on the same line (no line added or removed). The local JUCE checkout becomes "the local JUCE checkout (`JUCE_DIR`)". A path inside that checkout keeps its subpath written relative to it as `$JUCE_DIR/<subpath>`. The finding about a hard-coded home directory keeps its meaning ("a hard-coded absolute home-directory path") without spelling the path. A path under the repo root becomes the repo-relative path in backticks when `test -e <repo-relative path>` succeeds at HEAD; otherwise it becomes plain text with "(no longer in the repo)". No other text changes. Run the validator and the PD-13 gate. Commit the doc alone (`docs(33-12b): repo-relative paths in repo-modernization-audit-2026-09-21`). Record the sha in RV29.IN-01's Evidence. Its Detail, set by 33-02, reads `SA-1; SA-2 content half (33-12b), SA-3 rule half (33-15)`; correct it to that text if it differs. Outcome stays `pending`. Commit the manifest alone.
  </action>
  <verify>
    <automated>F=research/repo-modernization-audit-2026-09-21.md; O=$(git grep -c -E '/Users/[^/ ]+/' -- "$F"); r=$?; [ "$r" -le 1 ] || { echo "search failed rc=$r"; exit 2; }; echo "hits=[$O]"; [ -z "$O" ] || exit 1; python3 .claude/hooks/validators/validate-research-frontmatter.py "$F" || exit 1; L=$(python3 .claude/scripts/research-lint.py "$F" 2>&1); B=$(printf '%s\n' "$L" | grep -E '^research/[^:]+:[0-9]+: (error|warn) ' | grep -v -E ': warn (never-verified|juce-version-stale|age-stale) '); echo "strict-relevant=[$B]"; test -z "$B"  # [HEAD=hits:4 EXPECT==0]</automated>
    <fails_when>a non-empty hits list, a git grep status above 1, validator exit 2, or a non-empty strict-relevant list (repo-path-missing included)</fails_when>
    <automated>P=$(sed -n 's/^PIN: `\([0-9a-f]\{12\}\)`$/\1/p' .planning/phases/33-close-out-drift-guard-enforcement/33-MANIFEST.md); [ -n "$P" ] || exit 2; F=research/repo-modernization-audit-2026-09-21.md; c=$(git log -1 --format=%H -- "$F") || exit 2; N=$(git show --name-only --no-renames --format= "$c") || exit 2; [ "$N" = "$F" ] || { echo "not single-file: $N"; exit 1; }; G=$(git grep -c -E '/Users/[^/ ]+/' "$P" -- "$F") || exit 2; n=$(printf '%s\n' "$G" | awk -F: '{print $NF}'); S=$(git show --numstat --no-renames --format= "$c") || exit 2; s=$(printf '%s\n' "$S" | awk '{print $1" "$2}'); echo "pin hit lines=$n numstat=$s"; [ "$s" = "$n $n" ]  # [HEAD=error:2 EXPECT==0] (no manifest PIN at HEAD)</automated>
    <fails_when>exit 2 (no PIN, or a git call failed), "not single-file", or a numstat other than the PIN hit-line count in both columns (text changed beyond the hit lines)</fails_when>
  </verify>
  <acceptance_criteria>
    - The doc holds no home path, passes the validator and the PD-13 gate, and its commit names only it and rewrites only its 4 hit lines
    - RV29.IN-01 Evidence holds the sha; its Detail names SA-2 and SA-3
  </acceptance_criteria>
  <done>The rewrite path (JUCE checkout, subpath, meaning-preserving finding) is proven on one doc and gated.</done>
</task>

<task type="auto">
  <name>Task 2: The other six docs (21 hit lines); RV29.IN-01 fixed; zero home paths in research/; corpus check</name>
  <files>research/O-Contrabass-body-acoustics.md, research/framework-updates-2026-07.md, research/logic-pro-multichannel-octaphonic-dbap.md, research/microtonal-dorico-integration.md, research/wavetable-synthesis-o-intonationpad.md, research/wavetable-synthesis-o-prism.md, .planning/phases/33-close-out-drift-guard-enforcement/33-MANIFEST.md</files>
  <read_first>
    - the Task 1 `git grep -n` output (the remaining 21 lines)
    - .planning/phases/33-close-out-drift-guard-enforcement/33-MANIFEST.md (## Backlog census row RV29.IN-01)
  </read_first>
  <action>
Per RV29.IN-01 and SA-2, apply Task 1's rewrite rules to each remaining doc: PD-14 first, each hit line rewritten in place, and no other text changes. microtonal-dorico-integration.md was edited by 33-09 for links only; its home-path line is this plan's. Run the validator and the PD-13 gate per doc. Make one commit per doc naming only it (`docs(33-12b): repo-relative paths in <doc stem>`). Set RV29.IN-01's Outcome to `fixed` with the seven shas; the Detail notes that the lint-rule half is 33-15's (SA-3). Commit the manifest alone. Per D-21, run the corpus check last.
  </action>
  <verify>
    <automated>O=$(git grep -c -E '/Users/[^/ ]+/' -- research/); r=$?; [ "$r" -le 1 ] || { echo "search failed rc=$r"; exit 2; }; n=$(printf '%s\n' "$O" | awk -F: 'NF>1{s+=$NF} END {print s+0}'); echo "home paths in research/: $n"; test "$n" -eq 0  # [HEAD=25 EXPECT==0]</automated>
    <fails_when>a count above 0, or exit 2 (git grep failed)</fails_when>
    <automated>P=$(sed -n 's/^PIN: `\([0-9a-f]\{12\}\)`$/\1/p' .planning/phases/33-close-out-drift-guard-enforcement/33-MANIFEST.md); [ -n "$P" ] || exit 2; for F in research/repo-modernization-audit-2026-09-21.md research/O-Contrabass-body-acoustics.md research/framework-updates-2026-07.md research/logic-pro-multichannel-octaphonic-dbap.md research/microtonal-dorico-integration.md research/wavetable-synthesis-o-intonationpad.md research/wavetable-synthesis-o-prism.md; do python3 .claude/hooks/validators/validate-research-frontmatter.py $F || exit 1; L=$(python3 .claude/scripts/research-lint.py $F 2>&1); B=$(printf '%s\n' "$L" | grep -E '^research/[^:]+:[0-9]+: (error|warn) ' | grep -v -E ': warn (never-verified|juce-version-stale|age-stale) '); [ -z "$B" ] || { echo "strict-relevant $F: $B"; exit 1; }; c=$(git log -1 --format=%H -- $F) || exit 2; N=$(git show --name-only --no-renames --format= "$c") || exit 2; [ "$N" = "$F" ] || { echo "not single-file $F"; exit 1; }; G=$(git grep -c -E '/Users/[^/ ]+/' "$P" -- $F) || exit 2; n=$(printf '%s\n' "$G" | awk -F: '{print $NF}'); S=$(git show --numstat --no-renames --format= "$c") || exit 2; s=$(printf '%s\n' "$S" | awk '{print $1" "$2}'); [ "$s" = "$n $n" ] || { echo "beyond hit lines $F: pin=$n numstat=$s"; exit 1; }; done; echo paths-ok</automated>
    <fails_when>validator exit 2, a "strict-relevant" line (repo-path-missing included), a "not single-file" or "beyond hit lines" line, exit 2, or "paths-ok" absent</fails_when>
    <automated>python3 -c 'import sys;t=open(".planning/phases/33-close-out-drift-guard-enforcement/33-MANIFEST.md",encoding="utf-8").read().split("## Backlog census",1)[1].split("\n## ",1)[0];r=[l.split("|") for l in t.splitlines() if l.startswith("| RV29.IN-01 ")];print(r and [c.strip() for c in r[0]]);sys.exit(0 if len(r)==1 and "SA-2" in r[0][5] and r[0][7].strip()=="fixed" else 1)'  # [HEAD=error:1 EXPECT==0]</automated>
    <fails_when>non-zero exit: no single RV29.IN-01 row, SA-2 absent from its Detail, or Outcome other than fixed</fails_when>
    <automated>O=$(bash .claude/scripts/check-research-corpus.sh 2>&1); rc=$?; printf '%s\n' "$O" | tail -3; [ "$rc" -eq 0 ]  # D-21: every plan ends with the corpus check</automated>
    <fails_when>non-zero exit, or a "CHECK n (" failure line</fails_when>
  </verify>
  <acceptance_criteria>
    - Zero home-directory paths under research/; seven single-file commits, each rewriting only its PIN hit lines; no repo-path-missing finding
    - RV29.IN-01 `fixed` with the seven shas and SA-2 named; corpus check exits 0
  </acceptance_criteria>
  <done>research/ holds no home paths, and 33-15 can add its rule on a clean corpus.</done>
</task>

</tasks>

<threat_model>
## Trust Boundaries

| Boundary | Description |
|----------|-------------|
| research docs -> public repo | The repo is public; home paths disclose a user name and machine layout |
| path rewrite -> doc claims | A rewrite that touches more than the path can change a claim |

## STRIDE Threat Register

| Threat ID | Category | Component | Severity | Disposition | Mitigation Plan |
|-----------|----------|-----------|----------|-------------|-----------------|
| T-33-28 | Information disclosure | absolute home paths in research/ | medium | mitigate | Rewritten repo-relative; zero-count gate; 33-15 adds the `home-path-absolute` error rule (SA-3) |
| T-33-66 | Tampering | claim text changed by a path rewrite | low | mitigate | Per-commit numstat must equal the doc's PIN hit-line count in both columns; single-file commits |
| T-33-SC | Tampering | npm/pip/cargo installs | high | accept | No package is installed |
</threat_model>

<verification>
- Zero home paths under research/; seven single-file commits rewriting only hit lines; RV29.IN-01 `fixed`; `bash .claude/scripts/check-research-corpus.sh` exits 0
</verification>

<success_criteria>
- research/ free of home paths, with SA-2 visible in the census row and the scope-additions table
</success_criteria>

## Artifacts this phase produces

- Repo-relative path rewrites in the seven docs listed in `files_modified`
- `33-MANIFEST.md`: RV29.IN-01 Outcome `fixed`, the seven shas, SA-2 / SA-3 named

<output>
Create `.planning/phases/33-close-out-drift-guard-enforcement/33-12b-SUMMARY.md` when done.
</output>

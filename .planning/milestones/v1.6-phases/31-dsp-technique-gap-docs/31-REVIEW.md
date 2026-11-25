---
phase: 31-dsp-technique-gap-docs
reviewed: 2026-11-21T17:30:55Z
depth: standard
files_reviewed: 7
files_reviewed_list:
  - .claude/scripts/tests/test-phase31-gap-docs.sh
  - .claude/scripts/tests/test-phase31-gap-docs-mutations.sh
  - research/additive-synthesis-partial-bank.md
  - research/analog-eq-modelling.md
  - research/karplus-strong-simple-physical-models.md
  - research/sampler-beatmaker-design.md
  - research/voice-allocation-rt-safe-stealing.md
findings:
  critical: 0
  warning: 2
  info: 5
  total: 7
  necessity: 0
status: issues_found
---

# Phase 31: Code Review Report

**Reviewed:** 2026-11-21T17:30:55Z
**Depth:** standard
**Files Reviewed:** 7
**Status:** issues_found

## Narrative Findings (AI reviewer)

## Summary

This is an incremental review of the gap-closure changes in `d36c4976..HEAD`: plan 31-17 (doc fixes) and plan 31-18 (gate hardening and the mutation sweep). The prior round's IN-04 and IN-05 stay open, as recorded in 31-REVIEW-DISPOSITION.md, and are not raised again here.

**What was run**
- **Gate.** Exits 0 with 158 PASS lines, 0 FAIL and 0 SKIP.
- **Mutation sweep.** Exits 0. 79 mutants (55 `p.append` deletions plus 24 fixed replacements), all killed.
- **CR-01 mutant.** I ran the GIT_* filter-disabled mutant by hand to see which checks catch it.
- **Probes.** I probed `commit_files` and `a5` directly.
- **Stock search.** I simulated JUCE's `findVoiceToSteal` from `~/JUCE` at 8.0.15.

**Doc fixes checked at PIN `a938612e01d3`**
- **Additive tilt.** `effectiveDecayRate()` gives r = (spectralDecay + velLevel·velToDecay)·0.35, where `velLevel = jlimit(0, 1, velocity)` and `kTauRampSeconds = 2`. That yields 45.6 dB and 91.2 dB. Correct.
- **Karplus–Strong clamp onset.** D#7 (2489 Hz, threshold 2481 Hz) and B6 (1975.5 Hz, threshold 1866 Hz) match the clamp `jlimit(1, 0.45 fs, f_k)`. Correct.
- **Sampler cap range.** 1..16, default 16 (`AudioParameterInt` "polyphony"). Correct.
- **Analog-EQ citation.** The Paiva citation is gone and no URL is left behind.
- **Voice-allocation link.** The sibling link is reworded.

**What failed**
- **Sampler doc.** The new text states the cap-15 and cap-14 outcomes as unconditional. Both are worst cases (WR-01).
- **Gate.** The WR-06 fix covers `git log` but not the per-commit `git show`, so A7 can still pass a commit it never read (WR-02).
- **Smaller items.** One wrong onset note in the Karplus–Strong As Built row, a CR-01 decoy that never reproduces the original leak, a scheme-less URL bypass of the PD-10 cap, and two wording items.

**Necessity.** Assessed with `necessity-review.md`. No necessity findings.

## Warnings

### WR-01: Sampler doc states the cap-15 and cap-14 steal outcomes as unconditional; both hold only in a worst case

**File:** `research/sampler-beatmaker-design.md:191, 283` (the same wording is in `research/voice-allocation-rt-safe-stealing.md:272, 296`, which 31-17 copied it from)

**Issue:** The new sentence reads: "a cap of 15 steals the real lowest held note and a cap of 14 or less does not hold". The As Built open item repeats it: "at 15 the lowest held note is stolen".

The stock search at JUCE 8.0.15 (`juce_Synthesiser.cpp`, `findVoiceToSteal`) does not do either unconditionally.

- **Cap 15, with 15 active voices and 1 idle.**
  - The idle voice reports note -1, so it becomes `low`.
  - That removes the protection from the real lowest held note. It does not select that note.
  - Rule 4 ("oldest voice that isn't protected") returns the **oldest** voice that is neither `low` nor `top`.
  - Simulated: hold E4 first, then C4, then 13 higher notes. The victim is E4 (64), not C4 (60).
  - So the lowest held note is stolen only when it is also the oldest unprotected voice.
- **Cap 14 or less.**
  - Rule 2 (oldest released voice) runs before rule 3. `isPlayingButReleased()` requires `isVoiceActive()`, so it never matches an idle voice.
  - If any active voice is in its release, that voice is stolen and the cap holds.
  - Simulated: 13 held voices, 1 releasing and 2 idle. The victim is the active releasing voice.
  - The cap fails only when every active voice is key-down. Voices held by the sustain pedal also compete with the second idle voice by age in rule 3.

The sampler doc is a design reference. Stating the worst case as the rule misstates what the shipped `noteOn` override (`PluginProcessor.h`, grep `stopVoice (steal, /*velocity=*/0.0f, /*allowTailOff=*/false);`) does.

**Fix:** Qualify both places in the sampler doc, and the voice-allocation doc's line 272 and line 296, along these lines:
> Below that the search also sees idle voices and counts one as the lowest held note. At a cap of 15 the real lowest held note loses its protection, and it is stolen when it is the oldest unprotected voice. At a cap of 14 or less, when no active voice is releasing, the search returns a second idle voice and the cap does not hold.

For the As Built cell:
> below 15 the cap does not hold while no voice is releasing; at 15 the lowest held note is unprotected (derived, ...)

### WR-02: A7 scope check reads the per-commit file list without checking `git show`'s exit status, so it still passes vacuously (residual of the WR-06 class)

**File:** `.claude/scripts/tests/test-phase31-gap-docs.sh:594-598` (used at 732-737)

**Issue:**
- **The gap.** `commit_files()` returns `subprocess.run([... "show", "--name-only", ...]).stdout` and never looks at `returncode`. If `git show` fails for a phase commit, the commit's file list is `[]` and `a7` finds nothing to flag. Ways it can fail include a missing object in a partial or promisor clone, an object-store error, or a timeout on a lazy fetch.
- **Why the WR-06 fix misses it.** The fix checks only `git log`. Here the log succeeds and the commit is still counted toward "phase commits present", so `a7_log` passes too.
- **Probed.** `commit_files(".", "f"*40)` returns `[]`. `a7([("f"*40, "docs(31-02): x", [])], [], False)` returns `[]`, a PASS.
- **Which modes are affected.**
  - In full mode, a failing `show` on a per-doc commit is still caught indirectly ("no phase commit holds exactly …").
  - A failing `show` on any other phase commit is invisible. That includes planning, test-script and gap-closure commits: the commits most likely to stray into `plugins/` or `modules/`.
  - In `--doc` mode every such commit is invisible.
- **The sweep cannot see this.** It only deletes predicates. It never injects a failing subprocess.

**Fix:**
```python
def commit_files(repo, sha):
    r = subprocess.run(["git", "-C", repo, "show", "--name-only", "--no-renames", "--format=", sha],
                       capture_output=True, text=True, env=clean_git_env())
    if r.returncode != 0:
        return None
    return [f for f in r.stdout.splitlines() if f]
```
Then, in `a7`, turn `files is None` into a problem: `"%s git show failed" % sha[:8]`. Add a NEGCTL that passes a commit tuple whose file list is `None`. Also add a sweep FIXED entry that drops the new check.

## Info

### IN-01: Karplus–Strong As Built row puts the start of mode stacking at the clamp onset

**File:** `research/karplus-strong-simple-physical-models.md:215`

**Issue:** The row was edited in this round (Bb6 → B6) and reads "from about B6 to D#7 upward modes stack on one frequency".
- B6 (full inharmonicity) and D#7 (none) are where the **eighth mode alone** reaches the 0.45 fs clamp. A single clamped mode stacks with nothing.
- From the shipped law `f_k = f0·k·√(1+B k²)`, `jlimit(1, 0.45 fs, f_k)` at 44.1 kHz, two modes share 19 845 Hz from **D7** (full inharmonicity) and from **F#7** (none).
- Lines 152 and 176 correctly say "reaches the clamp" and "clamped from"; only this cell says "stack".

**Fix:** "out-of-range modes are clamped to 0.45 fs, not dropped: from about B6 (full inharmonicity) or D#7 (none) the eighth mode sits on the clamp, two modes share it from D7 or F#7, and four of eight do by C8 at 44.1 kHz".

### IN-02: CR-01 decoy injects all three GIT_* variables at once, so the original leak path is never reproduced and the decoy-HEAD check cannot fire

**File:** `.claude/scripts/tests/test-phase31-gap-docs.sh:1231-1241, 1259-1282, 1296-1297`

**Issue:** I ran the gate with the `GIT_*` filter disabled. The output:
- `isolation_problems` reported only "temp repo git dir not under the temp dir".
- The temp-repo setup failed with "pathspec 'plugins/X/a.md' did not match".
- The decoy index and HEAD stayed unchanged.

The cause:
- `GIT_WORK_TREE=decoy` is injected together with `GIT_DIR`, so `git add plugins/X/a.md` resolves against the decoy work tree and fails. Nothing ever lands in the decoy.
- The CR-01 reproduction was `GIT_DIR` alone, with commits landing in the foreign repo. That path is never exercised.
- "decoy HEAD changed" is reachable only through its synthetic NEGCTL (line 1297), so the sweep's kill of that `p.append` proves the string is wired, not that the check can trip.

Detection still works, through the git-dir check and the setup failure, but the decoy does less than the header claims.

**Fix:** Run the isolation block once for each variable, in its own fresh temp repo: `GIT_DIR` alone, `GIT_INDEX_FILE` alone, then `GIT_WORK_TREE` alone. Each run then gives its detector a real chance to fire.

### IN-03: A5 body-URL check sees only `http(s)://` URLs; a scheme-less DOI or a name-only citation still slips past the PD-10 cap

**File:** `.claude/scripts/tests/test-phase31-gap-docs.sh:203-205, 581-586`

**Issue:** `URL_RE` and `BODY_URL_RE` both require a scheme.
- **Probed.** I inserted "See doi.org/10.1155/2011/347645 (Paiva et al. 2011)." into the analog-EQ Pitfalls. `a5` returned `[]`.
- **The gap.** A fourth external source can still be cited outside Sources by DOI host, by `www.` address or by author and year. WR-05's root cause was exactly that kind of citation.
- **Header wording.** The header's A5 claim says "every URL on a non-fence line", which is accurate. But "WHAT IT DOES NOT CLAIM" does not list URL-less citations.

**Fix:** Either widen the pattern to `(?:https?://|\bdoi\.org/|\bwww\.)\S+`, or state in WHAT IT DOES NOT CLAIM that citations without a scheme are left to the claim-check.

### IN-04: Voice-allocation "Where the fade lives" calls the 2 ms tail "the port's" two paragraphs after saying it is not in the port

**File:** `research/voice-allocation-rt-safe-stealing.md:210` (vs. line 191)

**Issue:**
- **The contradiction.** Line 191 says "The click is handled in the voice, not the port". The reworded line 210 says "the port's 2 ms raised cosine, described under WtSynthesiser above".
- **The list.** The new comma-joined parenthetical, "(the port's 2 ms raised cosine, described under WtSynthesiser above, the MPE voice's 3 ms decay)", also reads as a three-item list.

**Fix:** "(the wavetable voice's 2 ms raised cosine, described under WtSynthesiser above; the MPE voice's 3 ms decay)".

### IN-05: Analog-EQ alternative still titled "Transformer or valve stage models" but now describes only the transformer, and repeats itself

**File:** `research/analog-eq-modelling.md:164`

**Issue:**
- **Title.** After 31-17 removed the Paiva citation, the bullet says nothing about valve stages.
- **Repetition.** The new first sentence ends "…not a memoryless curve", and the next sentence opens "It trades a memoryless curve for…".

**Fix:** Retitle the bullet "Transformer stage models", or add one sentence on valve stages. Drop "not a memoryless curve" from the first sentence.

---

_Reviewed: 2026-11-21T17:30:55Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_

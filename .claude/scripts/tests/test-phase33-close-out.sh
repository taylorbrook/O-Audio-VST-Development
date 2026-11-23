#!/usr/bin/env bash
# Phase 33 (Close-out & Drift-Guard Enforcement) test script (33 D-20, D-21, D-22; planner decisions PD-1..PD-20
# in 33-MANIFEST.md). 33-01 wrote the skeleton (flags, PIN, helpers, class K with its temp-repo controls).
# Mutation sweep: test-phase33-close-out-mutations.sh (every listed predicate killed by a control).
#
# Usage:
#   bash .claude/scripts/tests/test-phase33-close-out.sh                    # full run: real repo + controls
#   bash .claude/scripts/tests/test-phase33-close-out.sh --controls-only    # synthetic and temp-root cases only
#   bash .claude/scripts/tests/test-phase33-close-out.sh --final            # full run, plus (class B) no census
#                                                                           # Outcome `pending`
#
# WHAT IT CLAIMS (PIN read from the `PIN: <12 hex>` line of 33-MANIFEST.md; FAIL K when absent or malformed):
#   K commit scope: every `<type>(33-NN[x]):` commit in PIN..HEAD (files listed with git show --name-only
#     --no-renames, so both sides of a rename count) touches none of: plugins/, .github/, .claude/agent-memory/,
#     .claude/compaction-snapshot.md, .planning/state.json, .claude/frontmatter-issues.txt, CLAUDE.md, the paper
#     (*nielsen-dafx26.txt) or a gate-report.json. modules/registry.yaml and .claude/resource-index.json are
#     allowed only as the sole file of their commit, and modules/registry.yaml only under scope 33-25 (PD-16,
#     EDGE-04). `git log PIN..HEAD` must exit 0 and PIN must be an ancestor of HEAD. History scan: the paper is in
#     no commit reachable from any ref (`git log --all`), and .claude/frontmatter-issues.txt is in no commit
#     reachable from any ref but not from PIN (it was tracked before Phase 29 and deleted by 29-24).
#     Controls (always run): synthetic commit lists for every ban, the lettered scope (33-12b), the sole-file and
#     registry-scope rules and a non-phase commit; a temp repo, built under an injected decoy GIT_DIR /
#     GIT_INDEX_FILE / GIT_WORK_TREE (the CR-01 pattern), whose real commits (a) docs(33-90) touching
#     plugins/O-X/a.txt, (b) the resource index plus research/a.md, (c) the index alone, (d) fix(33-25) with only
#     modules/registry.yaml, (e) the registry under 33-24, (f) a rename out of plugins/, are extracted with the
#     same code as the real run and judged flagged / flagged / passes / passes / flagged / flagged; the history
#     scan on a paper commit kept only on a side branch, a frontmatter-issues commit before the temp PIN (passes)
#     and one after it (flagged); and isolation: the decoy index and HEAD and the real repo's HEAD are unchanged.
#   B census coverage (D-14, PD-18): the four link-request queues (29, 30, 31, 32 -LINK-REQUESTS.md, read at PIN;
#     the per-cluster link-requests-*.md inputs are not read) are parsed by this script's own id rules
#     (LR29.<plan>#<n> per bullet, one id for a repeated listing; LR<ph>.P<k>.<n> or LR<ph>.P<k>.<29 item> per
#     table row under `## Part <k>`; LR31.P4.gap-<Plugin> per clause of the corpus-gaps line). The set of LR ids in
#     the 33-MANIFEST.md `## Backlog census` table equals that set, each id once; every row (LR or not) has 8 cells
#     and Kind, Outcome and Owner plan from the PD-18 vocabularies (owners compared as strings: 33-05..33-25,
#     33-12b, /improve, next-milestone, user, none); a `dropped` row has a non-empty Evidence; with --final, no row
#     is `pending`. Controls (always run): the id parser on synthetic queues in all five id forms, a matching
#     synthetic census (passes), and one row deleted, one duplicated, an unexpected id, a bad Outcome, Kind or owner,
#     an empty dropped Evidence, a pending row under a simulated --final and a malformed row (each flagged).
#     33-02 adds review rows: the 27-32 REVIEW-DISPOSITION tables in DISPOSITIONS (read at PIN; `| Source |` or
#     `| Note |` header) give RV<ph>.<Finding> for each row whose Disposition is `open`, or `deferred` with a Source /
#     Note cell beginning `Phase 33`; and the fixed memory / drift ids in FIXED_SOURCES (SUM28.* from the 28-01..03
#     SUMMARY disagreement lists, EDGE02.anira / EDGE02.crlf from REQUIREMENTS.md EDGE-02), each of whose source
#     tokens must sit in its named section at PIN. All join the expected set. A census id in FAMILIES (LR, RV,
#     SUM28., EDGE02.) must be expected; a row of another family is not an id-set problem. Controls: the selection
#     rule on synthetic dispositions (a `deferred | Phase 29 ... Phase 33` row and a `Before ...; otherwise Phase 33`
#     row are not selected, an escaped `\|` cell and an empty open Note are), a matching census (passes), an extra
#     `deferred | Phase 33` row and an open RV30 row absent from the census, a not-selected row present in it, a
#     SUM28 and an EDGE02 row absent, an unexpected SUM28 id, a fixed-id token outside its section and an unreadable
#     source (each flagged).
#   R status required (33-16, D-09): a copy of fixtures/research/valid-reference.md with its `status:` line removed
#     (temp file), run through validate-research-frontmatter.py, exits 2 with exactly one FRONTMATTER ERROR line, and
#     that line names status. Full mode only: every research/**/*.md except README.md files has a `status:` line in
#     its frontmatter. Controls (always run): a temp validator root whose schema drops status from required makes the
#     copy pass (flagged); the same root with the real schema (passes); a status-less copy with a bad domain gives two
#     errors (flagged); the sweep on a temp tree (README.md exempt, passes) and on a doc whose only status line is in
#     its body (flagged).
#   S strict lint (33-17, D-05, PD-7): research-lint.py --strict on fixtures/research/strict-fail.md exits 2 with a
#     latency-override line and one strict failure, and on fixtures/research/stale-never.md (freshness only) exits 0
#     with its never-verified warn; each run's `Strict failures:` equals this script's own count (error / warn
#     finding lines of rules listed `strict` in --list-rules column 6), its mode line names that count and exit, and
#     it prints `Caveat-downgraded:`. A temp rules copy missing one `strict:` line exits 1 naming the rule. Full mode
#     only: every --list-rules row has a strict / report 6th column and exactly never-verified, juce-version-stale
#     and age-stale are `report`; the README Lint rules Strict column equals that column; the whole corpus exits 0.
#     Controls (always run): strict-fail.md with its override line removed (passes; and flagged when expected to
#     fail), that copy with a planted unused suppression (exits 2, passes), an error rule set `strict: false`
#     (exit 1 naming it, passes), the real rules file expected to fail the load (flagged), and temp engines with
#     EXIT_STRICT = 0 on the fixture, with freshness warns counted as strict on stale-never.md, and printing one
#     strict failure too many on the fixture (each flagged).
#   S touched set (33-18, D-07, D-08(a), PD-8): research-touched-docs.py on a temp repo whose baseline commit holds
#     research/a.md, b.md and README.md: empty at the baseline; one byte changed in b.md (uncommitted, README.md
#     edited too) gives exactly [b.md]; still [b.md] after committing; adding c.md gives [b.md, c.md]; adding Z.md
#     and sub/README.md gives [Z.md, b.md, c.md] (LC_ALL=C order, README.md never listed); two runs byte-identical;
#     b.md restored to its baseline bytes leaves the set; an unknown baseline exits 2; an empty research/ prints
#     nothing with exit 0. The gate's own CHECK 15 block (extracted from check-research-corpus.sh, run with a stub
#     lint that logs each call) passes the set to the lint once, exactly and in order, runs the strict-fail fixture
#     control once, prints its summary, and on an empty research/ reports `0 touched docs` and never calls the lint
#     with zero paths. Full mode only: the real touched set is sorted and identical on two runs, and --strict on it
#     exits 0 with identical output twice. Controls: temp helpers without the README exclusion and comparing paths
#     instead of blobs, a wrong expected set, an unknown baseline expected to succeed, the CHECK 15 block with its
#     empty-set guard removed and feeding the lint in reverse order (each flagged).
#   H strict hook (33-18, D-08(b), PD-10): .claude/hooks/research-lint-strict.py, copied with the parser, the lint,
#     its rules and the JUCE pin to a temp root and fed PostToolUse stdin JSON: an in-root strict-fail copy exits 2
#     with latency-override on stderr; an in-root copy without its override line exits 0 silently; an out-of-root
#     .md (a strict-fail copy) and research/../notes.md (resolving outside research/) each exit 0 with empty stderr
#     (26 SC4); a rules file missing one strict: line exits 2 with 'lint could not run'. Full mode only: the real
#     hook on the fixture path (outside research/) exits 0 silently and on a corpus doc exits 0. Controls: temp
#     hooks without the root guard (notes.md and the `..` path, each exit 2) and writing to stderr out of root, a
#     clean doc expected to fail, and a strict failure expected to say 'lint could not run' (each flagged).
#   C coverage audit (33-19, D-01, D-02, PD-4..PD-6, STAT-04): generate-coverage-audit.py, copied with the parser and
#     the schema to a temp root whose PLUGINS.md registry lists O-Granulator, O-Alpha, O-GranulatorInstrument and
#     O-Alpha again (an `| O-` row under another heading never counts), with research/a.md (plugins O-Alpha,
#     O-Granulator), b.md (O-GranulatorInstrument), c.md (no plugins, both O-GranulatorInstrument and O-Zeta in its
#     body), Z.md (O-Alpha), sub/README.md (O-GranulatorInstrument) and a seeded audit with the five fences whose own
#     frontmatter lists O-GranulatorInstrument: write then --check exit 0, stamp `plugins 3/3 mapped · docs 4`,
#     matrix rows in registry order with one O-Alpha row and docs in byte order (Z.md before a.md), c.md `none` in
#     doc-plugins, a no-op write byte-identical and a second root identical; a token edited inside a fence makes
#     --check exit 1; text edited outside the fences leaves it 0; a new registry row O-Zeta exits 1 naming O-Zeta;
#     b.md removed and regenerated gives stamp 2/3, an empty O-GranulatorInstrument cell and --check exit 1 naming
#     it (a.md's O-Granulator, c.md's prose, the README and the audit never cover it); no docs gives 0/3 and names
#     all three; zero registry rows, no PLUGINS.md, a duplicated and an out-of-order fence each exit 2. Full mode
#     only: --check on the real tree exits 0 and its stamp reads N/N with N = this script's own deduplicated
#     registry count. Controls: temp generators that count body mentions, match names by prefix, skip the zero-docs
#     check, drop the README exclusion or count the audit itself (each flagged), an in-fence edit expected to pass
#     and a wrong expected stamp (flagged). CHECK 16 part (33-20, D-13): full mode runs check-research-corpus.sh,
#     which must exit 0 and print 'CHECK 16: coverage audit current; plugins N/N mapped.' with N = the same
#     deduplicated registry count. Controls: a synthetic gate output at 3/3 (passes), at 2/3 and with no CHECK 16
#     summary line (each flagged).
#   E1 RT-hub pointer (33-22, EDGE-01): troubleshooting/patterns/juce8-critical-patterns.md against its PIN copy
#     (git show, diffed with git diff --no-index on temp copies): the hub filename juce8-realtime-safety-traps.md
#     is on exactly one line, whose previous non-blank line is the single **When to read:** line; 0 deletions
#     and at most 2 additions; no added line carries setLatencySamples(, getLatencySamples() const override,
#     processSamplesUp, IIR::Filter<, DryWetMixer< or findVoiceToSteal; the markdown link target exists relative to
#     the file. Full mode only for the real file. Controls (always run, synthetic head + temp root): a good insert
#     (passes); the pointer carrying each trap token, a second pointer line, a pointer under ## 1., a deleted base
#     line, three added lines and a root without the hub (each flagged).
#   E3 spike skill (33-22, EDGE-03): in the spike reference and SKILL.md under
#     .claude/skills/spike-findings-VST-development/, no line holds /Users/ or /home/<name>; every line with 8.0.4
#     also says historical; every line naming a persistent noteId map says not built. The reference names
#     modules/tuning/note-expression (module.yaml exists), the same-block, note-on and dropped-mid-note statements,
#     the juce_audio_processors_headless/utilities/ override path and scripts/check-juce-overrides.sh, and links
#     research/host-format-quirks.md#host-dorico-note-expression (anchor present) and
#     research/voice-allocation-rt-safe-stealing.md, both resolving; SKILL.md names the vendored override, the
#     provenance script and the module. Full mode only for the real files. Controls: a synthetic good pair on a temp
#     root (passes); an unmarked 8.0.4 in each file, a home path, an unmarked persistent map, the same-block line
#     removed, SKILL.md without the script, a dropped link, an empty root, a missing anchor, and the PIN version of
#     the reference read with git show (each flagged).
#
# WHAT IT DOES NOT CLAIM
#   * That a non-phase commit (another session's, or one without a (33-NN) scope) respects the bans.
#   * Content correctness of any research doc; that is the claim-check's and the lint's job.
#   * That a file was staged by the plan that names it; only what each commit's file list contains.
#
# Output: `ok <CLASS> <label>`, `FAIL <CLASS> <message>`, `SKIP <CLASS> <reason>`, `INFO ...`; every class prints at
# least one ok line when it passes. Footer `PASS (<k> skipped)` or `FAILED: <n> assertion(s) (<k> skipped)`.
# Temp files live only under tempfile.mkdtemp() and are removed at exit.
# Read-only on the tree, also under an inherited GIT_DIR / GIT_INDEX_FILE / GIT_WORK_TREE: every git call runs
# with GIT_* removed. stdlib only; no network. Exit 0 = no FAIL, 1 = a FAIL, 2 = usage error.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../.." && pwd)"
cd "$ROOT" || exit 1
exec python3 -I - "$ROOT" "$@" <<'PY'
import atexit, contextlib, hashlib, json, os, re, shlex, shutil, subprocess, sys, tempfile

root = sys.argv[1]
os.chdir(root)
args = sys.argv[2:]
PD = ".planning/phases/33-close-out-drift-guard-enforcement"
MANIFEST = PD + "/33-MANIFEST.md"

fails = 0
skips = 0


def fail(cls, msg):
    global fails
    fails += 1
    print("FAIL " + cls + " " + msg[:700])


def skip(cls, reason):
    global skips
    skips += 1
    print("SKIP " + cls + " " + reason)


def ok(cls, label):
    print("ok " + cls + " " + label)


def check(cls, label, probs):
    """A real-tree assertion: no problems -> ok, else one FAIL carrying the problems."""
    if probs:
        fail(cls, label + "  " + "; ".join(probs))
    else:
        ok(cls, label)


def expect(cls, label, probs, substr):
    """A control: substr None -> the case must pass; else some problem must contain substr."""
    if substr is None:
        if probs:
            fail(cls, "control " + label + ": expected no problem, got " + "; ".join(probs))
        else:
            ok(cls, "control " + label + " (passes)")
    elif any(substr in q for q in probs):
        ok(cls, "control " + label + " (flagged)")
    else:
        fail(cls, "control " + label + ": expected a problem containing " + repr(substr) + ", got " + repr(probs)[:300])


def usage(msg):
    print("usage: test-phase33-close-out.sh [--controls-only | --final]  (" + msg + ")", file=sys.stderr)
    sys.exit(2)


def read(p):
    with open(p, encoding="utf-8") as f:
        return f.read()


def clean_git_env():
    """The environment minus every GIT_* variable, read afresh on each call (CR-01)."""
    return {k: v for k, v in os.environ.items() if not k.startswith("GIT_")}


def git(*a):
    return subprocess.run(["git"] + list(a), capture_output=True, text=True, env=clean_git_env())


def git_in(repo, *a):
    return subprocess.run(["git", "-C", repo] + list(a), capture_output=True, text=True, env=clean_git_env())


def footer():
    print(("PASS (%d skipped)" % skips) if fails == 0 else ("FAILED: %d assertion(s) (%d skipped)" % (fails, skips)))
    sys.exit(1 if fails else 0)


# ---------------------------------------------------------------- flags
controls_only = False
final = False
for a in args:
    if a == "--controls-only":
        controls_only = True
    elif a == "--final":
        final = True
    else:
        usage("unknown argument " + repr(a))
if controls_only and final:
    usage("--controls-only and --final are exclusive")

tmpd = tempfile.mkdtemp()
atexit.register(shutil.rmtree, tmpd, True)
REAL_HEAD_BEFORE = git("rev-parse", "HEAD").stdout.strip()

# ---------------------------------------------------------------- PIN
PIN_RE = re.compile(r"^PIN: `([0-9a-f]{12})`$", re.M)


def read_pin(text):
    m = PIN_RE.search(text or "")
    return m.group(1) if m else None


try:
    MAN = read(MANIFEST)
except OSError:
    MAN = ""
PIN = read_pin(MAN)
if PIN is None:
    fail("K", MANIFEST + " has no `PIN: <12 hex>` line")
else:
    ok("K", "PIN " + PIN + " read from the manifest")
expect("K", "PIN line with 11 hex rejected", ["no pin"] if read_pin("PIN: `762c74d4037`") is None else [], "no pin")
expect("K", "PIN line with upper-case hex rejected", ["no pin"] if read_pin("PIN: `762C74D40376`") is None else [],
       "no pin")


# ---------------------------------------------------------------- class K: commit scope
PHASE_SUBJ_RE = re.compile(r"^[a-z]+\((33-[0-9]+[a-z]?)\):")
BAN_PREFIXES = ("plugins/", ".github/", ".claude/agent-memory/")
BAN_EXACT = {".claude/compaction-snapshot.md", ".planning/state.json", ".claude/frontmatter-issues.txt", "CLAUDE.md"}
BAN_SUFFIXES = ("nielsen-dafx26.txt", "gate-report.json")
SOLO = {".claude/resource-index.json": None, "modules/registry.yaml": "33-25"}
PAPER_SCAN = ["log", "--all", "--format=%H", "--", "*nielsen-dafx26.txt"]


def commit_files(repo, sha):
    """Files a commit touches; --no-renames lists both sides of a rename."""
    out = git_in(repo, "show", "--name-only", "--no-renames", "--format=", sha).stdout
    return [f for f in out.splitlines() if f]


def phase_commits(repo, pin):
    """(git log returncode, stderr, [(sha, subject, [files])]) for every phase-scoped commit in pin..HEAD."""
    r = git_in(repo, "log", "--format=%H%x09%s", pin + "..HEAD")
    out = []
    if r.returncode == 0:
        for line in r.stdout.splitlines():
            sha, _, subj = line.partition("\t")
            if PHASE_SUBJ_RE.match(subj):
                out.append((sha, subj, commit_files(repo, sha)))
    return r.returncode, r.stderr.strip(), out


def k_scope(commits):
    """commits: [(sha, subject, [files])]; only subjects matching PHASE_SUBJ_RE are judged."""
    p = []
    for sha, subj, files in commits:
        m = PHASE_SUBJ_RE.match(subj)
        if not m:
            continue
        scope = m.group(1)
        tag = sha[:10] + " " + subj
        for f in files:
            if f.startswith(BAN_PREFIXES):
                p.append(tag + ": touches " + f)
            elif f in BAN_EXACT:
                p.append(tag + ": touches " + f)
            elif f.endswith(BAN_SUFFIXES):
                p.append(tag + ": touches " + f)
        for solo, need_scope in SOLO.items():
            if solo in files:
                if len(files) != 1:
                    p.append(tag + ": " + solo + " must be the sole file of its commit")
                if need_scope and scope != need_scope:
                    p.append(tag + ": " + solo + " only under scope " + need_scope)
    return p


def history_scan(repo, pin):
    """The paper in any commit of any ref; frontmatter-issues.txt in any commit not reachable from pin."""
    p = []
    r1 = git_in(repo, *PAPER_SCAN)
    if r1.returncode != 0:
        p.append("paper history scan failed: " + r1.stderr.strip())
    elif r1.stdout.strip():
        p.append("paper committed in " + " ".join(s[:10] for s in r1.stdout.split()))
    r2 = git_in(repo, "log", "--all", "--format=%H", "^" + pin, "--", ".claude/frontmatter-issues.txt")
    if r2.returncode != 0:
        p.append("frontmatter-issues history scan failed: " + r2.stderr.strip())
    elif r2.stdout.strip():
        p.append("frontmatter-issues.txt committed since PIN in " + " ".join(s[:10] for s in r2.stdout.split()))
    return p


def k_log(rc, err, pin_is_ancestor):
    p = []
    if rc != 0:
        p.append("git log PIN..HEAD failed: " + err)
    if not pin_is_ancestor:
        p.append("PIN is not an ancestor of HEAD")
    return p


if not controls_only and PIN:
    anc = git("merge-base", "--is-ancestor", PIN, "HEAD").returncode == 0
    rc, err, commits = phase_commits(".", PIN)
    print("INFO K %d phase commit(s) in %s..HEAD" % (len(commits), PIN))
    check("K", "git log PIN..HEAD and PIN ancestry", k_log(rc, err, anc))
    check("K", "commit scope of every (33-NN) commit", k_scope(commits))
    check("K", "history scan (paper never committed; frontmatter-issues.txt not since PIN)", history_scan(".", PIN))
elif controls_only:
    print("INFO --controls-only: no real git log scan")

# K synthetic controls: every ban entry, the lettered scope, the sole-file and registry-scope rules.
SHA = "c" * 40
# Spelled out, not derived from the ban tuples, so dropping a ban entry leaves its control live.
K_BANNED_PATHS = ["plugins/O-X/x.txt", ".github/workflows/x.yml", ".claude/agent-memory/x.md",
                  ".claude/compaction-snapshot.md", ".planning/state.json", ".claude/frontmatter-issues.txt",
                  "CLAUDE.md", "notes/nielsen-dafx26.txt", "notes/gate-report.json"]
for bp in K_BANNED_PATHS:
    expect("K", "docs(33-05) touching " + bp, k_scope([(SHA, "docs(33-05): x", [bp])]), "touches " + bp)
expect("K", "nested CLAUDE.md is not the root file", k_scope([(SHA, "docs(33-05): x", ["research/CLAUDE.md"])]), None)
expect("K", "lettered scope docs(33-12b) touching plugins/", k_scope([(SHA, "docs(33-12b): x", ["plugins/O-X/a"])]),
       "touches plugins/")
expect("K", "non-phase commit docs(32-01) touching plugins/", k_scope([(SHA, "docs(32-01): x", ["plugins/O-X/a"])]),
       None)
expect("K", "research doc alone", k_scope([(SHA, "docs(33-06): x", ["research/a.md"])]), None)
expect("K", "resource index alone", k_scope([(SHA, "chore(33-13): x", [".claude/resource-index.json"])]), None)
expect("K", "resource index plus a doc", k_scope([(SHA, "chore(33-13): x", [".claude/resource-index.json",
                                                                             "research/a.md"])]), "sole file")
expect("K", "registry alone under 33-25", k_scope([(SHA, "fix(33-25): x", ["modules/registry.yaml"])]), None)
expect("K", "registry alone under 33-24", k_scope([(SHA, "fix(33-24): x", ["modules/registry.yaml"])]),
       "only under scope 33-25")
expect("K", "registry plus a doc under 33-25", k_scope([(SHA, "fix(33-25): x", ["modules/registry.yaml",
                                                                                 "research/a.md"])]), "sole file")
expect("K", "git log failure reported", k_log(128, "fatal: bad revision", True), "git log PIN..HEAD failed")
expect("K", "PIN off the HEAD line reported", k_log(0, "", False), "not an ancestor")


# ---------------------------------------------------------------- temp repos (CR-01 isolation)
def git_tmp(repo, *a):
    env = clean_git_env()
    env["GIT_CONFIG_NOSYSTEM"] = "1"
    env["GIT_CONFIG_GLOBAL"] = os.devnull
    return subprocess.run(["git", "-C", repo, "-c", "user.name=phase33-test", "-c",
                           "user.email=phase33-test@example.invalid", "-c", "commit.gpgsign=false", "-c",
                           "core.hooksPath=" + os.devnull, "-c", "init.defaultBranch=main"] + list(a),
                          capture_output=True, text=True, env=env)


def index_snapshot(path):
    try:
        with open(path, "rb") as f:
            return hashlib.sha256(f.read()).hexdigest()
    except FileNotFoundError:
        return "absent"


@contextlib.contextmanager
def injected_env(values):
    prev = {k: os.environ.get(k) for k in values}
    try:
        os.environ.update(values)
        yield
    finally:
        for k, v in prev.items():
            if v is None:
                os.environ.pop(k, None)
            else:
                os.environ[k] = v


def write_file(repo, rel, text):
    path = os.path.join(repo, rel)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8") as f:
        f.write(text)


steps = []


def tcommit(repo, subject, files):
    for rel in files:
        write_file(repo, rel, subject + " " + rel + "\n")
    steps.append(git_tmp(repo, "add", "--", *files))
    steps.append(git_tmp(repo, "commit", "-q", "-m", subject))
    return git_tmp(repo, "rev-parse", "HEAD").stdout.strip()


decoy = os.path.join(tmpd, "env-decoy")
os.makedirs(decoy)
write_file(decoy, "seed.txt", "seed\n")
dsteps = [git_tmp(decoy, "init", "-q"), git_tmp(decoy, "add", "seed.txt"), git_tmp(decoy, "commit", "-q", "-m", "seed")]
decoy_index = os.path.join(decoy, ".git", "index")
dindex_before = index_snapshot(decoy_index)
dhead_before = git_tmp(decoy, "rev-parse", "HEAD").stdout.strip()

trepo = os.path.join(tmpd, "k-repo")
os.makedirs(trepo)
TEMP_CASES = [  # (label, subject, files, expected substring or None)
    ("(a) docs(33-90) touching plugins/O-X/a.txt", "docs(33-90): x", ["plugins/O-X/a.txt"], "touches plugins/O-X/a.txt"),
    ("(b) resource index plus research/a.md", "docs(33-90): y", [".claude/resource-index.json", "research/a.md"],
     "sole file"),
    ("(c) resource index alone", "chore(33-90): idx", [".claude/resource-index.json"], None),
    ("(d) fix(33-25) with only modules/registry.yaml", "fix(33-25): z", ["modules/registry.yaml"], None),
    ("(e) modules/registry.yaml under 33-24", "fix(33-24): z", ["modules/registry.yaml"], "only under scope 33-25"),
]
case_shas = {}
tpin = ""
hist_paper, hist_fm = [], []
with injected_env({"GIT_DIR": os.path.join(decoy, ".git"), "GIT_INDEX_FILE": decoy_index, "GIT_WORK_TREE": decoy}):
    steps.append(git_tmp(trepo, "init", "-q"))
    tcommit(trepo, "chore: seed", ["README.md", "plugins/O-X/r.txt", ".claude/frontmatter-issues.txt"])
    steps.append(git_tmp(trepo, "rm", "-q", "--", ".claude/frontmatter-issues.txt"))
    steps.append(git_tmp(trepo, "commit", "-q", "-m", "chore: drop frontmatter issues before the pin"))
    tpin = git_tmp(trepo, "rev-parse", "HEAD").stdout.strip()
    hist_fm_before = history_scan(trepo, tpin)
    for label, subj, files, _ in TEMP_CASES:
        case_shas[label] = tcommit(trepo, subj, files)
    os.makedirs(os.path.join(trepo, "research"), exist_ok=True)
    steps.append(git_tmp(trepo, "mv", "plugins/O-X/r.txt", "research/r.md"))
    steps.append(git_tmp(trepo, "commit", "-q", "-m", "docs(33-91): move"))
    case_shas["(f) rename out of plugins/"] = git_tmp(trepo, "rev-parse", "HEAD").stdout.strip()
    rc_t, err_t, t_commits = phase_commits(trepo, tpin)
    hist_clean = history_scan(trepo, tpin)
    # side branches, scanned from main: HEAD never reaches either commit, so only `--all` finds them
    steps.append(git_tmp(trepo, "checkout", "-q", "-b", "side"))
    tcommit(trepo, "chore: paper", ["plugins/O-X/deep/nielsen-dafx26.txt"])
    steps.append(git_tmp(trepo, "checkout", "-q", "main"))
    hist_paper = history_scan(trepo, tpin)
    steps.append(git_tmp(trepo, "branch", "-q", "-D", "side"))
    steps.append(git_tmp(trepo, "checkout", "-q", "-b", "fm"))
    tcommit(trepo, "chore: fm", [".claude/frontmatter-issues.txt"])
    steps.append(git_tmp(trepo, "checkout", "-q", "main"))
    hist_fm = history_scan(trepo, tpin)
    gd = git_tmp(trepo, "rev-parse", "--git-dir")
    gd_out = gd.stdout.strip() if gd.returncode == 0 else ""

bad_steps = [s for s in dsteps + steps if s.returncode]
if bad_steps or not tpin or not dhead_before:
    fail("K", "temp repo setup failed: " + "; ".join(s.stderr.strip() for s in bad_steps)[:300])
else:
    by_sha = {c[0]: c for c in t_commits}
    check("K", "temp repo git log PIN..HEAD", k_log(rc_t, err_t, True))
    for label, subj, files, want in TEMP_CASES + [("(f) rename out of plugins/", "docs(33-91): move", [],
                                                   "touches plugins/O-X/r.txt")]:
        c = by_sha.get(case_shas.get(label, ""))
        if c is None:
            fail("K", "control " + label + ": commit not extracted from the temp repo")
            continue
        expect("K", "temp repo " + label, k_scope([c]), want)
    expect("K", "temp repo history scan before the side branch", hist_clean, None)
    expect("K", "temp repo frontmatter-issues committed only before the PIN", hist_fm_before, None)
    expect("K", "temp repo paper kept only on a side branch", hist_paper, "paper committed")
    expect("K", "temp repo frontmatter-issues committed after the PIN", hist_fm, "frontmatter-issues.txt committed")


def isolation_problems(index_now, index_before, head_now, head_before, real_now, real_before, gitdir, expected):
    p = []
    if index_now != index_before:
        p.append("decoy index changed")
    if head_now != head_before:
        p.append("decoy HEAD changed")
    if real_now != real_before:
        p.append("real repo HEAD changed")
    if not gitdir or gitdir != expected or not gitdir.startswith(os.path.realpath(tmpd) + os.sep):
        p.append("temp repo git dir not under the temp dir: " + gitdir)
    return p


tgitdir = os.path.realpath(os.path.join(trepo, gd_out)) if gd_out else ""
check("K", "temp repo isolated from inherited GIT_DIR, GIT_INDEX_FILE and GIT_WORK_TREE (CR-01)",
      isolation_problems(index_snapshot(decoy_index), dindex_before, git_tmp(decoy, "rev-parse", "HEAD").stdout.strip(),
                         dhead_before, git("rev-parse", "HEAD").stdout.strip(), REAL_HEAD_BEFORE, tgitdir,
                         os.path.realpath(os.path.join(trepo, ".git"))))
ISO = ("absent", "absent", "a" * 40, "a" * 40, "r" * 40, "r" * 40, tgitdir, tgitdir)
expect("K", "isolation detector: decoy index changed", isolation_problems("x", *ISO[1:]), "decoy index changed")
expect("K", "isolation detector: decoy HEAD moved", isolation_problems(ISO[0], ISO[1], "b" * 40, *ISO[3:]),
       "decoy HEAD changed")
expect("K", "isolation detector: real HEAD moved", isolation_problems(*ISO[:4], "s" * 40, *ISO[5:]),
       "real repo HEAD changed")
expect("K", "isolation detector: git dir outside the temp dir",
       isolation_problems(*ISO[:6], os.path.realpath(root) + "/.git", tgitdir), "not under the temp dir")


# ---------------------------------------------------------------- class B: census coverage (D-14, PD-18)
QUEUES = {"29": ".planning/phases/29-correction-pass-by-cluster/29-LINK-REQUESTS.md",
          "30": ".planning/phases/30-promoted-plugin-research/30-LINK-REQUESTS.md",
          "31": ".planning/phases/31-dsp-technique-gap-docs/31-LINK-REQUESTS.md",
          "32": ".planning/phases/32-infrastructure-docs/32-LINK-REQUESTS.md"}
KINDS = {"link", "contradiction", "title-fix", "readme-row", "review-fix", "lint", "tooling", "memory", "claude-md",
         "drift", "defect"}
OUTCOMES = {"pending", "applied", "already-present", "dropped", "fixed", "carried", "noted", "user"}
OWNERS = {"33-%02d" % n for n in range(5, 26)} | {"33-12b", "/improve", "next-milestone", "user", "none"}
CENSUS_COLS = ["Row", "Source", "Kind", "Target file", "Detail", "Owner plan", "Outcome", "Evidence"]
# Review dispositions (33-02, D-15 / PD-17): RV<ph>.<Finding> per selected row, read at PIN.
DISPOSITIONS = {"27": ".planning/phases/27-corpus-contract-lint-baseline/27-REVIEW-DISPOSITION.md",
                "28": ".planning/phases/28-hub-docs/28-REVIEW-DISPOSITION.md",
                "29": ".planning/phases/29-correction-pass-by-cluster/29-REVIEW-DISPOSITION.md",
                "30": ".planning/phases/30-promoted-plugin-research/30-REVIEW-DISPOSITION.md",
                "31": ".planning/phases/31-dsp-technique-gap-docs/31-REVIEW-DISPOSITION.md",
                "32": ".planning/phases/32-infrastructure-docs/32-REVIEW-DISPOSITION.md"}
# Memory and drift rows (33-02, D-16 / EDGE-02): a fixed id list; each id's source file must hold its token, at PIN,
# inside the named section (None = anywhere in the file).
S28 = ".planning/phases/28-hub-docs/28-0%d-SUMMARY.md"
MEM1, MEM3 = "## Source vs memory disagreements", "## Memory vs source disagreements"
FIXED_SOURCES = {
    "SUM28.01#1": (S28 % 1, MEM1, "1. **`critical_smoothedvalue_reset_does_not_clear_a_nan`"),
    "SUM28.02#agpl": (S28 % 2, "## Leads overturned by source", "memory `project_juce_agplv3_election_pwyw`"),
    "SUM28.03#1": (S28 % 3, MEM3, "1. **Variant shadowing triple.** Memory `critical_dev_release_variant_shadowing`"),
    "SUM28.03#2": (S28 % 3, MEM3, "2. **Keyswitch Layer 2 default.** Memory `critical_dorico_keyswitch_routing`"),
    "SUM28.03#3": (S28 % 3, MEM3, "3. **Deferral examples.** Memory "
                                  "`critical_vst3_nested_param_write_in_listener_never_reaches_host`"),
    "SUM28.03#4": (S28 % 3, MEM3, "4. **Install sequence.**"),
    "SUM28.03#5": (S28 % 3, MEM3, "5. **O-Comp Logic I/O cache fix version.**"),
    "EDGE02.anira": (".planning/REQUIREMENTS.md", None, "**EDGE-02**: Memory files corrected: `critical_anira_dylib_distribution`"),
    "EDGE02.crlf": (".planning/REQUIREMENTS.md", None, "`pattern_bulk_edit_crlf_universal_newline` (CRLF file count)"),
}
FIXED_IDS = tuple(FIXED_SOURCES)
# Id families whose census rows must each be expected; a row of another family is not an id-set problem.
FAMILIES = ("LR", "RV", "SUM28.", "EDGE02.")


def queue_ids(phase, text):
    """Row ids a queue file defines. 29: one id per `- **29-NN #n**` bullet (a repeat listing is the same id).
    30-32: one id per table row under `## Part <k>` whose first cell is a number or a 29 item; 31 adds one
    `gap-<Plugin>` id per `;` clause of the `Corpus gaps noted` line."""
    ids = []
    if phase == "29":
        for m in re.finditer(r"^- \*\*(29-\d+) #(\d+)\*\*", text, re.M):
            ids.append("LR29.%s#%s" % (m.group(1), m.group(2)))
        return ids
    part = None
    for line in text.splitlines():
        h = re.match(r"^## Part (\d+)\b", line)
        if h:
            part = h.group(1)
            continue
        if line.startswith("## "):
            part = None
            continue
        if part and line.startswith("|"):
            first = line.strip().strip("|").split("|")[0].strip()
            if re.fullmatch(r"\d+", first):
                ids.append("LR%s.P%s.%s" % (phase, part, first))
            else:
                m = re.match(r"(29-\d+) #(\d+)\b", first)
                if m:
                    ids.append("LR%s.P%s.%s#%s" % (phase, part, m.group(1), m.group(2)))
        if phase == "31" and part == "4" and line.startswith("Corpus gaps noted"):
            for clause in line.split(":", 1)[1].split(";"):
                m = re.search(r"\b(O-[A-Za-z]+)", clause)
                if m:
                    ids.append("LR31.P4.gap-" + m.group(1))
    return ids


def disposition_ids(phase, text):
    """RV<ph>.<Finding> for each row of a `| Finding | Severity | Disposition | Source |` (or `| Note |`) table whose
    Disposition is `open`, or `deferred` with a Source / Note cell that begins `Phase 33` (a deferral that names
    another phase first, e.g. `Phase 29. ... or at Phase 33`, is not Phase 33's). Cells split on unescaped `|`."""
    ids = []
    in_table = False
    for line in text.splitlines():
        if not line.startswith("|"):
            in_table = False
            continue
        c = [x.strip() for x in re.split(r"(?<!\\)\|", line.strip().strip("|"))]
        if c[:3] == ["Finding", "Severity", "Disposition"]:
            in_table = True
            continue
        if not in_table or len(c) < 4 or all(re.fullmatch(r":?-+:?", x) for x in c):
            continue
        disp, note = c[2], c[3]
        if disp == "open" or (disp == "deferred" and re.match(r"Phase 33\b", note)):
            ids.append("RV%s.%s" % (phase, c[0]))
    return ids


def with_fixed(ids):
    """The expected id list plus the fixed memory / drift ids."""
    return list(ids) + list(FIXED_IDS)


def fixed_source_problems(texts):
    """texts: path -> file text at PIN (None when unreadable). Each fixed id's token must sit in its section."""
    p = []
    for rid, (path, heading, token) in FIXED_SOURCES.items():
        t = texts.get(path)
        if t is None:
            p.append(rid + ": source " + path + " unreadable at PIN")
            continue
        if heading is not None:
            if "\n" + heading not in t:
                p.append(rid + ": source section absent " + heading)
                continue
            t = re.split(r"\n## ", t.split("\n" + heading, 1)[1], maxsplit=1)[0]
        if token not in t:
            p.append(rid + ": source token absent in " + path)
    return p


def census_rows(manifest_text):
    """(rows, problems): the 8-cell rows of the `## Backlog census` table, header and separator excluded."""
    p, rows = [], []
    if "\n## Backlog census" not in manifest_text:
        return rows, ["no `## Backlog census` section"]
    sec = manifest_text.split("\n## Backlog census", 1)[1]
    sec = re.split(r"\n## ", sec, maxsplit=1)[0]
    header_seen = False
    for line in sec.splitlines():
        if not line.startswith("|"):
            continue
        c = [x.strip() for x in line.strip().strip("|").split("|")]
        if c == CENSUS_COLS:
            header_seen = True
            continue
        if all(re.fullmatch(r":?-+:?", x) for x in c):
            continue
        if len(c) != len(CENSUS_COLS):
            p.append("malformed census row (%d cells): %s" % (len(c), line[:80]))
            continue
        rows.append(c)
    if not header_seen:
        p.append("census header is not | " + " | ".join(CENSUS_COLS) + " |")
    return rows, p


def b_census(expected, rows, final_mode):
    p = []
    exp = set(expected)
    got = [r[0] for r in rows]
    seen = set()
    for rid in got:
        if rid in seen:
            p.append("duplicate id " + rid)
        seen.add(rid)
    for rid in sorted(exp - seen):
        p.append("id expected but absent " + rid)
    for rid in sorted(x for x in seen - exp if x.startswith(FAMILIES)):
        p.append("id present but not expected " + rid)
    for r in rows:
        rid, kind, owner, outcome, evidence = r[0], r[2], r[5], r[6], r[7]
        if kind not in KINDS:
            p.append(rid + ": Kind not in PD-18: " + kind)
        if outcome not in OUTCOMES:
            p.append(rid + ": Outcome not in PD-18: " + outcome)
        if owner not in OWNERS:
            p.append(rid + ": Owner plan not in PD-18: " + owner)
        if outcome == "dropped" and evidence in ("", "-"):
            p.append(rid + ": dropped with an empty Evidence")
        if final_mode and outcome == "pending":
            p.append(rid + ": Outcome pending under --final")
    return p


if not controls_only and PIN:
    expected_ids, qprobs = [], []
    for ph, path in QUEUES.items():
        r = git("show", PIN + ":" + path)
        if r.returncode != 0:
            qprobs.append("queue " + path + " unreadable at PIN")
            continue
        ids = queue_ids(ph, r.stdout)
        if not ids:
            qprobs.append("queue " + path + " parsed to 0 ids")
        print("INFO B %s: %d row id(s) (%d unique)" % (os.path.basename(path), len(ids), len(set(ids))))
        expected_ids += ids
    check("B", "the four queues parse at PIN", qprobs)
    n_lr = len(set(expected_ids))
    dprobs = []
    for ph, path in DISPOSITIONS.items():
        r = git("show", PIN + ":" + path)
        if r.returncode != 0:
            dprobs.append("disposition " + path + " unreadable at PIN")
            continue
        ids = disposition_ids(ph, r.stdout)
        if not ids:
            dprobs.append("disposition " + path + " parsed to 0 ids")
        print("INFO B %s: %d selected row(s)" % (os.path.basename(path), len(ids)))
        expected_ids += ids
    check("B", "the review dispositions parse at PIN", dprobs)
    ftexts = {}
    for path in sorted({v[0] for v in FIXED_SOURCES.values()}):
        r = git("show", PIN + ":" + path)
        ftexts[path] = r.stdout if r.returncode == 0 else None
    check("B", "the %d memory / drift ids have their source token at PIN" % len(FIXED_IDS),
          fixed_source_problems(ftexts))
    expected_ids = with_fixed(expected_ids)
    rows, cprobs = census_rows(MAN)
    print("INFO B census: %d row(s), %d expected LR id(s), %d expected other id(s)"
          % (len(rows), n_lr, len(set(expected_ids)) - n_lr))
    check("B", "census table shape", cprobs)
    check("B", "census coverage and vocabularies" + (" (--final: no pending)" if final else ""),
          b_census(expected_ids, rows, final))

# B controls: synthetic queues in each id form, and a census built to match them.
SYN_Q = {
    "29": "- **29-11 #1** (cluster 2d): a\n- **29-12 #3** (cluster 2e): b\n\n### other\n\n- **29-11 #1** (cluster 2d): a\n",
    "30": "## Part 1: x\n\n| # | From |\n|---|---|\n| 1 | a |\n| 2 | b |\n\n## Part 2: y\n\n| Phase 29 item | From |\n"
          "|---|---|\n| 29-22 #6 | c |\n",
    "31": "## Part 4: Earlier requests\n\n| Item | From |\n|---|---|\n| 29-12 #3 (double-reed) | a |\n\n"
          "Corpus gaps noted by the doc plans (none): O-Lyrica's waveguide has no doc; O-simpleDrumMachine is future.\n",
    "32": "## Part 5: Open defects\n\n| # | Plugin |\n|---|---|\n| 1 | O-Bells |\n\n## Notes\n\n| 9 | not a row |\n",
}
SYN_IDS = []
for ph in ("29", "30", "31", "32"):
    SYN_IDS += queue_ids(ph, SYN_Q[ph])
WANT_IDS = ["LR29.29-11#1", "LR29.29-12#3", "LR29.29-11#1", "LR30.P1.1", "LR30.P1.2", "LR30.P2.29-22#6",
            "LR31.P4.29-12#3", "LR31.P4.gap-O-Lyrica", "LR31.P4.gap-O-simpleDrumMachine", "LR32.P5.1"]
expect("B", "queue id parser on all five id forms", [] if SYN_IDS == WANT_IDS else ["parsed " + repr(SYN_IDS)], None)


def syn_row(rid, kind="link", owner="33-06", outcome="pending", evidence="target ok · present 0"):
    return "| %s | `research/a.md` | %s | `research/b.md` | d | %s | %s | %s |" % (rid, kind, owner, outcome, evidence)


SYN_HEAD = "# M\n\n## Backlog census\n\n| " + " | ".join(CENSUS_COLS) + " |\n|" + "---|" * 8 + "\n"
SYN_ROWS = [syn_row(i) for i in dict.fromkeys(SYN_IDS)]
SYN_ROWS[1] = syn_row("LR29.29-12#3", owner="none", outcome="dropped", evidence="target never created")
SYN_ROWS[2] = syn_row("LR30.P1.1", owner="33-12b", outcome="already-present")


def syn_census(rows, final_mode=False, extra=""):
    rs, cp = census_rows(SYN_HEAD + "\n".join(rows) + "\n" + extra)
    return cp + b_census(SYN_IDS, rs, final_mode)


expect("B", "synthetic census matching the queues", syn_census(SYN_ROWS), None)
expect("B", "census with a later section after the table", syn_census(SYN_ROWS, extra="\n## Next\n\n| x | y |\n"), None)
expect("B", "one row deleted", syn_census(SYN_ROWS[:3] + SYN_ROWS[4:]), "id expected but absent LR30.P1.2")
expect("B", "one row duplicated", syn_census(SYN_ROWS + [SYN_ROWS[0]]), "duplicate id LR29.29-11#1")
expect("B", "an unexpected LR id", syn_census(SYN_ROWS + [syn_row("LR32.P5.2")]), "id present but not expected LR32.P5.2")
expect("B", "a row outside the id families is not an id-set problem",
       syn_census(SYN_ROWS + [syn_row("XX33.a", kind="review-fix")]), None)
expect("B", "a bad Outcome", syn_census(SYN_ROWS[:4] + [syn_row("LR30.P2.29-22#6", outcome="done")] + SYN_ROWS[5:]),
       "Outcome not in PD-18: done")
expect("B", "a bad Kind", syn_census(SYN_ROWS[:4] + [syn_row("LR30.P2.29-22#6", kind="fix")] + SYN_ROWS[5:]),
       "Kind not in PD-18: fix")
expect("B", "an owner outside the plan range", syn_census(SYN_ROWS[:4] + [syn_row("LR30.P2.29-22#6", owner="33-04")]
                                                          + SYN_ROWS[5:]), "Owner plan not in PD-18: 33-04")
expect("B", "an owner as an integer string", syn_census(SYN_ROWS[:4] + [syn_row("LR30.P2.29-22#6", owner="33-6")]
                                                        + SYN_ROWS[5:]), "Owner plan not in PD-18: 33-6")
expect("B", "a dropped row with an empty Evidence",
       syn_census(SYN_ROWS[:1] + [syn_row("LR29.29-12#3", owner="none", outcome="dropped", evidence="")] + SYN_ROWS[2:]),
       "dropped with an empty Evidence")
expect("B", "pending rows pass without --final", syn_census(SYN_ROWS), None)
expect("B", "a pending row under a simulated --final", syn_census(SYN_ROWS, final_mode=True),
       "Outcome pending under --final")
expect("B", "a malformed (7-cell) row", syn_census(SYN_ROWS + ["| LR99.x | a | link | b | d | none | noted |"]),
       "malformed census row")
expect("B", "a missing census section", census_rows("# M\n\nno census\n")[1], "no `## Backlog census` section")

# B controls (33-02): disposition selection and disposition-to-census coverage.
SYN_D = ("# D\n\n| Finding | Severity | Disposition | Source |\n|---------|----------|-------------|--------|\n"
         "| WR-01 | warning | deferred | Phase 33 close-out (29 D-37) |\n| WR-02 | warning | fixed | 27-08: abc |\n"
         "| WR-03 | warning | deferred | Before any pin bump; otherwise Phase 33 close-out |\n"
         "| IN-01 | info | deferred | Phase 29. or narrow it at Phase 33 |\n"
         "| IN-02 | info | deferred | Phase 33 (before strict) a \\| b |\n| IN-03 | info | open | - |\n\n"
         "Dispositions: `open`, `fixed`, `skipped`, `deferred`.\n\n| WR-09 | warning | open | not the table |\n")
SYN_D_IDS = disposition_ids("27", SYN_D)
expect("B", "disposition selection (open, or deferred beginning Phase 33)",
       [] if SYN_D_IDS == ["RV27.WR-01", "RV27.IN-02", "RV27.IN-03"] else ["parsed " + repr(SYN_D_IDS)], None)
SYN_D_ROWS = [syn_row(i, kind="review-fix", owner="33-15") for i in SYN_D_IDS]


def syn_census_d(dtext, rows):
    rs, cp = census_rows(SYN_HEAD + "\n".join(SYN_ROWS + rows) + "\n")
    return cp + b_census(SYN_IDS + disposition_ids("27", dtext), rs, False)


expect("B", "synthetic census matching the queues and the disposition", syn_census_d(SYN_D, SYN_D_ROWS), None)
expect("B", "an extra deferred Phase 33 row absent from the census",
       syn_census_d(SYN_D.replace("| IN-03 |", "| WR-10 | warning | deferred | Phase 33 close-out |\n| IN-03 |"),
                    SYN_D_ROWS), "id expected but absent RV27.WR-10")
expect("B", "a deferred Phase 29 row is not expected",
       syn_census_d(SYN_D, SYN_D_ROWS + [syn_row("RV27.IN-01", kind="review-fix", owner="33-15")]),
       "id present but not expected RV27.IN-01")
# The 30 file's `| Note |` header and an open row with an empty note (28-32 kinds).
SYN_D30 = ("| Finding | Severity | Disposition | Note |\n|---|---|---|---|\n| CR-01 | critical | open | paper |\n"
           "| WR-01 | warning | open |  |\n| WR-02 | warning | fixed | 30-09 |\n")
expect("B", "disposition with a Note column and empty open notes",
       [] if disposition_ids("30", SYN_D30) == ["RV30.CR-01", "RV30.WR-01"]
       else ["parsed " + repr(disposition_ids("30", SYN_D30))], None)
expect("B", "an open RV30 row absent from the census",
       b_census(disposition_ids("30", SYN_D30), census_rows(SYN_HEAD + syn_row("RV30.WR-01", kind="review-fix",
                owner="next-milestone", outcome="carried") + "\n")[0], False), "id expected but absent RV30.CR-01")

# Memory / drift ids (SUM28, EDGE02): expected through with_fixed, sources checked by token.
SYN_FIX = [syn_row(i, kind="memory", owner="33-23") for i in FIXED_IDS]


def syn_census_f(rows):
    rs, cp = census_rows(SYN_HEAD + "\n".join(SYN_ROWS + rows) + "\n")
    return cp + b_census(with_fixed(SYN_IDS), rs, False)


expect("B", "synthetic census with every memory / drift id", syn_census_f(SYN_FIX), None)
expect("B", "a SUM28 row absent from the census", syn_census_f([r for r in SYN_FIX if "SUM28.03#5 " not in r]),
       "id expected but absent SUM28.03#5")
expect("B", "an EDGE02 row absent from the census", syn_census_f([r for r in SYN_FIX if "EDGE02.crlf " not in r]),
       "id expected but absent EDGE02.crlf")
expect("B", "an unexpected SUM28 id", syn_census_f(SYN_FIX + [syn_row("SUM28.03#9", kind="memory", owner="33-23")]),
       "id present but not expected SUM28.03#9")
_secs = {}
for _rid, (_path, _heading, _token) in FIXED_SOURCES.items():
    _secs.setdefault(_path, {}).setdefault(_heading, []).append(_token)
SYN_FT = {_p: "# S\n" + "".join(("\n" + (_h or "Body") + "\n") + "\n".join(_t) + "\n" for _h, _t in _s.items())
          for _p, _s in _secs.items()}
expect("B", "fixed-id sources holding every token", fixed_source_problems(SYN_FT), None)
expect("B", "a fixed-id token outside its section",
       fixed_source_problems(dict(SYN_FT, **{S28 % 3: SYN_FT[S28 % 3].replace("5. **O-Comp", "## Other\n5. **O-Comp")})),
       "SUM28.03#5: source token absent")
expect("B", "a fixed-id source unreadable at PIN", fixed_source_problems(dict(SYN_FT, **{S28 % 1: None})),
       "SUM28.01#1: source " + S28 % 1 + " unreadable at PIN")

# ---------------------------------------------------------------- class R: status required (33-16, D-09)
R_VALIDATOR = ".claude/hooks/validators/validate-research-frontmatter.py"
R_PARSER = ".claude/scripts/research_frontmatter.py"
R_SCHEMA = ".claude/resource-index.schema.json"
R_VALID_FX = ".claude/scripts/fixtures/research/valid-reference.md"
R_REQUIRED = '"required": ["path", "title", "created", "domain", "type", "keywords", "status"],'
R_NO_STATUS = '"required": ["path", "title", "created", "domain", "type", "keywords"],'
_r_n = [0]


def r_statusless(vroot, extra=None):
    """Validate a copy of the valid fixture with its `status:` line removed (plus an optional (old, new) edit),
    using the validator under vroot. It must exit 2 with exactly one FRONTMATTER ERROR line, naming status."""
    try:
        src = read(R_VALID_FX)
    except OSError as e:
        return ["cannot read " + R_VALID_FX + ": " + str(e)]
    doc = "".join(l for l in src.splitlines(True) if not l.startswith("status:"))
    if doc == src:
        return [R_VALID_FX + " has no status: line, so the copy proves nothing"]
    if extra:
        doc = doc.replace(extra[0], extra[1], 1)
    _r_n[0] += 1
    path = os.path.join(tmpd, "r-nostatus-%d.md" % _r_n[0])
    with open(path, "w", encoding="utf-8") as f:
        f.write(doc)
    r = subprocess.run([sys.executable, os.path.join(vroot, R_VALIDATOR), path], capture_output=True, text=True,
                       env=clean_git_env())
    errs = [l for l in r.stderr.splitlines() if l.startswith("FRONTMATTER ERROR [")]
    p = []
    if r.returncode != 2:
        p.append("status-less copy: validator exited %d, expected 2" % r.returncode)
    if len(errs) != 1:
        p.append("status-less copy: %d FRONTMATTER ERROR line(s), expected exactly 1" % len(errs))
    if not any(e.split("]: ", 1)[-1].startswith("status:") for e in errs):
        p.append("status-less copy: no FRONTMATTER ERROR line names status")
    return p


def r_missing(tree):
    """Docs under tree/research (README.md files excluded) whose frontmatter has no `status:` line."""
    p = []
    base = os.path.join(tree, "research")
    if not os.path.isdir(base):
        return ["no research directory under " + tree]
    for d, _, files in sorted(os.walk(base)):
        for n in sorted(files):
            if not n.endswith(".md") or n == "README.md":
                continue
            full = os.path.join(d, n)
            lines = read(full).split("\n")
            end = next((k for k in range(1, len(lines)) if lines[k] == "---"), None) if lines[0] == "---" else None
            fm = lines[1:end] if end else []
            if not any(l.startswith("status:") for l in fm):
                p.append("no status in frontmatter: " + os.path.relpath(full, tree))
    return p


def r_root(dest, schema_text):
    """A temp validator root: the parser and the validator, with schema_text as its schema."""
    for rel in (R_VALIDATOR, R_PARSER):
        os.makedirs(os.path.join(dest, os.path.dirname(rel)), exist_ok=True)
        shutil.copyfile(rel, os.path.join(dest, rel))
    with open(os.path.join(dest, R_SCHEMA), "w", encoding="utf-8") as f:
        f.write(schema_text)
    return dest


check("R", "a status-less copy of valid-reference.md exits 2 with one error naming status", r_statusless(root))
if not controls_only:
    check("R", "every research/**/*.md except README.md has status in its frontmatter", r_missing(root))
else:
    print("INFO R --controls-only: no corpus status sweep")

# Controls: a schema without status in required makes the copy pass (R must report it); a second defect gives
# two errors (R must report the count); the sweep flags a status-less doc and ignores README.md.
_r_schema = read(R_SCHEMA)
expect("R", "real schema text holds status in required",
       [] if _r_schema.count(R_REQUIRED) == 1 else ["required list with status not found once"], None)
expect("R", "temp schema without status in required",
       r_statusless(r_root(os.path.join(tmpd, "r-nostat"), _r_schema.replace(R_REQUIRED, R_NO_STATUS, 1))),
       "validator exited 0, expected 2")
expect("R", "temp schema with status in required", r_statusless(r_root(os.path.join(tmpd, "r-stat"),
       _r_schema)), None)
expect("R", "status-less copy with a second defect (bad domain)",
       r_statusless(root, ("domain: licensing", "domain: not-a-domain")), "2 FRONTMATTER ERROR line(s)")
_r_tree = os.path.join(tmpd, "r-tree")
os.makedirs(os.path.join(_r_tree, "research", "sub"))
for _n, _t in (("research/a.md", "---\ntitle: A\nstatus: current\n---\n# A\n"),
               ("research/README.md", "# Readme\n"),
               ("research/sub/README.md", "# Sub readme\n")):
    with open(os.path.join(_r_tree, _n), "w", encoding="utf-8") as _f:
        _f.write(_t)
expect("R", "sweep on a tree whose docs all carry status (README.md exempt)", r_missing(_r_tree), None)
with open(os.path.join(_r_tree, "research/sub/b.md"), "w", encoding="utf-8") as _f:
    _f.write("---\ntitle: B\n---\n# B\n\nstatus: current\n")
expect("R", "sweep on a doc whose only status line is in its body", r_missing(_r_tree),
       "no status in frontmatter: research/sub/b.md")

# ---------------------------------------------------------------- class S: strict lint (33-17, D-05, PD-7)
S_LINT = ".claude/scripts/research-lint.py"
S_RULES = ".claude/scripts/research-lint-rules.yaml"
S_FX = ".claude/scripts/fixtures/research/strict-fail.md"
S_FRESH = ".claude/scripts/fixtures/research/stale-never.md"
S_FRESHNESS = {"never-verified", "juce-version-stale", "age-stale"}
S_FINDING = re.compile(r"^.+?:\d+: (error|warn|info) ([a-z0-9-]+) ")
S_OVERRIDE = "int getLatencySamples() const override { return 64; }\n"


def s_run(argv, lint=S_LINT):
    return subprocess.run([sys.executable, lint] + argv, capture_output=True, text=True, env=clean_git_env(),
                          cwd=root)


def s_flags(lint=S_LINT, rules=S_RULES):
    """{rule id: strict?} from --list-rules column 6, plus problems (a row without strict / report)."""
    r = s_run(["--rules", rules, "--list-rules"], lint)
    flags, p = {}, []
    if r.returncode != 0:
        return flags, ["--list-rules exited %d: %s" % (r.returncode, r.stderr.strip()[:200])]
    for line in r.stdout.splitlines():
        c = line.split()
        if len(c) < 6 or c[5] not in ("strict", "report"):
            p.append("--list-rules row without a strict / report 6th column: " + line[:80])
            continue
        flags[c[0]] = c[5] == "strict"
    return flags, p


def s_oracle(out, flags):
    """This script's own strict-failure count: reported error / warn findings of a rule listed as strict."""
    k = 0
    for line in out.splitlines():
        m = S_FINDING.match(line)
        if m and m.group(1) in ("error", "warn") and flags.get(m.group(2), True):
            k += 1
    return k


def s_strict(path, want_rc, want_rule=None, want_k=None, lint=S_LINT, rules=S_RULES):
    """Run --strict on path. Exit, the mode line, `Strict failures:` (checked against this script's own count from
    the finding lines and the rules' strict column) and `Caveat-downgraded:` must agree with the expectation."""
    flags, p = s_flags(S_LINT, rules)
    r = s_run(["--rules", rules, "--root", root, "--strict", path], lint)
    out = r.stdout
    k = s_oracle(out, flags)
    if r.returncode != want_rc:
        p.append("strict run on %s exited %d, expected %d" % (os.path.basename(path), r.returncode, want_rc))
    m = re.search(r"^  Strict failures: (\d+)$", out, re.M)
    if not m or int(m.group(1)) != k:
        p.append("Strict failures line %s, independent count %d" % (m.group(1) if m else "absent", k))
    if ("research-lint: strict mode (%d strict failure(s), exit %d)" % (k, r.returncode)) not in out.splitlines():
        p.append("no strict mode line for %d failure(s), exit %d" % (k, r.returncode))
    if not re.search(r"^  Caveat-downgraded: \d+$", out, re.M):
        p.append("no Caveat-downgraded line")
    if want_rc in (0, 2) and (want_rc == 2) != (k > 0):
        p.append("independent count %d disagrees with expected exit %d" % (k, want_rc))
    if want_k is not None and k != want_k:
        p.append("independent count %d, expected %d" % (k, want_k))
    if want_rule and not any((S_FINDING.match(l) or [None, None, None])[2] == want_rule for l in out.splitlines()):
        p.append("no %s finding line" % want_rule)
    return p


def s_config(rules_text, want_id, tag):
    """A rules file must fail the load: exit 1 with an Error line naming rule want_id."""
    path = os.path.join(tmpd, "s-rules-%s.yaml" % tag)
    with open(path, "w", encoding="utf-8") as f:
        f.write(rules_text)
    r = s_run(["--rules", path, "--list-rules"])
    p = []
    if r.returncode != 1:
        p.append("rules %s: exited %d, expected 1" % (tag, r.returncode))
    if ("Error: rule %s: " % want_id) not in r.stderr:
        p.append("rules %s: no Error line naming rule %s" % (tag, want_id))
    return p


def s_drop_first_strict(text):
    """(text with the first `    strict: true` line removed, the id of the rule that held it)."""
    lines, rid = text.split("\n"), None
    for i, l in enumerate(lines):
        if l.startswith("  - id: "):
            rid = l[len("  - id: "):].strip()
        if l == "    strict: true":
            return "\n".join(lines[:i] + lines[i + 1:]), rid
    return text, None


def s_engine(tag, old, new):
    """A temp engine root (engine, parser, rules) with one literal edit to the engine; None when not applied."""
    d = os.path.join(tmpd, "s-eng-" + tag, ".claude", "scripts")
    os.makedirs(d)
    for rel in (S_LINT, S_RULES, ".claude/scripts/research_frontmatter.py"):
        shutil.copyfile(rel, os.path.join(d, os.path.basename(rel)))
    eng = os.path.join(d, os.path.basename(S_LINT))
    src = read(eng)
    if src.count(old) != 1:
        return None
    with open(eng, "w", encoding="utf-8") as f:
        f.write(src.replace(old, new, 1))
    return eng


def s_write(name, text):
    path = os.path.join(tmpd, name)
    with open(path, "w", encoding="utf-8") as f:
        f.write(text)
    return path


_s_rules = read(S_RULES)
check("S", "--strict on strict-fail.md exits 2 with one latency-override strict failure",
      s_strict(S_FX, 2, "latency-override", 1))
check("S", "--strict on stale-never.md (freshness only) exits 0 with its never-verified warn",
      s_strict(S_FRESH, 0, "never-verified", 0))
_s_nostrict, _s_rid = s_drop_first_strict(_s_rules)
check("S", "a rules copy missing one strict: line exits 1 naming the rule",
      s_config(_s_nostrict, _s_rid, "missing") if _s_rid else ["no `    strict: true` line in " + S_RULES])
if not controls_only:
    _s_flags, _s_p = s_flags()
    _s_report = sorted(i for i, v in _s_flags.items() if not v)
    if _s_report != sorted(S_FRESHNESS):
        _s_p.append("non-strict rules %s, expected exactly %s" % (_s_report, sorted(S_FRESHNESS)))
    check("S", "every rule lists strict / report; exactly the three freshness rules are non-strict", _s_p)
    _s_rme = {}
    for _l in read("research/README.md").splitlines():
        _m = re.match(r"^\| `([a-z0-9-]+)` \| (?:error|warn|info) \| (yes|no) \|", _l)
        if _m:
            _s_rme[_m.group(1)] = _m.group(2) == "yes"
    check("S", "README Lint rules Strict column equals --list-rules column 6",
          [] if _s_rme == _s_flags else ["README %s vs registry %s" % (
              sorted(set(_s_rme.items()) ^ set(_s_flags.items()))[:6], len(_s_flags))])
    _s_corpus = s_run(["--strict"])
    check("S", "--strict on the whole corpus exits 0",
          [] if _s_corpus.returncode == 0 and "  Strict failures: 0" in _s_corpus.stdout.splitlines()
          else ["corpus strict run exited %d" % _s_corpus.returncode])
else:
    print("INFO S --controls-only: no corpus strict run, README Strict column or non-strict set check")

# Controls: the fixture fails on its body, not its frontmatter; a planted unused suppression is strict; an error
# rule cannot be non-strict; temp engines that exit 0 on a strict failure, or count freshness warns as strict, are
# caught by the fixture and freshness predicates.
_s_src = read(S_FX)
expect("S", "fixture source holds the override line once",
       [] if _s_src.count(S_OVERRIDE) == 1 else ["override line not found once in " + S_FX], None)
_s_clean = s_write("s-clean.md", _s_src.replace(S_OVERRIDE, "", 1))
expect("S", "strict-fail.md copy with the override line removed", s_strict(_s_clean, 0, want_k=0), None)
expect("S", "the same clean copy expected to fail strict", s_strict(_s_clean, 2), "exited 0, expected 2")
_s_supp = s_write("s-supp.md", _s_src.replace(
    S_OVERRIDE, "", 1).replace("## Claims\n", "## Claims\n\n<!-- research-lint: allow latency-override "
                               "reason=\"planted control\" -->\nThis line has no finding.\n", 1))
expect("S", "clean copy with a planted unused suppression exits 2",
       s_strict(_s_supp, 2, "suppression-unused", 1), None)
_s_i = _s_rules.index("  - id: latency-override\n")
_s_j = _s_rules.index("    strict: true\n", _s_i)
expect("S", "rules copy with an error rule set strict: false",
       s_config(_s_rules[:_s_j] + "    strict: false\n" + _s_rules[_s_j + len("    strict: true\n"):],
                "latency-override", "errfalse"), None)
expect("S", "the real rules file expected to fail the load", s_config(_s_rules, "latency-override", "real"),
       "exited 0, expected 1")
_s_e0 = s_engine("exit0", "EXIT_STRICT = 2\n", "EXIT_STRICT = 0\n")
expect("S", "temp engine with EXIT_STRICT = 0 on strict-fail.md",
       s_strict(S_FX, 2, "latency-override", 1, lint=_s_e0) if _s_e0 else ["EXIT_STRICT = 2 not found once"],
       "exited 0, expected 2")
_s_ef = s_engine("fresh", 'return rules_by_id[finding["rule"]]["strict"] and finding["severity"] in STRICT_SEVERITIES',
                 'return finding["severity"] in STRICT_SEVERITIES')
expect("S", "temp engine counting freshness warns as strict on stale-never.md",
       s_strict(S_FRESH, 0, "never-verified", 0, lint=_s_ef) if _s_ef else ["is_strict_failure body not found once"],
       "exited 2, expected 0")
_s_ek = s_engine("count", 'out.append(f"  Strict failures: {strict_failures}")',
                 'out.append(f"  Strict failures: {strict_failures + 1}")')
expect("S", "temp engine printing one strict failure too many on strict-fail.md",
       s_strict(S_FX, 2, "latency-override", 1, lint=_s_ek) if _s_ek else ["Strict failures line not found once"],
       "Strict failures line 2, independent count 1")

# ---------------------------------------------------------------- class S: touched set (33-18, D-07, D-08(a), PD-8)
S_TOUCHED = ".claude/scripts/research-touched-docs.py"
S_CHECK = ".claude/scripts/check-research-corpus.sh"
S15_START = "# CHECK 15 (strict lint)\n"
S15_END = "# CHECK 16 (coverage audit)\n"
S_README_KEEP = 'if n.endswith(".md") and n != "README.md":'
S_BLOB_CMP = 'touched = [rel for rel in docs if rel in links or blobs.get(rel) != current.get(rel)]'


def s_set(tree, gitdir, baseline, want, want_rc=0, helper=S_TOUCHED):
    """Run the touched-set helper; its exit must be want_rc and (on exit 0) its lines exactly want, in order."""
    hr = subprocess.run([sys.executable, helper, tree, gitdir, baseline], capture_output=True, text=True,
                        env=clean_git_env(), cwd=root)
    got = [l for l in hr.stdout.split("\n") if l]
    p = []
    if hr.returncode != want_rc:
        p.append("touched-set helper exited %d, expected %d" % (hr.returncode, want_rc))
    if want_rc == 0 and got != want:
        p.append("touched set %r, expected %r" % (got, want))
    return p


def s_helper(tag, old, new):
    """A temp copy of the helper with one literal edit; None when the edit does not apply once."""
    src = read(S_TOUCHED)
    if src.count(old) != 1:
        return None
    path = os.path.join(tmpd, "s-helper-%s.py" % tag)
    with open(path, "w", encoding="utf-8") as f:
        f.write(src.replace(old, new, 1))
    return path


def s15_block(edit=None):
    """The CHECK 15 block of the corpus gate (optionally with one literal edit); None when not found / applied."""
    src = read(S_CHECK)
    i = src.find(S15_START)
    j = src.find(S15_END, i)
    if i < 0 or j < 0:
        return None
    block = src[i:j]
    if edit:
        if block.count(edit[0]) != 1:
            return None
        block = block.replace(edit[0], edit[1], 1)
    return block


def s15_run(tree, gitdir, baseline, want, tag, block):
    """Run the gate's CHECK 15 block on tree with a stub lint logging each call. The stub fails only the fixture.
    The touched set must reach the lint once, exactly as want (LC_ALL=C order); an empty set must not call it
    at all (zero paths would lint the whole corpus); the fixture control runs once; the summary line matches."""
    if block is None:
        return ["CHECK 15 block not found (or its edit not applied) in " + S_CHECK]
    os.makedirs(os.path.join(tree, os.path.dirname(S_TOUCHED)), exist_ok=True)
    shutil.copyfile(S_TOUCHED, os.path.join(tree, S_TOUCHED))
    log = os.path.join(tmpd, "s15-%s.log" % tag)
    stub = os.path.join(tmpd, "s15-%s-stub.py" % tag)
    work = os.path.join(tmpd, "s15-%s-work" % tag)
    os.makedirs(work)
    with open(stub, "w", encoding="utf-8") as f:
        f.write("import json, sys\nwith open(%r, 'a', encoding='utf-8') as f:\n    f.write(json.dumps(sys.argv[1:]) "
                "+ '\\n')\nsys.exit(2 if sys.argv[-1].endswith('strict-fail.md') else 0)\n" % log)
    q = shlex.quote
    # No -u: bash 3.2 treats an empty "${a[@]}" as unbound, which would hide a zero-path lint call as a crash.
    pre = ("set -eo pipefail\nREPO_ROOT=%s\nC14_GITDIR=%s\nTOUCHED=%s\nLINT_BASELINE=%s\nLINT=%s\nFIXTURES=fx\n"
           "WORK=%s\nDISK_COUNT=0\nYELLOW=\nNC=\nTAG=[s15]\nFAILURES=0\nunset RESEARCH_CORPUS_LINT_ROOT\n"
           'fail_check() { echo "$*" >&2; FAILURES=$((FAILURES + 1)); }\n'
           % (q(tree), q(gitdir), q(S_TOUCHED), q(baseline), q(stub), q(work)))
    r = subprocess.run(["bash", "-c", pre + block + '\necho "failures=$FAILURES"\n'], capture_output=True,
                       text=True, env=clean_git_env(), cwd=tree)
    calls = []
    if os.path.exists(log):
        for line in read(log).splitlines():
            a = json.loads(line)
            calls.append(a[a.index("--strict") + 1:] if "--strict" in a else None)
    p = []
    if r.returncode != 0 or "failures=0" not in r.stdout.splitlines():
        p.append("CHECK 15 block failed (rc %d): %s" % (r.returncode, (r.stdout + r.stderr).strip()[-200:]))
    fx = [c for c in calls if c == ["fx/strict-fail.md"]]
    docs = [c for c in calls if c != ["fx/strict-fail.md"]]
    if len(fx) != 1:
        p.append("fixture control ran %d time(s), expected 1" % len(fx))
    if not want and docs:
        p.append("lint called for an empty touched set with %r (zero paths lint the whole corpus)" % docs)
    if want and docs != [want]:
        p.append("lint got %r, expected one call with %r" % (docs, want))
    line = ("CHECK 15: 0 touched docs" if not want else "CHECK 15: %d touched docs strict-clean" % len(want))
    if not any(l.startswith("[s15] " + line) for l in r.stdout.splitlines()):
        p.append("no summary line starting %r" % line)
    return p


# A temp repo: the baseline commit holds research/a.md, research/b.md and research/README.md.
_s_repo = os.path.join(tmpd, "s-repo")
os.makedirs(_s_repo)
_s_bsrc = "# B\n\nbaseline bytes\n"
write_file(_s_repo, "research/a.md", "# A\n")
write_file(_s_repo, "research/b.md", _s_bsrc)
write_file(_s_repo, "research/README.md", "# Readme\n")
_s_steps = [git_tmp(_s_repo, "init", "-q"), git_tmp(_s_repo, "add", "-A"), git_tmp(_s_repo, "commit", "-q", "-m", "base")]
_s_base = git_tmp(_s_repo, "rev-parse", "HEAD").stdout.strip()
_s_git = os.path.join(_s_repo, ".git")
if any(x.returncode != 0 for x in _s_steps) or not re.match(r"^[0-9a-f]{40}$", _s_base):
    fail("S", "temp repo for the touched-set controls could not be built: " +
         "; ".join(x.stderr.strip() for x in _s_steps if x.returncode != 0)[:300])
else:
    expect("S", "touched set at the baseline (every blob equal) is empty",
           s_set(_s_repo, _s_git, _s_base, []), None)
    # One byte changed in b.md, uncommitted; README.md changed too (never in the set).
    write_file(_s_repo, "research/b.md", _s_bsrc.replace("baseline", "Baseline", 1))
    write_file(_s_repo, "research/README.md", "# Readme, edited\n")
    expect("S", "one byte changed in b.md (uncommitted) puts only b.md in the set",
           s_set(_s_repo, _s_git, _s_base, ["research/b.md"]), None)
    _s_nr = s_helper("noreadme", S_README_KEEP, 'if n.endswith(".md"):')
    expect("S", "temp helper without the README exclusion",
           s_set(_s_repo, _s_git, _s_base, ["research/b.md"], helper=_s_nr) if _s_nr
           else ["README exclusion not found once in " + S_TOUCHED], "touched set")
    _s_pc = s_helper("pathcmp", S_BLOB_CMP, 'touched = [rel for rel in docs if rel in links or rel not in blobs]')
    expect("S", "temp helper comparing paths instead of blobs",
           s_set(_s_repo, _s_git, _s_base, ["research/b.md"], helper=_s_pc) if _s_pc
           else ["blob comparison not found once in " + S_TOUCHED], "touched set")
    expect("S", "touched set expected to differ from the helper's output",
           s_set(_s_repo, _s_git, _s_base, ["research/a.md"]), "touched set")
    expect("S", "CHECK 15 block on {b.md} passes exactly that set to the lint",
           s15_run(_s_repo, _s_git, _s_base, ["research/b.md"], "one", s15_block()), None)
    _s_c = [git_tmp(_s_repo, "add", "-A"), git_tmp(_s_repo, "commit", "-q", "-m", "b edited")]
    expect("S", "after committing the edit, still only b.md",
           s_set(_s_repo, _s_git, _s_base, ["research/b.md"]) +
           ["commit failed"] * sum(x.returncode != 0 for x in _s_c), None)
    write_file(_s_repo, "research/c.md", "# C\n")
    expect("S", "adding c.md (absent at the baseline) gives b.md, c.md in order",
           s_set(_s_repo, _s_git, _s_base, ["research/b.md", "research/c.md"]), None)
    write_file(_s_repo, "research/Z.md", "# Z\n")
    write_file(_s_repo, "research/sub/README.md", "# Sub readme\n")
    _s_want = ["research/Z.md", "research/b.md", "research/c.md"]
    expect("S", "adding Z.md sorts it first (LC_ALL=C byte order); a new sub/README.md stays out",
           s_set(_s_repo, _s_git, _s_base, _s_want), None)
    _s_r1 = subprocess.run([sys.executable, S_TOUCHED, _s_repo, _s_git, _s_base], capture_output=True,
                           env=clean_git_env(), cwd=root).stdout
    _s_r2 = subprocess.run([sys.executable, S_TOUCHED, _s_repo, _s_git, _s_base], capture_output=True,
                           env=clean_git_env(), cwd=root).stdout
    expect("S", "two consecutive helper runs print byte-identical output",
           [] if _s_r1 == _s_r2 and _s_r1 else ["runs differ or are empty: %r / %r" % (_s_r1[:80], _s_r2[:80])], None)
    expect("S", "CHECK 15 block passes {Z, b, c} to the lint in LC_ALL=C order",
           s15_run(_s_repo, _s_git, _s_base, _s_want, "three", s15_block()), None)
    expect("S", "CHECK 15 block feeding the lint in reverse order",
           s15_run(_s_repo, _s_git, _s_base, _s_want, "reverse",
                   s15_block(('done < "$WORK/c15.touched"', 'done < <(sort -r "$WORK/c15.touched")'))), "lint got")
    write_file(_s_repo, "research/b.md", _s_bsrc)
    expect("S", "b.md restored to its baseline bytes leaves the set",
           s_set(_s_repo, _s_git, _s_base, ["research/Z.md", "research/c.md"]), None)
    expect("S", "an unknown baseline exits 2",
           s_set(_s_repo, _s_git, "0" * 40, [], want_rc=2), None)
    expect("S", "an unknown baseline expected to succeed",
           s_set(_s_repo, _s_git, "0" * 40, [], want_rc=0), "exited 2, expected 0")
    # An empty research/: nothing printed, and CHECK 15 reports 0 touched docs without calling the lint.
    _s_empty = os.path.join(tmpd, "s-empty")
    os.makedirs(os.path.join(_s_empty, "research"))
    os.makedirs(os.path.join(_s_empty, ".claude", "scripts"))
    expect("S", "an empty research/ prints nothing and exits 0",
           s_set(_s_empty, _s_git, _s_base, []), None)
    expect("S", "CHECK 15 block on an empty research/ reports 0 touched docs and never lints with zero paths",
           s15_run(_s_empty, _s_git, _s_base, [], "empty", s15_block()), None)
    expect("S", "CHECK 15 block with the empty-set guard removed",
           s15_run(_s_empty, _s_git, _s_base, [], "noguard",
                   s15_block(('if [ "$C15_N" -gt 0 ]; then', 'if true; then'))), "lint called for an empty")
if not controls_only:
    _s_gd = git("rev-parse", "--absolute-git-dir").stdout.strip()
    _s_t1 = subprocess.run([sys.executable, S_TOUCHED, root, _s_gd], capture_output=True, text=True,
                           env=clean_git_env(), cwd=root)
    _s_t2 = subprocess.run([sys.executable, S_TOUCHED, root, _s_gd], capture_output=True, text=True,
                           env=clean_git_env(), cwd=root)
    _s_tl = [l for l in _s_t1.stdout.split("\n") if l]
    _s_p = []
    if _s_t1.returncode != 0 or _s_t1.stdout != _s_t2.stdout:
        _s_p.append("helper exited %d / %d or printed different output" % (_s_t1.returncode, _s_t2.returncode))
    if _s_tl != sorted(_s_tl, key=lambda x: x.encode("utf-8")):
        _s_p.append("touched set not in LC_ALL=C order")
    if _s_tl:
        _s_l1 = s_run(["--root", root, "--strict"] + _s_tl)
        _s_l2 = s_run(["--root", root, "--strict"] + _s_tl)
        if _s_l1.returncode != 0 or _s_l1.stdout != _s_l2.stdout:
            _s_p.append("--strict on the touched set exited %d / %d or printed different output"
                        % (_s_l1.returncode, _s_l2.returncode))
    check("S", "real touched set (%d docs since 8f348be1): sorted, identical twice; --strict on it exits 0, "
          "identical twice" % len(_s_tl), _s_p)
else:
    print("INFO S --controls-only: no real-tree touched set")

# ---------------------------------------------------------------- class H: strict hook (33-18, D-08(b), PD-10)
H_HOOK = ".claude/hooks/research-lint-strict.py"
H_GUARD = "if not research_frontmatter.is_research_doc_path(file_path, project_root):"
H_FILES = (H_HOOK, ".claude/scripts/research_frontmatter.py", S_LINT, S_RULES, ".github/juce-version.txt")


def h_root(tag, hook_edit=None, rules_text=None):
    """A temp hook root: the hook (optionally with one literal edit), the parser, the lint, its rules (or
    rules_text) and the JUCE pin; research/fail.md (strict-fail copy) and research/clean.md (that copy without
    its override line); notes.md (strict-fail copy) at the root, outside research/. None when the edit misses."""
    d = os.path.join(tmpd, "h-" + tag)
    for rel in H_FILES:
        os.makedirs(os.path.join(d, os.path.dirname(rel)), exist_ok=True)
        shutil.copyfile(rel, os.path.join(d, rel))
    if hook_edit:
        src = read(os.path.join(d, H_HOOK))
        if src.count(hook_edit[0]) != 1:
            return None
        write_file(d, H_HOOK, src.replace(hook_edit[0], hook_edit[1], 1))
    if rules_text is not None:
        write_file(d, S_RULES, rules_text)
    fx = read(S_FX)
    write_file(d, "research/fail.md", fx)
    write_file(d, "research/clean.md", fx.replace(S_OVERRIDE, "", 1))
    write_file(d, "notes.md", fx)
    return d


def h_run(hroot, file_path, want_rc, want_err=None, silent=False):
    """Feed the hook under hroot a PostToolUse payload for file_path; exit, stderr text and silence must match."""
    if hroot is None:
        return ["hook edit not applied (token not found once in " + H_HOOK + ")"]
    env = clean_git_env()
    env.pop("FILE_PATH", None)
    hk = subprocess.run([sys.executable, os.path.join(hroot, H_HOOK)], capture_output=True, text=True, env=env,
                        input=json.dumps({"tool_input": {"file_path": file_path}}), cwd=root)
    p = []
    if hk.returncode != want_rc:
        p.append("hook exited %d on %s, expected %d" % (hk.returncode, os.path.basename(file_path), want_rc))
    if want_err and want_err not in hk.stderr:
        p.append("hook stderr lacks %r: %r" % (want_err, hk.stderr[:160]))
    if silent and hk.stderr:
        p.append("hook stderr not empty: %r" % hk.stderr[:160])
    return p


_h = h_root("real")
check("H", "in-root strict-fail doc exits 2 with latency-override on stderr",
      h_run(_h, os.path.join(_h, "research/fail.md"), 2, "latency-override"))
check("H", "in-root clean doc exits 0 silently", h_run(_h, os.path.join(_h, "research/clean.md"), 0, silent=True))
check("H", "out-of-root .md (a strict-fail copy) exits 0 with empty stderr",
      h_run(_h, os.path.join(_h, "notes.md"), 0, silent=True))
check("H", "research/../notes.md (resolves outside research/) exits 0 with empty stderr",
      h_run(_h, os.path.join(_h, "research", "..", "notes.md"), 0, silent=True))
_h_broken, _h_rid = s_drop_first_strict(_s_rules)
check("H", "a broken rules file exits 2 with 'lint could not run'",
      h_run(h_root("broken", rules_text=_h_broken), os.path.join(tmpd, "h-broken", "research/fail.md"), 2,
            "lint could not run") if _h_rid else ["no `    strict: true` line in " + S_RULES])
if not controls_only:
    check("H", "real hook: the fixture path (outside research/) exits 0 silently; a corpus doc exits 0",
          h_run(root, os.path.join(root, S_FX), 0, silent=True) +
          h_run(root, os.path.join(root, "research/coverage-audit.md"), 0))
else:
    print("INFO H --controls-only: no real-hook run")

# Controls: without the root guard the out-of-root strict-fail copies are linted and fail; a hook that speaks
# out of root breaks silence; wrong exit and wrong text expectations are reported.
_h_ng = h_root("noguard", (H_GUARD, "if False:"))
expect("H", "temp hook without the root guard on notes.md", h_run(_h_ng, os.path.join(tmpd, "h-noguard", "notes.md"),
       0, silent=True), "hook exited 2")
expect("H", "temp hook without the root guard on research/../notes.md",
       h_run(_h_ng, os.path.join(tmpd, "h-noguard", "research", "..", "notes.md"), 0, silent=True), "hook exited 2")
_h_nz = h_root("noisy", (H_GUARD, H_GUARD + "\n            sys.stderr.write('out of root\\n')"))
expect("H", "temp hook that writes to stderr out of root", h_run(_h_nz, os.path.join(tmpd, "h-noisy", "notes.md"),
       0, silent=True), "stderr not empty")
expect("H", "in-root clean doc expected to fail", h_run(_h, os.path.join(_h, "research/clean.md"), 2),
       "hook exited 0 on clean.md, expected 2")
expect("H", "in-root strict-fail doc expected to say 'lint could not run'",
       h_run(_h, os.path.join(_h, "research/fail.md"), 2, "lint could not run"), "stderr lacks")

# ---------------------------------------------------------------- class C: coverage audit (33-19, D-01, D-02, PD-4..PD-6)
C_GEN = ".claude/scripts/generate-coverage-audit.py"
C_FILES = (C_GEN, ".claude/scripts/research_frontmatter.py", ".claude/resource-index.schema.json")
C_AUDIT = "research/coverage-audit.md"
C_IDS = ("stamp", "plugin-matrix", "promoted-from", "domain-status", "doc-plugins")
C_STAMP = re.compile(r"^As of \d{4}-\d{2}-\d{2} · plugins (\d+)/(\d+) mapped · docs (\d+)$", re.M)
C_ROW = "| %s | 📦 Installed | 1.0.0 | Audio Effect | 2026-01-01 |\n"
# Registry order is deliberately not sorted; O-Alpha is listed twice.
C_REGISTRY = ("# Plugins\n\n## Plugin Registry\n\n| Plugin Name | Status | Version | Type | Last Updated |\n"
              "|---|---|---|---|---|\n" + "".join(C_ROW % n for n in
              ("O-Granulator", "O-Alpha", "O-GranulatorInstrument", "O-Alpha")) +
              "\n## Entry Template\n\n| O-NotAPlugin | - | - | - | - |\n")


def c_doc(title, plugins, body):
    fm = ("---\ntitle: \"%s\"\ncreated: 2026-01-01\ndomain: dsp\ntype: reference\nkeywords: [a, b, c]\n"
          "status: current\n" % title)
    if plugins is not None:
        fm += "plugins: [%s]\n" % ", ".join(plugins)
    return fm + "---\n\n# %s\n\n%s\n" % (title, body)


# a.md lists O-Granulator (never O-GranulatorInstrument); c.md lists nothing but names two plugins in its body;
# sub/README.md and the audit itself list O-GranulatorInstrument in frontmatter and never count; Z.md sorts first.
C_DOCS = {
    "research/a.md": c_doc("A", ["O-Alpha", "O-Granulator"], "Alpha and granulator."),
    "research/b.md": c_doc("B", ["O-GranulatorInstrument"], "The instrument."),
    "research/c.md": c_doc("C", None, "Mentions O-GranulatorInstrument and O-Zeta in prose only."),
    "research/Z.md": c_doc("Z", ["O-Alpha"], "Upper-case path, sorts before a.md."),
    "research/sub/README.md": c_doc("Sub hub", ["O-GranulatorInstrument"], "A hub README."),
}
C_SEED = (c_doc("Audit", ["O-GranulatorInstrument"], "Intro, hand-written. O-GranulatorInstrument in prose.")
          + "".join("\n## %s\n\n<!-- BEGIN GENERATED: %s -->\n<!-- END GENERATED: %s -->\n" % (i, i, i)
                    for i in C_IDS))


def c_root(tag, gen_edit=None, registry=C_REGISTRY, docs=None):
    """A temp root: the generator (optionally with one literal edit), the parser and the schema; PLUGINS.md
    (registry, or none when None), the docs (default C_DOCS) and the seeded audit. None when the edit misses."""
    d = os.path.join(tmpd, "c-" + tag)
    for rel in C_FILES:
        os.makedirs(os.path.join(d, os.path.dirname(rel)), exist_ok=True)
        shutil.copyfile(rel, os.path.join(d, rel))
    if gen_edit:
        src = read(os.path.join(d, C_GEN))
        if src.count(gen_edit[0]) != 1:
            return None
        write_file(d, C_GEN, src.replace(gen_edit[0], gen_edit[1], 1))
    if registry is not None:
        write_file(d, "PLUGINS.md", registry)
    for rel, text in (C_DOCS if docs is None else docs).items():
        write_file(d, rel, text)
    write_file(d, C_AUDIT, C_SEED)
    return d


def c_gen(croot, *a):
    return subprocess.run([sys.executable, os.path.join(croot, C_GEN), "--root", croot] + list(a),
                          capture_output=True, text=True, env=clean_git_env(), cwd=root)


def c_rc(croot, want, *a):
    """Run the generator; problems when its exit differs from want. Returns (problems, result)."""
    cg = c_gen(croot, *a)
    if cg.returncode != want:
        return ["%s exited %d, expected %d: %s" % (" ".join(a) or "write", cg.returncode, want,
                                                   (cg.stdout + cg.stderr).strip()[:200])], cg
    return [], cg


def c_fence(text, fid):
    m = re.search(r"<!-- BEGIN GENERATED: %s -->\n(.*?)<!-- END GENERATED: %s -->" % (fid, fid), text, re.S)
    return m.group(1) if m else ""


def c_matrix(text):
    """[(plugin, [doc link targets])] from the plugin-matrix fence, in file order."""
    out = []
    for line in c_fence(text, "plugin-matrix").split("\n"):
        if line.startswith("| O-"):
            cells = [c.strip() for c in line.split("|")]
            out.append((cells[1], re.findall(r"\]\(([^)]+)\)", cells[2])))
    return out


def c_unmapped(cg, name):
    if cg.returncode == 1 and ("Unmapped plugin: " + name + " ") in cg.stdout:
        return []
    return ["%s not reported unmapped (exit %d)" % (name, cg.returncode)]


def c_stamp(croot, want):
    m = C_STAMP.search(read(os.path.join(croot, C_AUDIT)))
    got = m.group(0)[len("As of 2026-01-01 "):] if m else None
    return [] if got == want else ["stamp %r, expected %r" % (got, want)]


def c_base(tag, gen_edit=None):
    """Write then --check 0; stamp 3/3 over 4 docs; registry order, one O-Alpha row, docs in byte order; the
    exact-match cells; c.md `none`; a second write unchanged; a second root byte-identical."""
    d = c_root(tag, gen_edit)
    if d is None:
        return ["generator edit not applied"]
    p = c_rc(d, 0)[0]
    p += c_rc(d, 0, "--check")[0]
    p += c_stamp(d, "· plugins 3/3 mapped · docs 4")
    text = read(os.path.join(d, C_AUDIT))
    got = c_matrix(text)
    want = [("O-Granulator", ["a.md"]), ("O-Alpha", ["Z.md", "a.md"]), ("O-GranulatorInstrument", ["b.md"])]
    if got != want:
        p.append("plugin-matrix %r, expected %r" % (got, want))
    if "| [c](c.md) | current | none |" not in c_fence(text, "doc-plugins"):
        p.append("c.md not listed as none in doc-plugins")
    rows = [l.split("|")[1].strip() for l in c_fence(text, "doc-plugins").split("\n") if l.startswith("| [")]
    if rows != ["[Z](Z.md)", "[a](a.md)", "[b](b.md)", "[c](c.md)"]:
        p.append("doc-plugins rows %r not the four docs in byte order" % rows)
    if "| dsp | 4 | 0 |" not in c_fence(text, "domain-status"):
        p.append("domain-status dsp row is not 4 current docs")
    again = c_gen(d)
    if "Coverage audit unchanged" not in again.stdout or read(os.path.join(d, C_AUDIT)) != text:
        p.append("second write was not a byte-identical no-op")
    d2 = c_root(tag + "-2", gen_edit)
    c_gen(d2)
    if read(os.path.join(d2, C_AUDIT)) != text:
        p.append("two generations differ")
    return p


def c_edit_audit(tag, old, new, want):
    """After a write, one literal edit to the audit; --check must exit want."""
    d = c_root(tag)
    c_gen(d)
    text = read(os.path.join(d, C_AUDIT))
    if text.count(old) < 1:
        return ["audit edit %r not applied" % old]
    write_file(d, C_AUDIT, text.replace(old, new, 1))
    return c_rc(d, want, "--check")[0]


def c_new_row(tag, gen_edit=None):
    d = c_root(tag, gen_edit)
    if d is None:
        return ["generator edit not applied"]
    c_gen(d)
    write_file(d, "PLUGINS.md", C_REGISTRY.replace("\n## Entry", C_ROW % "O-Zeta" + "\n## Entry", 1))
    p, cg = c_rc(d, 1, "--check")
    return p + c_unmapped(cg, "O-Zeta")


def c_drop_b(tag, gen_edit=None):
    """b.md removed and the audit regenerated: O-GranulatorInstrument is unmapped (a.md's O-Granulator, c.md's
    prose, sub/README.md and the audit's own frontmatter never cover it); --check exits 1 naming it."""
    d = c_root(tag, gen_edit)
    if d is None:
        return ["generator edit not applied"]
    os.remove(os.path.join(d, "research/b.md"))
    p = c_rc(d, 0)[0]
    p += c_stamp(d, "· plugins 2/3 mapped · docs 3")
    cells = dict(c_matrix(read(os.path.join(d, C_AUDIT))))
    if cells.get("O-GranulatorInstrument") != []:
        p.append("O-GranulatorInstrument cell %r, expected none" % cells.get("O-GranulatorInstrument"))
    q, cg = c_rc(d, 1, "--check")
    return p + q + c_unmapped(cg, "O-GranulatorInstrument")


def c_no_docs(tag):
    d = c_root(tag, docs={})
    p = c_rc(d, 0)[0] + c_stamp(d, "· plugins 0/3 mapped · docs 0")
    q, cg = c_rc(d, 1, "--check")
    for name in ("O-Granulator", "O-Alpha", "O-GranulatorInstrument"):
        q += c_unmapped(cg, name)
    return p + q


check("C", "temp root: write then --check 0; stamp 3/3 over 4 docs; registry order, one O-Alpha row; docs in "
      "byte order; exact-match cells; c.md none; no-op write byte-identical; two generations identical",
      c_base("base"))
check("C", "a token edited inside a fence: --check exits 1",
      c_edit_audit("in-fence", "(current)", "(stale)", 1))
check("C", "text added outside the fences: --check exits 0",
      c_edit_audit("out-fence", "Intro, hand-written.", "Intro, hand-written, and edited.", 0))
check("C", "a new registry row O-Zeta: --check exits 1 naming O-Zeta", c_new_row("zeta"))
check("C", "b.md removed: O-GranulatorInstrument unmapped (exact match), stamp 2/3, --check exits 1 naming it",
      c_drop_b("drop-b"))
check("C", "no docs: every plugin unmapped, stamp 0/3, --check exits 1 naming all three", c_no_docs("no-docs"))
_c_zero = c_root("zero-rows", registry="# Plugins\n\n## Plugin Registry\n\n| Plugin Name |\n|---|\n")
_c_none = c_root("no-plugins", registry=None)
check("C", "a registry with zero rows and a missing PLUGINS.md: --check exits 2",
      c_rc(_c_zero, 2, "--check")[0] + c_rc(_c_none, 2, "--check")[0])
_c_dup = c_root("dup-fence")
write_file(_c_dup, C_AUDIT, C_SEED + "<!-- BEGIN GENERATED: stamp -->\n")
_c_ord = c_root("order-fence")
write_file(_c_ord, C_AUDIT, C_SEED.replace("stamp", "x-tmp").replace("doc-plugins", "stamp").replace("x-tmp",
                                                                                                    "doc-plugins"))
check("C", "a duplicated and an out-of-order fence: --check exits 2",
      c_rc(_c_dup, 2, "--check")[0] + c_rc(_c_ord, 2, "--check")[0])
C16_LINE = re.compile(r"CHECK 16: coverage audit current; plugins (\d+)/(\d+) mapped\.")


def c16_line(out, n):
    """The corpus-gate output must carry the CHECK 16 summary line with plugins n/n mapped (33-20, D-13)."""
    m = C16_LINE.search(out)
    if not m:
        return ["no 'CHECK 16: coverage audit current; plugins N/N mapped.' line in the corpus-gate output"]
    if not (int(m.group(1)) == int(m.group(2)) == n):
        return ["CHECK 16 line %r, expected plugins %d/%d" % (m.group(0), n, n)]
    return []


C16_OK = "[check-research-corpus] CHECK 16: coverage audit current; plugins 3/3 mapped.\n"
expect("C", "a synthetic corpus-gate output with the CHECK 16 line at 3/3", c16_line(C16_OK, 3), None)
expect("C", "a synthetic CHECK 16 line at 2/3", c16_line(C16_OK.replace("3/3", "2/3"), 3), "expected plugins 3/3")
expect("C", "a synthetic corpus-gate output without the CHECK 16 summary",
       c16_line("[check-research-corpus] CHECK 16 (coverage audit): --check exited 1\n", 3), "no 'CHECK 16:")
if not controls_only:
    _c_reg, _c_in = [], False
    for _l in read("PLUGINS.md").split("\n"):
        if _l.startswith("## "):
            _c_in = _l.rstrip() == "## Plugin Registry"
        elif _c_in and _l.startswith("| O-") and _l.split("|")[1].strip() not in _c_reg:
            _c_reg.append(_l.split("|")[1].strip())
    _c_rp, _c_rc = c_rc(root, 0, "--check")
    _c_m = C_STAMP.search(read(C_AUDIT))
    if not _c_m or not (int(_c_m.group(1)) == int(_c_m.group(2)) == len(_c_reg)):
        _c_rp.append("stamp %r, expected plugins %d/%d" % (_c_m.group(0) if _c_m else None, len(_c_reg),
                                                            len(_c_reg)))
    check("C", "real tree: --check exits 0; stamp plugins %d/%d mapped (deduplicated registry)"
          % (len(_c_reg), len(_c_reg)), _c_rp)
    _c16 = subprocess.run(["bash", S_CHECK], cwd=root, env=clean_git_env(), capture_output=True, text=True)
    _c16_p = c16_line(_c16.stdout + _c16.stderr, len(_c_reg))
    if _c16.returncode != 0:
        _c16_p.append("check-research-corpus.sh exited %d" % _c16.returncode)
    check("C", "corpus gate: exits 0 and prints 'CHECK 16: coverage audit current; plugins %d/%d mapped.'"
          % (len(_c_reg), len(_c_reg)), _c16_p)
else:
    print("INFO C --controls-only: no real-tree --check")

# Controls: temp generators that count body mentions, match by prefix, or skip the zero-docs check; wrong
# expectations on a good root are reported.
C_BODY = ("        docs.append(Doc(rel, frontmatter))",
          "        docs.append(Doc(rel, dict(frontmatter, plugins=list(frontmatter.get('plugins') or [])"
          " + re.findall(r'O-[A-Za-z0-9]+', content))))")
C_PREFIX = ("        for name in doc.plugins:\n            if name in mapping:",
            "        for name in mapping:\n            if any(name.startswith(p) for p in doc.plugins):")
C_NOZERO = ("        for name in unmapped:\n            rc = EXIT_DRIFT", "        for name in []:\n            rc = EXIT_DRIFT")
expect("C", "temp generator counting body mentions", c_drop_b("m-body", C_BODY), "not reported unmapped")
expect("C", "temp generator matching plugin names by prefix", c_drop_b("m-prefix", C_PREFIX),
       "not reported unmapped")
expect("C", "temp generator without the zero-docs check", c_drop_b("m-nozero", C_NOZERO), "--check exited 0")
expect("C", "temp generator without the zero-docs check on a new registry row", c_new_row("m-nozero-z", C_NOZERO),
       "O-Zeta not reported unmapped")
expect("C", "temp generator counting body mentions on the base root", c_base("m-body-base", C_BODY),
       "c.md not listed as none")
expect("C", "the in-fence edit expected to pass", c_edit_audit("in-fence-x", "(current)", "(stale)", 0),
       "exited 1, expected 0")
C_README = ('if f.name != "README.md"] if research.is_dir()', 'if True] if research.is_dir()')
C_SELF = ("        if rel == AUDIT_REL:\n            continue", "        if False:\n            continue")
expect("C", "temp generator without the README exclusion", c_drop_b("m-readme", C_README), "not reported unmapped")
expect("C", "temp generator counting the audit itself", c_drop_b("m-self", C_SELF), "not reported unmapped")
expect("C", "temp generator matching plugin names by prefix on the base root", c_base("m-prefix-base", C_PREFIX),
       "plugin-matrix")
_c_sx = c_root("stamp-x")
c_gen(_c_sx)
expect("C", "the base root's stamp expected at 2/3", c_stamp(_c_sx, "· plugins 2/3 mapped · docs 4"), "stamp ")

# ---------------------------------------------------------------- class E1: RT-hub pointer (33-22, EDGE-01)
E1_FILE = "troubleshooting/patterns/juce8-critical-patterns.md"
E1_HUB = "juce8-realtime-safety-traps.md"
E1_WHEN = "**When to read:**"
E1_TRAPS = ("setLatencySamples(", "getLatencySamples() const override", "processSamplesUp", "IIR::Filter<",
            "DryWetMixer<", "findVoiceToSteal")
E1_LINK_RE = re.compile(r"\]\(([^)#\s]*" + re.escape(E1_HUB) + r")[)#]")


def e1_diff(base, new, tag):
    """(additions, deletions, added lines) of new against base: git diff --no-index on two temp copies."""
    d = os.path.join(tmpd, "e1-diff-" + tag)
    os.makedirs(d, exist_ok=True)
    pa, pb = os.path.join(d, "a.md"), os.path.join(d, "b.md")
    for p, t in ((pa, base), (pb, new)):
        with open(p, "w", encoding="utf-8", newline="") as f:
            f.write(t)
    ns = git("diff", "--no-index", "--numstat", pa, pb)
    u = git("diff", "--no-index", "-U0", pa, pb)
    if ns.returncode not in (0, 1) or u.returncode not in (0, 1):
        return None
    adds = dels = 0
    for l in ns.stdout.splitlines():
        cells = l.split("\t")
        adds += int(cells[0])
        dels += int(cells[1])
    added, in_hunk = [], False
    for l in u.stdout.split("\n"):
        if l.startswith("@@"):
            in_hunk = True
        elif in_hunk and l.startswith("+"):
            added.append(l[1:])
    return adds, dels, added


def e1_probs(base, new, fdir, tag):
    """EDGE-01: one hub link, inserted after the **When to read:** line, additions only (<= 2), no trap token on
    an added line, link target exists relative to the file's directory fdir."""
    probs = []
    lines = new.split("\n")
    n = sum(1 for l in lines if E1_HUB in l)
    if n != 1:
        probs.append("hub link count %d lines, expected 1" % n)
    w = sum(1 for l in lines if l.startswith(E1_WHEN))
    if w != 1:
        probs.append("**When to read:** line count %d, expected 1" % w)
    d = e1_diff(base, new, tag)
    if d is None:
        probs.append("git diff --no-index failed")
    else:
        adds, dels, added = d
        if dels != 0 or adds > 2:
            probs.append("numstat %d %d, expected at most 2 additions and 0 deletions" % (adds, dels))
        for line in added:
            for tok in E1_TRAPS:
                if tok in line:
                    probs.append("trap token %r on an added line" % tok)
    hits = [k for k, l in enumerate(lines) if E1_HUB in l]
    if hits:
        prev = next((lines[k] for k in range(hits[0] - 1, -1, -1) if lines[k].strip()), "")
        if not prev.startswith(E1_WHEN):
            probs.append("pointer not after the **When to read:** line")
        m = E1_LINK_RE.search(lines[hits[0]])
        if not m or not os.path.isfile(os.path.normpath(os.path.join(fdir, m.group(1)))):
            probs.append("link target missing: " + (m.group(1) if m else "no markdown link to the hub"))
    return probs


if not controls_only:
    _e1_base = git("show", PIN + ":" + E1_FILE) if PIN else None
    if _e1_base is None or _e1_base.returncode != 0:
        fail("E1", "cannot read " + E1_FILE + " at the PIN")
    else:
        check("E1", "real tree: one hub pointer after **When to read:**, additions only (<= 2) against the PIN, no "
              "trap token, link resolves", e1_probs(_e1_base.stdout, read(E1_FILE),
                                                    os.path.dirname(os.path.join(root, E1_FILE)), "real"))
else:
    print("INFO E1 --controls-only: no real-tree pointer check")

# Controls on a scratch copy: a synthetic required-reading head and a temp root holding the hub.
_e1_root = os.path.join(tmpd, "e1-root")
write_file(_e1_root, "research/" + E1_HUB, "# hub\n")
_e1_dir = os.path.join(_e1_root, "troubleshooting/patterns")
os.makedirs(_e1_dir, exist_ok=True)
E1_BASE = "# T\n\n**Purpose:** p.\n\n**When to read:** Before code.\n\n---\n\n## 1. X\n\nbody\n"
E1_PTR = ("**Real-time safety:** audio-thread traps live in [research/" + E1_HUB + "](../../research/" + E1_HUB
          + "); they are not repeated here.")
E1_GOOD = E1_BASE.replace("Before code.\n", "Before code.\n\n" + E1_PTR + "\n")
expect("E1", "scratch copy with one pointer after **When to read:**", e1_probs(E1_BASE, E1_GOOD, _e1_dir, "good"), None)
for _k, _t in enumerate(E1_TRAPS):
    expect("E1", "pointer line carrying the trap token " + repr(_t),
           e1_probs(E1_BASE, E1_GOOD.replace(" they are not", " " + _t + " they are not"), _e1_dir, "trap%d" % _k),
           "trap token")
expect("E1", "a second pointer line", e1_probs(E1_BASE, E1_GOOD.replace("body\n", "body\n" + E1_PTR + "\n"), _e1_dir,
                                               "second"), "hub link count 2")
expect("E1", "pointer placed under ## 1. instead of after **When to read:**",
       e1_probs(E1_BASE, E1_BASE.replace("body\n", E1_PTR + "\nbody\n"), _e1_dir, "moved"), "not after")
expect("E1", "a base line deleted along with the insert",
       e1_probs(E1_BASE, E1_GOOD.replace("**Purpose:** p.\n\n", ""), _e1_dir, "del"), "numstat")
expect("E1", "three added lines", e1_probs(E1_BASE, E1_GOOD.replace(E1_PTR + "\n", E1_PTR + "\nmore\n"), _e1_dir,
                                           "three"), "numstat 3 0")
expect("E1", "link target absent from the scratch root",
       e1_probs(E1_BASE, E1_GOOD, os.path.join(tmpd, "e1-nohub", "troubleshooting/patterns"), "nohub"),
       "link target missing")

# ---------------------------------------------------------------- class E3: spike skill vs module and pin (33-22, EDGE-03)
E3_REF = ".claude/skills/spike-findings-VST-development/references/vst3-note-expression-dorico.md"
E3_SKILL = ".claude/skills/spike-findings-VST-development/SKILL.md"
E3_MODULE = "modules/tuning/note-expression"
E3_QUIRKS = "../../../../research/host-format-quirks.md#host-dorico-note-expression"
E3_VOICE = "../../../../research/voice-allocation-rt-safe-stealing.md"
E3_HOME = re.compile(r"/Users/|/home/[A-Za-z]")
E3_REF_PHRASES = ("within the NoteOn's block", "tuning applies at note-on", "mid-note NE change is dropped",
                  "juce_audio_processors_headless/utilities/", "scripts/check-juce-overrides.sh")
E3_SKILL_PHRASES = ("vendored/JUCE-overrides/modules/", "scripts/check-juce-overrides.sh", E3_MODULE)


def e3_probs(ref_text, skill_text, troot):
    """EDGE-03 on the spike reference and SKILL.md, links resolved under the tree root troot."""
    probs = []
    for name, text in (("reference", ref_text), ("SKILL.md", skill_text)):
        for k, line in enumerate(text.split("\n"), 1):
            low = line.lower()
            if E3_HOME.search(line):
                probs.append("%s:%d absolute home path" % (name, k))
            if "8.0.4" in line and "historical" not in low:
                probs.append("%s:%d 8.0.4 without historical" % (name, k))
            if "persistent" in low and "noteid" in low and "not built" not in low:
                probs.append("%s:%d persistent noteId map not marked not built" % (name, k))
    for ph in E3_REF_PHRASES:
        if ph not in ref_text:
            probs.append("reference lacks " + repr(ph))
    for ph in E3_SKILL_PHRASES:
        if ph not in skill_text:
            probs.append("SKILL.md lacks " + repr(ph))
    if E3_MODULE not in ref_text:
        probs.append("module path " + E3_MODULE + " missing from the reference")
    elif not os.path.isfile(os.path.join(troot, E3_MODULE, "module.yaml")):
        probs.append("module path " + E3_MODULE + " does not resolve")
    ref_dir = os.path.join(troot, os.path.dirname(E3_REF))
    for tgt in (E3_QUIRKS, E3_VOICE):
        if "](" + tgt + ")" not in ref_text:
            probs.append("link missing: " + tgt)
            continue
        path, _, frag = tgt.partition("#")
        full = os.path.normpath(os.path.join(ref_dir, path))
        if not os.path.isfile(full):
            probs.append("link target missing: " + tgt)
        elif frag and ('<a id="' + frag + '"></a>') not in read(full):
            probs.append("anchor missing: " + tgt)
    return probs


if not controls_only:
    check("E3", "real tree: no home path, 8.0.4 only on historical lines, persistent map marked not built, module "
          "path and both research links resolve", e3_probs(read(E3_REF), read(E3_SKILL), root))
else:
    print("INFO E3 --controls-only: no real-tree spike skill check")

# Controls: a synthetic good pair on a temp root, single-line breaks of it, and the PIN version of the reference.
_e3_root = os.path.join(tmpd, "e3-root")
write_file(_e3_root, "research/host-format-quirks.md", '# Q\n\n<a id="host-dorico-note-expression"></a>\n### D\n')
write_file(_e3_root, "research/voice-allocation-rt-safe-stealing.md", "# V\n")
write_file(_e3_root, E3_MODULE + "/module.yaml", "version: 1.1.2\n")
E3_GOOD_REF = ("# R\n\nJUCE 8.0.4 at spike time (historical).\n\nOverride at `vendored/JUCE-overrides/modules/"
               "juce_audio_processors_headless/utilities/`, checked by `scripts/check-juce-overrides.sh`.\n\n"
               "The spike recommended a persistent `noteId -> voice` map (not built): the module `" + E3_MODULE
               + "` correlates noteId to pitch within the NoteOn's block only, tuning applies at note-on, and a live "
               "mid-note NE change is dropped. See [q](" + E3_QUIRKS + ") and [v](" + E3_VOICE + ").\n")
E3_GOOD_SKILL = ("# S\n\n| a | JUCE 8.0.4 (historical) | `vendored/JUCE-overrides/modules/` + "
                 "`scripts/check-juce-overrides.sh`; module `" + E3_MODULE + "` |\n")
expect("E3", "synthetic reference and SKILL.md on a temp root", e3_probs(E3_GOOD_REF, E3_GOOD_SKILL, _e3_root), None)
expect("E3", "an unmarked 8.0.4 line in the reference",
       e3_probs(E3_GOOD_REF + "\nValidated on JUCE 8.0.4.\n", E3_GOOD_SKILL, _e3_root), "8.0.4 without historical")
expect("E3", "an unmarked 8.0.4 line in SKILL.md",
       e3_probs(E3_GOOD_REF, E3_GOOD_SKILL + "JUCE 8.0.4 drops them.\n", _e3_root), "SKILL.md:4 8.0.4 without")
expect("E3", "a home-directory path in SKILL.md",
       e3_probs(E3_GOOD_REF, E3_GOOD_SKILL + "grep /Users/someone/JUCE/modules/\n", _e3_root), "absolute home path")
expect("E3", "a persistent noteId map line without not built",
       e3_probs(E3_GOOD_REF.replace(" (not built)", ""), E3_GOOD_SKILL, _e3_root), "not marked not built")
expect("E3", "the same-block statement removed",
       e3_probs(E3_GOOD_REF.replace("within the NoteOn's block", "across blocks"), E3_GOOD_SKILL, _e3_root),
       "within the NoteOn's block")
expect("E3", "SKILL.md without the provenance script",
       e3_probs(E3_GOOD_REF, E3_GOOD_SKILL.replace("scripts/check-juce-overrides.sh", "x.sh"), _e3_root),
       "SKILL.md lacks 'scripts/check-juce-overrides.sh'")
expect("E3", "the quirks link dropped", e3_probs(E3_GOOD_REF.replace("[q](" + E3_QUIRKS + ")", "q"), E3_GOOD_SKILL,
                                                _e3_root), "link missing: " + E3_QUIRKS)
expect("E3", "links and module checked on a root without research/ or the module",
       e3_probs(E3_GOOD_REF, E3_GOOD_SKILL, os.path.join(tmpd, "e3-empty")), "link target missing")
expect("E3", "the module absent from the root", e3_probs(E3_GOOD_REF, E3_GOOD_SKILL, os.path.join(tmpd, "e3-empty")),
       "does not resolve")
_e3_q = os.path.join(tmpd, "e3-noanchor")
shutil.copytree(_e3_root, _e3_q)
write_file(_e3_q, "research/host-format-quirks.md", "# Q\n")
expect("E3", "the quirks target without its anchor", e3_probs(E3_GOOD_REF, E3_GOOD_SKILL, _e3_q), "anchor missing")
_e3_pin = git("show", PIN + ":" + E3_REF) if PIN else None
if _e3_pin is None or _e3_pin.returncode != 0:
    fail("E3", "cannot read " + E3_REF + " at the PIN")
else:
    _e3_pp = e3_probs(_e3_pin.stdout, E3_GOOD_SKILL, _e3_root)
    expect("E3", "the PIN version of the reference (unmarked 8.0.4)", _e3_pp, "8.0.4 without historical")
    expect("E3", "the PIN version of the reference (home path)", _e3_pp, "absolute home path")
    expect("E3", "the PIN version of the reference (persistent map)", _e3_pp, "not marked not built")

footer()
PY

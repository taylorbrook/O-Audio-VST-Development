#!/usr/bin/env bash
# Phase 32 (Infrastructure Docs) test script (32 D-27, D-28, D-29, D-30).
# SKELETON (32-01): flags, constants, helpers, A1, A9, the CR-01 isolation case and the A1 / A9 controls.
# Plan 32-02 adds A2-A8, the full synthetic docs and the mutation sweep.
#
# Usage:
#   bash .claude/scripts/tests/test-phase32-infra-docs.sh                        # all six docs + phase invariants + controls
#   bash .claude/scripts/tests/test-phase32-infra-docs.sh --doc research/<f>.md  # one doc + phase invariants + controls
#   flags: --allow-unstamped (skip the last_verified / juce_version presence checks; a present juce_version must
#                             still equal the pin)
#          --skip-length     (skip the line-count bounds)
#          --partial-map     (the INFRA-02 census-coverage problem becomes an INFO line; for the 32-04 tracer)
#          --controls-only   (positive and negative controls and the CR-01 isolation case only: no real-doc case,
#                             no real git log scan; PD-16)
#
# WHAT IT CLAIMS (PIN and Pinned date read from 32-MANIFEST.md; planner decisions PD-1..PD-16 of 32-01-PLAN.md):
#   A1 frontmatter: the doc exists and parses; domain, type and status current per the manifest Docs table (D-01);
#      summary present; INFRA-03 and INFRA-05 carry juce_version == .github/juce-version.txt (absent allowed only
#      with --allow-unstamped), the other four carry no juce_version (D-03); last_verified present (unless
#      --allow-unstamped); every plugins entry is a PLUGINS.md name.
#   A2 shape (32-02): line bounds, Sources first and its PD-2 table, the PD-4 tails, the PD-12 As Built table,
#      no line-number citation, no decision id.
#   A3 doc content (32-02): INFRA-01 no workflow step in a fence; as-of stamps (PD-13); INFRA-02 gate map against
#      the manifest census (PD-9); INFRA-05 Verdict and migration-cost table; INFRA-06 stub callout, census and
#      probe section.
#   A4 secrets (32-02): no team-ID shape, signing-identity string or email shape (PD-14).
#   A5 externals (32-02): external-row counts, URL fetch dates inside the pin..today window, body URLs in Sources.
#   A6 required citations (32-02): the PD-11 tokens.
#   A7 memory (32-02): every cited slug resolves; no 8-word run shared with a cited memory file (PD-10).
#   A8 links (32-02): link targets exist, hub anchors are registered, sibling links carry no fragment (PD-8).
#   A9 commit scope: no `<type>(32[-NN]):` commit in PIN..HEAD (files listed with git show --name-only
#      --no-renames) touches plugins/, modules/, .github/, agent memory, the compaction snapshot, state.json,
#      frontmatter-issues.txt, the paper or a gate-report.json, or any research/*.md other than the six; full mode
#      also needs, for each doc on disk, one such commit whose file list is exactly that doc. Both modes:
#      `git log PIN..HEAD` must exit 0, and 0 phase commits while any of the six docs exists on disk is a FAIL.
#   Controls: POSCTL proves one synthetic stamped doc per requirement passes every class (32-01: A1 only). Each
#   NEGCTL mutates a synthetic doc (never a real one) and passes only when the mutation adds a problem new to it
#   (doc line numbers normalised) that contains the control's expected substring; a mutation that leaves the text
#   unchanged is itself a FAIL. The A9 extraction is exercised on a real rename commit in a temp repo, under an
#   injected GIT_DIR / GIT_INDEX_FILE / GIT_WORK_TREE pointing at a decoy repo (CR-01), with three detector
#   controls proving the isolation case can fail.
#
# WHAT IT DOES NOT CLAIM
#   * Content correctness: whether a statement matches the shipped code is the claim-check's job (doc_protocol
#     D8), not this script's.
#   * That a doc read its sources at PIN: a Sources path is checked to exist at PIN, not that the doc read it there.
#   * Workflow-step restatement outside fences (prose paraphrase of a workflow is judged by review).
#
# Temp files live only under tempfile.mkdtemp() and are removed at exit.
# Read-only on the tree, also under an inherited GIT_DIR / GIT_INDEX_FILE / GIT_WORK_TREE: every git call runs
# with GIT_* removed, and the temp repo's isolation is asserted against a decoy (CR-01).
# stdlib + PyYAML; no network. Exit 0 = no FAIL, 1 = a FAIL, 2 = usage error.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../.." && pwd)"
cd "$ROOT" || exit 1
exec python3 -I - "$ROOT" "$@" <<'PY'
import atexit, contextlib, hashlib, os, re, shutil, subprocess, sys, tempfile, time
import yaml

root = sys.argv[1]
os.chdir(root)
args = sys.argv[2:]
PD = ".planning/phases/32-infrastructure-docs"

fails = 0
skips = 0


def case(name, probs):
    global fails
    if probs:
        fails += 1
        print("FAIL " + name + "  " + str(probs)[:600])
    else:
        print("PASS " + name)


def norm_problem(p):
    """Doc line numbers removed, so a problem shifted by a mutation is not counted as new."""
    return re.sub(r"doc line \d+", "doc line N", p)


def negctl(name, base_probs, mut_probs, expect):
    """Detected = the mutated copy has a problem, new to it after line-number normalisation, containing expect."""
    global fails
    base_n = {norm_problem(p) for p in base_probs}
    new = [p for p in mut_probs if norm_problem(p) not in base_n]
    if any(expect in p for p in new):
        print("PASS NEGCTL " + name)
    else:
        fails += 1
        print("FAIL NEGCTL " + name + "  expected a new problem containing " + repr(expect) + "; new problems: "
              + str(new)[:300])


def posctl(name, probs):
    global fails
    if probs:
        fails += 1
        print("FAIL POSCTL " + name + "  " + str(probs)[:600])
    else:
        print("PASS POSCTL " + name)


def not_applied(name):
    global fails
    fails += 1
    print("FAIL NEGCTL " + name + "  mutation not applied")


def skip(name, reason):
    global skips
    skips += 1
    print("SKIP " + name + "  " + reason)


def usage(msg):
    print("usage: test-phase32-infra-docs.sh [--doc research/<file>.md] [--allow-unstamped] [--skip-length] "
          "[--partial-map] [--controls-only]  (" + msg + ")", file=sys.stderr)
    sys.exit(2)


def read(p):
    with open(p, encoding="utf-8") as f:
        return f.read()


def clean_git_env():
    """The environment minus every GIT_* variable, read afresh on each call (CR-01)."""
    return {k: v for k, v in os.environ.items() if not k.startswith("GIT_")}


def git(*a):
    return subprocess.run(["git"] + list(a), capture_output=True, text=True, env=clean_git_env())


def footer():
    print(("PASS (%d skipped)" % skips) if fails == 0 else ("FAILED: %d assertion(s) (%d skipped)" % (fails, skips)))
    sys.exit(1 if fails else 0)


tmpd = tempfile.mkdtemp()
atexit.register(shutil.rmtree, tmpd, True)

# ---------------------------------------------------------------- constants


def _mem(slug):
    return "(memory: \x60" + slug + "\x60)"


# PD-11 required citations (substring anywhere in the doc).
_TOK_01 = [".github/workflows/build-and-release.yml", ".github/workflows/ci-tests.yml",
           ".github/workflows/ui-static-gates.yml", ".github/juce-version.txt", "CLAUDE.md",
           ".claude/commands/publish.md", ".claude/skills/plugin-publishing/SKILL.md",
           "agpl-licensing-dependencies.md#lic-juce-security-releases"] + [_mem(s) for s in (
    "pattern_release_tag_format_must_match_ci_glob", "pattern_release_tag_must_be_plugin_first_or_ci_never_fires",
    "pattern_ci_macos14_runner_retired", "pattern_apple_signing_secrets_new_repo_ladder",
    "pattern_ci_step_if_chain_skips_an_independent_check", "pattern_release_ci_configures_all_siblings_fetchcontent",
    "pattern_release_notes_extract_only_the_tagged_version",
    "pattern_changelog_heading_must_be_bracket_form_and_partial_fix_is_worse", "pattern_ci_pluginval10_catches_latent_nan",
    "project_no_unit_test_framework_ci_never_runs_tests", "pattern_absolute_slack_threshold_is_not_runner_portable",
    "pattern_one_shot_latency_ratio_does_not_cancel_runner_load", "feedback_never_tag_unless_publish")]
_TOK_02 = ["| Gate type | Rule | Memory | Enforced by |", "manual / plan-level", "scripts/check-ui-labels.js",
           "scripts/check-i18n.js", "scripts/i18n-fr-lint.js", ".github/workflows/ui-static-gates.yml",
           ".claude/scripts/check-research-corpus.sh"] + [_mem(s) for s in (
    "index_testing_render_harness_patterns", "index_dsp_gate_design", "index_ui_gates_and_probes",
    "index_audit_meta_and_criteria_traps", "pattern_new_lint_zero_must_agree_with_independent_scan")]
_TOK_03 = ["modules/persistence/preset-manager/README.md", "modules/persistence/preset-manager/module.yaml",
           "modules/persistence/preset-manager/cpp/OuariconPresetManager.h",
           "modules/persistence/preset-manager/js/preset-manager.js", "modules/juce_data_structures/values/juce_ValueTree.h",
           "agpl-licensing-dependencies.md#lic-juce-security-releases"] + [_mem(s) for s in (
    "project_preset_manager_v102_rollout", "critical_preset_manager_stale_customstate_child",
    "pattern_preset_migration_per_param_version_gate", "critical_apvts_denormalised_vs_preset_normalised",
    "critical_valuetree_xml_roundtrip_loses_type", "pattern_factory_preset_normalized_ignores_skew",
    "pattern_stepped_range_snap_makes_zero_default_inexact", "critical_juce_getlargeintvalue_clamps_unsigned_64",
    "pattern_preset_apply_needs_reset_to_defaults", "pattern_preset_load_passes_through_defaults_page_hooks",
    "pattern_webview_one_shot_state_push_stale_on_preset_load", "pattern_asyncupdater_guard_flag_needs_cancel",
    "pattern_savepresettofile_has_no_factory_guard", "pattern_preset_name_slash_becomes_underscore",
    "critical_preset_name_slash_path_separator", "pattern_factory_bank_sentinel_makes_preset_gates_read_stale_bank",
    "pattern_grouping_preset_dropdown_breaks_prev_next", "pattern_fork_review_drift_label_can_hide_local_fix")]
_TOK_04 = ["](i18n-zh-hans-localization.md", "scripts/i18n-fr-lint.js", "scripts/i18n-fr-glossary.js",
           "scripts/check-i18n.js", "scripts/check-ui-labels.js", ".github/workflows/ui-static-gates.yml",
           "export const LANGUAGES"] + [_mem(s) for s in (
    "project_i18n_fr_lint_and_glossary", "pattern_parallel_localizers_need_glossary_first",
    "pattern_appearance_none_select_exposes_caption_width", "pattern_language_width_pins_content_sized_boxes_move",
    "pattern_scrollwidth_fit_gate_misses_wrapped_caption",
    "pattern_composed_readout_needs_setlabel_tokens_and_tour_row_budget",
    "pattern_i18n_canon_region_is_drift_gated_wrap_applyi18n", "pattern_readout_node_is_never_localized_third_arm",
    "pattern_i18n_states_new_state_goes_last", "pattern_ui_labels_gate_blind_to_width_pinned_data_i18n",
    "pattern_check_i18n_served_set_drops_cmake_source_dir_modules",
    "pattern_check_i18n_rule8_fails_stage1_placeholder_editor", "pattern_term_swap_sheet_misses_agreement_dependents")]
_TOK_05 = ["vendored/JUCE-overrides/MANIFEST.txt", "modules/tuning/note-expression/README.md",
           ".claude/skills/spike-findings-VST-development/SKILL.md", ".planning/research/STACK.md",
           ".github/juce-version.txt", "agpl-licensing-dependencies.md#lic-",
           "juce8-realtime-safety-traps.md#rt-stock-synthesiser",
           _mem("pattern_note_expression_module_same_block_pitch_keyed")]
_TOK_06 = ["modules/juce_gui_extra/misc/juce_WebBrowserComponent.h",
           "modules/juce_gui_basics/accessibility/juce_AccessibilityHandler.h"]

# (req, file, domain, type, juce, gate_lo, target_hi, ext_min, ext_max, tail, required_tokens)
#   manifest ## Docs rows (D-01, D-03, D-04), PD-3 externals, PD-4 tails, PD-11 tokens; gate_hi is 600 for all six.
DOCS = [
    ("INFRA-01", "research/ci-signing-notarization.md", "ci", "reference", False, 150, 450, 0, 0, [], _TOK_01),
    ("INFRA-02", "research/test-gate-map.md", "testing", "reference", False, 150, 450, 0, 0, [], _TOK_02),
    ("INFRA-03", "research/preset-state-migration.md", "architecture", "reference", True, 150, 450, 0, 0,
     ["As Built"], _TOK_03),
    ("INFRA-04", "research/i18n-fr-localization.md", "i18n", "reference", False, 150, 450, 0, 0, ["As Built"], _TOK_04),
    ("INFRA-05", "research/juce9-clap-evaluation.md", "architecture", "research", True, 150, 450, 1, 4, ["Verdict"],
     _TOK_05),
    ("INFRA-06", "research/accessibility-webview-editors.md", "accessibility", "research", False, 80, 250, 1, 4,
     ["Open questions", "Next step: VoiceOver / Narrator probe"], _TOK_06),
]
GATE_HI = 600
BY_REQ = {d[0]: d for d in DOCS}
BY_FILE = {d[1]: d for d in DOCS}
SIX = [d[1] for d in DOCS]
SRC_HEADER = "| Path | Role |"
REPO_ROLES = {"enforcing file", "script", "workflow", "module", "shipped code", "CHANGELOG", "cmake", "skill", "command",
              "planning doc", "research doc"}                                       # PD-2
NONREPO_ROLES = {"memory slug", "external", "JUCE 8.0.15 source"}
AB_HEADER = "| Subject | Status | Shipped | Divergence from this doc | Where it lives | Open items |"
AB_STATUS = {"shipped", "shipped as written", "shipped differently", "not built"}   # PD-12
GATE_HEADER = "| Gate type | Rule | Memory | Enforced by |"
MANUAL = "manual / plan-level"
COST_HEADER = "| Risk surface | Count at PIN | Token (git grep) | Migration note |"
CENSUS_HEADER = "| Attribute | Token (git grep) | Suite total | Plugins with any | Min per plugin | Max per plugin |"
# PD-5: the primary blockquote form and the D-24 fallback, nothing else.
STUB_RE = re.compile(r"^(?:> \*\*Stub\*\* — current state and open questions only; no assistive-technology testing "
                     r"has been run\.|\*\*Stub: current state and open questions only; no assistive-technology testing "
                     r"has been run\.\*\*)$")
# PD-14 secrets. The identity prefix is assembled from two halves so this file never holds the whole string.
TEAMID_RE = re.compile(r"(?<![A-Za-z0-9_])(?=[A-Z0-9]{10}(?![A-Za-z0-9_]))(?=[A-Z]*\d)(?=\d*[A-Z])[A-Z0-9]{10}"
                       r"(?![A-Za-z0-9_])")
DEVID_RE = re.compile(re.escape("Developer ID " + "Application:"), re.I)
EMAIL_RE = re.compile(r"[A-Za-z0-9._%+-]+@[A-Za-z0-9-]+(?:\.[A-Za-z0-9-]+)*\.[A-Za-z]{2,}")
WF_STEP_RE = re.compile(r"^\s*(?:-\s+)?(?:uses|run|runs-on|steps|with|env):")
MEM_CELL_RE = re.compile(r"(?:^\(memory: \x60[A-Za-z0-9][A-Za-z0-9_-]*\x60\)$)")
MEM_CITE_RE = re.compile(r"\(memory: \x60([A-Za-z0-9][A-Za-z0-9_-]*)\x60\)")
DECISION_RE = re.compile(r"(?<![\w-])[DQ]-\d+\b")
# Phase 30 review IN-07: Foo.h:120, Foo.h:L120, Foo.h#L120, Foo.h line 120, Foo.h, line 120, (l. 120).
# A bare "line 64" with no file name before it is not a citation.
LINECITE_RE = re.compile(r"[\w./-]+\.[A-Za-z][A-Za-z0-9]{0,5}(?::L?\d+\b|#L\d+\b|\x60?,?[ \t]+lines?[ \t]+\d+\b)"
                         r"|\(l{1,2}\.[ \t]*\d+")
PHASE_SUBJ_RE = re.compile(r"^\w+\(32(-\d{2})?\):")
URL_RE = re.compile(r"https?://")
FETCH_RE = re.compile(r"fetched (\d{4}-\d{2}-\d{2})")
BODY_URL_RE = re.compile(r"https?://[^\s)\]>|]+")
MDLINK_RE = re.compile(r"\]\(([^)\s]+)\)")
MEMDIR = os.path.expanduser("~/.claude/projects/" + root.replace("/", "-") + "/memory")   # never printed
NGRAM = 8
HUBS = {"juce8-realtime-safety-traps.md", "agpl-licensing-dependencies.md", "host-format-quirks.md"}
HUB_ANCHORS = {h: (set(re.findall(r'<a id="([^"]+)"', read("research/" + h))) if os.path.isfile("research/" + h)
                   else set()) for h in HUBS}
TODAY = time.strftime("%Y-%m-%d")

# ---------------------------------------------------------------- CLI
mode_doc = None
allow_unstamped = False
skip_length = False
partial_map = False
controls_only = False
i = 0
while i < len(args):
    a = args[i]
    if a == "--doc":
        if i + 1 >= len(args):
            usage("--doc needs a path")
        mode_doc = args[i + 1]
        i += 2
        continue
    if a == "--allow-unstamped":
        allow_unstamped = True
    elif a == "--skip-length":
        skip_length = True
    elif a == "--partial-map":
        partial_map = True
    elif a == "--controls-only":
        controls_only = True
    else:
        usage("unknown argument: " + a)
    i += 1
if mode_doc is not None:
    mode_doc = mode_doc[2:] if mode_doc.startswith("./") else mode_doc
    if mode_doc not in BY_FILE:
        usage(mode_doc + " is not one of the six Phase 32 docs")
full = mode_doc is None and not controls_only

# ---------------------------------------------------------------- PIN and shared facts
try:
    man = read(PD + "/32-MANIFEST.md")
    PIN = re.search(r"(?m)^PIN: \x60([0-9a-f]{12})\x60$", man).group(1)
    PIN_DATE = re.search(r"(?m)^Pinned (\d{4}-\d{2}-\d{2}) ", man).group(1)
except Exception as e:  # noqa: BLE001 - any failure here means no PIN
    case("PIN parsed from 32-MANIFEST.md", ["no line PIN: `<12 hex>` or Pinned <date> in " + PD + "/32-MANIFEST.md ("
                                            + type(e).__name__ + ")"])
    footer()
print("INFO PIN " + PIN + " pinned " + PIN_DATE)
JUCE_PIN = read(".github/juce-version.txt").strip()
PLUGIN_NAMES = []
for line in read("PLUGINS.md").splitlines():
    if line.startswith("| O-"):
        PLUGIN_NAMES.append(line.split("|")[1].strip())
# PD-13 as-of stamp on a volatile fact.
ASOF_RE = re.compile(r"(?i)as of \x60" + re.escape(PIN) + r"\x60 \(\d{4}-\d{2}-\d{2}\)")
_resolve_cache = {}


def resolves(path):
    if path not in _resolve_cache:
        _resolve_cache[path] = subprocess.run(["git", "cat-file", "-e", PIN + ":" + path],
                                              stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                                              env=clean_git_env()).returncode == 0
    return _resolve_cache[path]


# ---------------------------------------------------------------- parsing helpers
FENCE_RE = re.compile(r"^ {0,3}(`{3,}|~{3,})")


def split_fm(text):
    m = re.match(r"---\n(.*?)\n---\n", text, re.S)
    if not m:
        return None, text
    try:
        fm = yaml.safe_load(m.group(1))
    except yaml.YAMLError:
        fm = None
    return (fm if isinstance(fm, dict) else None), text[m.end():]


def sections(body):
    """(preamble, [(heading, content)]) for `## ` headings outside fences."""
    pre, secs, cur = [], [], None
    closer = None
    for line in body.split("\n"):
        heading = None
        if closer is not None:
            if closer.match(line):
                closer = None
        else:
            m = FENCE_RE.match(line)
            if m:
                run = m.group(1)
                closer = re.compile(r"^ {0,3}" + re.escape(run[0]) + "{" + str(len(run)) + ",}\\s*$")
            else:
                h = re.match(r"^## (.+?)\s*$", line)
                if h:
                    heading = h.group(1)
        if heading is not None:
            cur = [heading, []]
            secs.append(cur)
        elif cur is None:
            pre.append(line)
        else:
            cur[1].append(line)
    return "\n".join(pre), [(h, "\n".join(c)) for h, c in secs]


def section(secs, name):
    for h, c in secs:
        if h == name:
            return c
    return None


def table(content, header):
    """Data rows (lists of cells) of the table whose header line is exactly header, else None."""
    lines = content.split("\n")
    for k, line in enumerate(lines):
        if line.strip() == header:
            rows = []
            for l in lines[k + 2:]:
                if not l.strip().startswith("|"):
                    break
                rows.append([c.strip() for c in l.strip().strip("|").split("|")])
            return rows
    return None


def nonfence_lines(text):
    closer = None
    for k, line in enumerate(text.split("\n"), 1):
        if closer is not None:
            if closer.match(line):
                closer = None
            continue
        m = FENCE_RE.match(line)
        if m:
            run = m.group(1)
            closer = re.compile(r"^ {0,3}" + re.escape(run[0]) + "{" + str(len(run)) + ",}\\s*$")
            continue
        yield k, line


def strip_paren(role):
    return re.sub(r"\s*\([^)]*\)\s*$", "", role).strip()


def src_rows(text):
    _, body = split_fm(text)
    _, secs = sections(body)
    src = section(secs, "Sources")
    return table(src, SRC_HEADER) if src is not None else None


# ---------------------------------------------------------------- assertion classes
def a1(text, req, unstamped):
    _, _, domain, dtype, juce, _, _, _, _, _, _ = BY_REQ[req]
    p = []
    fm, _ = split_fm(text)
    if fm is None:
        return ["frontmatter missing or not YAML"]
    if fm.get("domain") != domain:
        p.append("domain is not " + domain)
    if fm.get("type") != dtype:
        p.append("type is not " + dtype)
    if fm.get("status") != "current":
        p.append("status is not current")
    if not fm.get("summary"):
        p.append("summary missing")
    if juce and (("juce_version" in fm and str(fm.get("juce_version")) != JUCE_PIN) or ("juce_version" not in fm and not unstamped)):
        p.append("juce_version missing or not " + JUCE_PIN)
    if not juce and "juce_version" in fm:
        p.append("juce_version present on a doc that makes no JUCE claims (D-03)")
    if not unstamped and not fm.get("last_verified"):
        p.append("last_verified missing")
    pl = fm.get("plugins")
    for n in (pl if isinstance(pl, list) else [] if pl is None else [pl]):
        if n not in PLUGIN_NAMES:
            p.append("not a PLUGINS.md name: " + str(n))
    return p


def commit_files(repo, sha):
    """Files a commit touches; --no-renames lists both sides of a rename."""
    out = subprocess.run(["git", "-C", repo, "show", "--name-only", "--no-renames", "--format=", sha],
                         capture_output=True, text=True, env=clean_git_env()).stdout
    return [f for f in out.splitlines() if f]


def a9(commits, docs_on_disk, full_mode):
    """commits: list of (sha, subject, [files]); only subjects matching PHASE_SUBJ_RE are phase commits."""
    p = []
    banned_exact = {".claude/compaction-snapshot.md", ".planning/state.json", ".claude/frontmatter-issues.txt"}
    phase = [c for c in commits if PHASE_SUBJ_RE.match(c[1])]
    for sha, subj, files in phase:
        for f in files:
            if (f.startswith(("plugins/", "modules/", ".github/", ".claude/agent-memory/")) or f in banned_exact
                    or f.endswith(("nielsen-dafx26.txt", "gate-report.json"))):
                p.append("%s %s touches %s" % (sha[:8], subj.split(":")[0], f))
            elif f.startswith("research/") and f.endswith(".md") and f not in SIX:
                p.append("%s %s edits a research doc outside the six: %s" % (sha[:8], subj.split(":")[0], f))
    if full_mode:
        for d in docs_on_disk:
            if not any(files == [d] for _, _, files in phase):
                p.append("no phase commit holds exactly " + d)
    return p


def a9_log(rc, err, n_phase, n_docs):
    """A failing git log, or 0 phase commits while any of the six docs exists, is a FAIL (both modes)."""
    p = []
    if rc != 0:
        p.append("git log " + PIN + "..HEAD failed (exit %d): %s" % (rc, err.strip()[:300]))
    elif n_docs > 0 and n_phase == 0:
        p.append("0 phase commits while %d of the six docs exist on disk" % n_docs)
    return p


# ---------------------------------------------------------------- per-doc cases
LATER = ("A2 shape", "A3 content", "A4 secrets", "A5 externals", "A6 required citations", "A7 memory", "A8 links")
texts = {}
if controls_only:
    print("INFO --controls-only: no real-doc case, no real git log scan")
else:
    selected = [BY_FILE[mode_doc]] if mode_doc else DOCS
    for d in selected:
        req, file = d[0], d[1]
        if not os.path.isfile(file):
            case("A1 " + file, ["missing file"])
            for cls in LATER:
                skip(cls + " " + file, "missing file")
            continue
        t = read(file)
        texts[req] = t
        case("A1 " + file, a1(t, req, allow_unstamped))

# ---------------------------------------------------------------- phase invariants
if not controls_only:
    commits = []
    glog = git("log", "--format=%H%x09%s", PIN + "..HEAD")
    if glog.returncode == 0:
        for line in glog.stdout.splitlines():
            sha, _, subj = line.partition("\t")
            if PHASE_SUBJ_RE.match(subj):
                commits.append((sha, subj, commit_files(".", sha)))
    print("INFO A9 %d phase commit(s) in %s..HEAD" % (len(commits), PIN))
    n_docs_on_disk = sum(1 for d in SIX if os.path.isfile(d))
    case("A9 git log and phase-commit presence", a9_log(glog.returncode, glog.stderr, len(commits), n_docs_on_disk))
    on_disk = [d for d in SIX if os.path.isfile(d)] if full else []
    case("A9 commit scope", a9(commits, on_disk, full))
    if full:
        for d in SIX:
            if not os.path.isfile(d):
                skip("A9 one-file commit " + d, "missing file (A1 fails it)")


# ---------------------------------------------------------------- positive controls
def synthetic(req):
    """A stamped doc of req that must pass every assertion class (32-01: frontmatter and H1 only; 32-02 completes it)."""
    _, _, domain, dtype, juce, _, _, _, _, _, _ = BY_REQ[req]
    L = ["---",
         'title: "Synthetic positive control ' + req + '"',
         "created: " + PIN_DATE,
         "last_verified: " + PIN_DATE]
    if juce:
        L.append('juce_version: "' + JUCE_PIN + '"')
    L += ['summary: "Synthetic doc built in memory by the Phase 32 gate to prove every assertion can pass."',
          "domain: " + domain, "type: " + dtype,
          "keywords: [synthetic, positive-control, test]",
          "stages: [2]", "agents: [research]", "status: current",
          "plugins: [O-Comp]",
          "---", "",
          "# Synthetic positive control " + req, ""]
    return "\n".join(L) + "\n"


SYN = {r: synthetic(r) for r in BY_REQ}
for req in BY_REQ:
    posctl("synthetic %s doc (stamped) passes A1" % req, a1(SYN[req], req, False))
posctl("A9 non-phase commit ignored", a9([("a" * 40, "docs(31-18): x", ["plugins/X"])], [], False))


# ---------------------------------------------------------------- negative controls (always on synthetic docs)
def mutate_fm(text, fn):
    """Apply fn to the parsed frontmatter dict; return text unchanged when fn changes nothing."""
    m = re.match(r"---\n(.*?)\n---\n", text, re.S)
    if not m:
        return text
    fm = yaml.safe_load(m.group(1))
    if not isinstance(fm, dict):
        return text
    before = yaml.safe_dump(fm, sort_keys=False)
    fn(fm)
    after = yaml.safe_dump(fm, sort_keys=False, default_flow_style=None, allow_unicode=True)
    if yaml.safe_dump(fm, sort_keys=False) == before:
        return text
    return "---\n" + after.rstrip("\n") + "\n---\n" + text[m.end():]


def _set(k, v):
    def f(fm):
        fm[k] = v
    return f


def _del(k):
    def f(fm):
        fm.pop(k, None)
    return f


def run_neg(name, base, mutate, check, expect):
    """Mutate base and require a new problem containing expect; an unchanged text is itself a FAIL."""
    m = mutate(base)
    if m == base:
        not_applied(name)
        return
    negctl(name, check(base), check(m), expect)


# ---- table and section mutation helpers for 32-02 (all return the text unchanged when they find nothing to change)
def into_section(text, heading, line):
    m = re.search(r"(?m)^## " + re.escape(heading) + r"\s*$", text)
    if not m:
        return text
    return text[:m.end()] + "\n\n" + line + "\n" + text[m.end():]


def _table_span(lines, header):
    """(first data-row index, end index) of the table whose header line is exactly header, else None."""
    for k, l in enumerate(lines):
        if l.strip() == header and k + 1 < len(lines) and lines[k + 1].strip().startswith("|"):
            e = k + 2
            while e < len(lines) and lines[e].strip().startswith("|"):
                e += 1
            return k + 2, e
    return None


def _cells(l):
    return [c.strip() for c in l.strip().strip("|").split("|")]


def _row(cells):
    return "| " + " | ".join(cells) + " |"


def insert_row(text, header, row):
    lines = text.split("\n")
    sp = _table_span(lines, header)
    if sp is None:
        return text
    lines.insert(sp[0], row)
    return "\n".join(lines)


def mutate_row(text, header, pred, fn):
    lines = text.split("\n")
    sp = _table_span(lines, header)
    if sp is None:
        return text
    for k in range(sp[0], sp[1]):
        c = _cells(lines[k])
        if pred(c):
            lines[k] = _row(fn(c))
            return "\n".join(lines)
    return text


def drop_rows(text, header, pred):
    lines = text.split("\n")
    sp = _table_span(lines, header)
    if sp is None:
        return text
    kept = [l for l in lines[sp[0]:sp[1]] if not pred(_cells(l))]
    return "\n".join(lines[:sp[0]] + kept + lines[sp[1]:])


def _a1(req):
    return lambda t: a1(t, req, False)


neg_a1 = [
    ("A1 frontmatter removed", "INFRA-01", lambda t: re.sub(r"\A---\n.*?\n---\n", "", t, flags=re.S),
     "frontmatter missing or not YAML"),
    ("A1 domain -> tooling", "INFRA-01", lambda t: mutate_fm(t, _set("domain", "tooling")), "domain is not"),
    ("A1 type -> reference", "INFRA-05", lambda t: mutate_fm(t, _set("type", "reference")), "type is not"),
    ("A1 status -> stale", "INFRA-04", lambda t: mutate_fm(t, _set("status", "stale")), "status is not current"),
    ("A1 summary removed", "INFRA-02", lambda t: mutate_fm(t, _del("summary")), "summary missing"),
    ("A1 juce_version -> \"8.0.14\"", "INFRA-03", lambda t: mutate_fm(t, _set("juce_version", "8.0.14")),
     "juce_version missing or not"),
    ("A1 juce_version added to a no-JUCE doc", "INFRA-01", lambda t: mutate_fm(t, _set("juce_version", JUCE_PIN)),
     "juce_version present on a doc that makes no JUCE claims"),
    ("A1 last_verified removed", "INFRA-02", lambda t: mutate_fm(t, _del("last_verified")), "last_verified missing"),
    ("A1 plugins -> [O-Nope]", "INFRA-06", lambda t: mutate_fm(t, _set("plugins", ["O-Nope"])),
     "not a PLUGINS.md name: O-Nope"),
]
for name, req, mut, expect in neg_a1:
    run_neg(name + " (" + req + ")", SYN[req], mut, _a1(req), expect)

# A9: synthetic commit lists (subject docs(32-03): x unless named).
A9_TOUCH = [
    "plugins/O-Comp/CMakeLists.txt",
    "modules/registry.yaml",
    ".github/workflows/ci-tests.yml",
    ".claude/agent-memory/dsp-agent.md",
    ".claude/compaction-snapshot.md",
    ".planning/state.json",
    ".claude/frontmatter-issues.txt",
    "docs/nielsen-dafx26.txt",
    "docs/x/gate-report.json",
]
for k, f in enumerate(A9_TOUCH):
    negctl("A9 phase commit touching " + f, a9([], [], False),
           a9([("%x" % (k + 1) * 40, "docs(32-03): x", [SIX[0], f])], [], False), "touches " + f)
negctl("A9 phase commit editing research/dynamics-processing-compression-limiting.md", a9([], [], False),
       a9([("c" * 40, "docs(32-03): x", ["research/dynamics-processing-compression-limiting.md"])], [], False),
       "edits a research doc outside the six")
negctl("A9 subject filter admits the (32-01) scope", a9([], [], False),
       a9([("d" * 40, "test(32-01): x", ["modules/registry.yaml"])], [], False), "test(32-01) touches modules/registry.yaml")
negctl("A9 full mode: a doc on disk without its one-file commit", a9([], [], True), a9([], [SIX[0]], True),
       "no phase commit holds exactly")
negctl("A9 git log failure is reported", a9_log(0, "", 1, 1), a9_log(128, "fatal: bad revision", 0, 1), "..HEAD failed")
negctl("A9 zero phase commits with docs on disk is reported", a9_log(0, "", 1, 1), a9_log(0, "", 0, 1),
       "0 phase commits while")


# A9 real extraction: a rename commit in a temp repo under mkdtemp must list its source path.
def git_tmp(repo, *a):
    env = clean_git_env()
    env["GIT_CONFIG_NOSYSTEM"] = "1"
    env["GIT_CONFIG_GLOBAL"] = os.devnull
    return subprocess.run(["git", "-C", repo, "-c", "user.name=phase32-test", "-c", "user.email=phase32-test@example.invalid",
                           "-c", "commit.gpgsign=false", "-c", "core.hooksPath=" + os.devnull] + list(a),
                          capture_output=True, text=True, env=env)


def index_snapshot(path):
    """sha256 hex of the file bytes, or "absent"."""
    try:
        with open(path, "rb") as f:
            return hashlib.sha256(f.read()).hexdigest()
    except FileNotFoundError:
        return "absent"


@contextlib.contextmanager
def injected_env(values):
    """Set os.environ keys for the block; restore previous values (or delete keys that were absent) after it."""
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


def isolation_problems(index_now, index_before, head_now, head_before, gitdir, expected_gitdir):
    """CR-01: the decoy index and HEAD are unchanged and the temp repo's git dir is its own, under tmpd."""
    p = []
    if index_now != index_before:
        p.append("decoy index changed: %s vs %s" % (index_now, index_before))
    if head_now != head_before:
        p.append("decoy HEAD changed")
    if not gitdir or gitdir != expected_gitdir or not gitdir.startswith(os.path.realpath(tmpd) + os.sep):
        p.append("temp repo git dir not under the temp dir: " + gitdir)
    return p


# Decoy repo: the temp-repo block runs with GIT_DIR / GIT_INDEX_FILE / GIT_WORK_TREE pointed at it (CR-01).
decoy = os.path.join(tmpd, "env-decoy")
os.makedirs(decoy)
with open(os.path.join(decoy, "seed.txt"), "w", encoding="utf-8") as f:
    f.write("seed\n")
dsteps = [git_tmp(decoy, "init", "-q"), git_tmp(decoy, "add", "seed.txt"), git_tmp(decoy, "commit", "-q", "-m", "seed")]
decoy_index = os.path.join(decoy, ".git", "index")
dindex_before = index_snapshot(decoy_index)
dhead_before = git_tmp(decoy, "rev-parse", "HEAD").stdout.strip()

trepo = os.path.join(tmpd, "rename-repo")
os.makedirs(os.path.join(trepo, "plugins", "X"))
with open(os.path.join(trepo, "plugins", "X", "a.md"), "w", encoding="utf-8") as f:
    f.write("# A\n\nA plugin-local research file that a phase commit moves into research/.\n" * 3)
rfiles, gd_out = [], ""
with injected_env({"GIT_DIR": os.path.join(decoy, ".git"), "GIT_INDEX_FILE": decoy_index, "GIT_WORK_TREE": decoy}):
    steps = [git_tmp(trepo, "init", "-q"),
             git_tmp(trepo, "add", "plugins/X/a.md"),
             git_tmp(trepo, "commit", "-q", "-m", "docs(32-01): seed")]
    os.makedirs(os.path.join(trepo, "research"))
    steps += [git_tmp(trepo, "mv", "plugins/X/a.md", "research/a.md"),
              git_tmp(trepo, "commit", "-q", "-m", "docs(32-02): x")]
    rsha = git_tmp(trepo, "rev-parse", "HEAD").stdout.strip()
    gd = git_tmp(trepo, "rev-parse", "--git-dir")
    gd_out = gd.stdout.strip() if gd.returncode == 0 else ""
    if rsha:
        rfiles = commit_files(trepo, rsha)
tgitdir = os.path.realpath(os.path.join(trepo, gd_out)) if gd_out else ""
case("A9 temp repo isolated from inherited GIT_DIR, GIT_INDEX_FILE and GIT_WORK_TREE (CR-01)",
     isolation_problems(index_snapshot(decoy_index), dindex_before,
                        git_tmp(decoy, "rev-parse", "HEAD").stdout.strip(), dhead_before,
                        tgitdir, os.path.realpath(os.path.join(trepo, ".git"))))
if any(s.returncode for s in dsteps + steps) or not rsha or not dhead_before:
    fails += 1
    print("FAIL NEGCTL A9 real extraction on a temp-repo rename  temp repo setup failed: "
          + "; ".join(s.stderr.strip() for s in dsteps + steps if s.returncode)[:300])
else:
    negctl("A9 real extraction on a temp-repo rename lists plugins/X/a.md", [],
           [q for q in a9([(rsha, "docs(32-02): x", rfiles)], [], False) if q.endswith("touches plugins/X/a.md")],
           "touches plugins/X/a.md")

# CR-01 detectors: the isolation case can fail on each of its three problems.
ISO_OK = isolation_problems("absent", "absent", "a" * 40, "a" * 40, tgitdir, tgitdir)
neg_index = os.path.join(tmpd, "neg-index")
with open(os.path.join(trepo, "research", "b.md"), "w", encoding="utf-8") as f:
    f.write("# B\n")
nidx_before = index_snapshot(neg_index)
nenv = clean_git_env()
nenv["GIT_INDEX_FILE"] = neg_index
subprocess.run(["git", "-C", trepo, "add", "research/b.md"], capture_output=True, text=True, env=nenv)
negctl("CR-01 detector: a kept GIT_INDEX_FILE writes the decoy index", ISO_OK,
       isolation_problems(index_snapshot(neg_index), nidx_before, "a" * 40, "a" * 40, tgitdir, tgitdir), "index changed")
negctl("CR-01 detector: decoy HEAD moved", ISO_OK,
       isolation_problems("absent", "absent", "b" * 40, "a" * 40, tgitdir, tgitdir), "decoy HEAD changed")
negctl("CR-01 detector: temp repo git dir outside the temp dir", ISO_OK,
       isolation_problems("absent", "absent", "a" * 40, "a" * 40, os.path.realpath(root) + "/.git", tgitdir),
       "git dir not under the temp dir")

footer()
PY

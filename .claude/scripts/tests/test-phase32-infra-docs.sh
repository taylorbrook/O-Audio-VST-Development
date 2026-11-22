#!/usr/bin/env bash
# Phase 32 (Infrastructure Docs) test script (32 D-27, D-28, D-29, D-30).
# 32-01 wrote the skeleton (flags, constants, helpers, A1, A9, CR-01); 32-02 completed A2-A8, the six full synthetic
# docs and their controls. Mutation sweep: test-phase32-infra-docs-mutations.sh (every predicate killed by a control).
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
#   A2 shape: lines within <gate_lo>-600 (INFO above the 450 / 250 target); the first ## is Sources, holding the
#      PD-2 `| Path | Role |` table (Role vocabulary; a repo row = one backticked path resolving at PIN; memory row
#      exactly (memory: `<slug>`); external row with a fetch date or [UNVERIFIED]; JUCE row = a backticked
#      modules/juce_ path present under ~/JUCE, INFO when ~/JUCE is absent) and the `All repo paths read at` line;
#      4-8 preamble rule bullets; the PD-4 tails; As Built only in INFRA-03/04, in the PD-12 form (Verified line,
#      header, 6 cells, Status vocabulary, Subject = PLUGINS.md name or a backticked path at PIN); no line-number
#      citation and no decision id on a non-fence body line.
#   A3 doc content: INFRA-01 no workflow step in a fence; INFRA-01/05/06 a PD-13 as-of stamp at PIN; INFRA-02 the
#      gate map (GATE_HEADER tables, 4 cells, Memory = one backticked slug, non-empty Rule, Enforced by = manual /
#      plan-level or a backticked path at PIN, every slug in the manifest census, one row per slug, every census
#      `row` slug mapped (INFO under --partial-map), >= 4 ### groups); INFRA-05 the Verdict phrases and a cost table
#      of >= 5 integer-count rows; INFRA-06 the PD-5 stub line under the H1, the census table (five attributes,
#      integer cells) and a Next step section naming VoiceOver and Narrator.
#   A4 secrets, whole file: no team-ID shape, signing-identity string or email shape (PD-14).
#   A5 externals: 0..0 (lane A) or 1..4 (lane B) external Sources rows; lane A has no URL on any line, fences
#      included; lane B URL lines carry `fetched <date>` with the date in PIN_DATE..today, and every body URL is a
#      Sources external-row URL (PD-3).
#   A6 required citations: every PD-11 token of the doc appears in it.
#   A7 memory (SKIP when the memory dir is absent): every (memory: `<slug>`) and INFRA-02 Memory-cell slug resolves
#      (D-12); no 8-token run (NFKC, lowercase, \w+; memory frontmatter stripped; doc fences, backtick spans and
#      link targets removed) shared with a cited memory file, nor between an INFRA-02 Rule cell and its own slug
#      file (PD-10, D-13). The memory dir location is never printed; a problem quotes at most the 8 shared words.
#   A8 links: relative *.md link targets exist under research/ (a sibling among the six only in full mode); an
#      rt-/lic-/host- fragment into a hub is one of the hub's <a id> anchors; no sibling link fragment and no
#      backticked research/<sibling>.md path (PD-8).
#   A9 commit scope: no `<type>(32[-NN]):` commit in PIN..HEAD (files listed with git show --name-only
#      --no-renames) touches plugins/, modules/, .github/, agent memory, the compaction snapshot, state.json,
#      frontmatter-issues.txt, the paper or a gate-report.json, or any research/*.md other than the six; full mode
#      also needs, for each doc on disk, one such commit whose file list is exactly that doc. Both modes:
#      `git log PIN..HEAD` must exit 0, and 0 phase commits while any of the six docs exists on disk is a FAIL.
#   Controls: POSCTL proves one synthetic stamped doc per requirement passes every class (A1-A8), plus the A9
#   non-phase commit, --partial-map, A4 false-positive, A7 seven-word and A8 non-full-mode sibling cases. Each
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
import atexit, contextlib, hashlib, os, re, shutil, subprocess, sys, tempfile, time, unicodedata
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
CENSUS_ATTRS = ("aria-", "role=", "tabindex", "<label", "alt=")   # D-25; defined before the per-doc loop uses it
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
JUCE_DIR = os.path.expanduser("~/JUCE")
MAN_CENSUS_HEADER = "| Slug | Listed in | Resolves | Verdict | Reason |"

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


def parse_census(man_text):
    """slug -> verdict (row / out / missing) from the manifest's ## INFRA-02 slug census table (PD-9)."""
    parts = man_text.split("\n## INFRA-02 slug census", 1)
    if len(parts) < 2:
        return {}
    rows = table(parts[1].split("\n## ", 1)[0], MAN_CENSUS_HEADER) or []
    return {r[0].strip("\x60"): r[3] for r in rows if len(r) >= 4}


CENSUS = parse_census(man)
CENSUS_ROWS = sorted(s for s, v in CENSUS.items() if v == "row")
print("INFO INFRA-02 census: %d slugs, %d row" % (len(CENSUS), len(CENSUS_ROWS)))
case("INFRA-02 census parsed from 32-MANIFEST.md", [] if CENSUS_ROWS else ["no row-verdict slug in the census table"])


def preamble_bullets(pre):
    return sum(1 for l in pre.split("\n") if l.startswith("- "))


def subject_ok(s):
    """PD-12: a PLUGINS.md name, or a backticked repo path resolving at PIN, starts the Subject cell."""
    if any(re.match(re.escape(n) + r"(?![\w-])", s) for n in PLUGIN_NAMES):
        return True
    m = re.match(r"^\x60([^\x60]+)\x60", s)
    return bool(m) and resolves(m.group(1).rstrip("/"))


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


def a2(text, req, skip_len):
    """Shape: line bounds, Sources first + PD-2 table, preamble bullets, PD-4 tails, PD-12 As Built, no line or
    decision citations. Returns (problems, info)."""
    _, _, _, _, _, lo, target_hi, _, _, tail, _ = BY_REQ[req]
    p, info = [], []
    n = len(text.splitlines())
    if not skip_len and not (lo <= n <= GATE_HI):
        p.append("outside %d-%d lines: %d" % (lo, GATE_HI, n))
    if n > target_hi:
        info.append("length %d above the %d-line target: record the reason in the SUMMARY" % (n, target_hi))
    _, body = split_fm(text)
    pre, secs = sections(body)
    heads = [h for h, _ in secs]
    if heads and heads[0] != "Sources":
        p.append("first ## is not Sources: " + heads[0])
    src = section(secs, "Sources")
    if src is None:
        p.append("no Sources section")
    else:
        rows = table(src, SRC_HEADER)
        if rows is None:
            p.append("Sources has no " + SRC_HEADER + " table")
        for r in rows or []:
            if len(r) < 2:
                p.append("Sources row has %d cell(s): %r" % (len(r), r))
                continue
            path, role = r[0], strip_paren(r[1])
            if role in REPO_ROLES:
                ticks = re.findall(r"\x60([^\x60]+)\x60", path)
                if len(ticks) != 1:
                    p.append("repo row needs exactly one backticked path: " + path)
                elif not resolves(ticks[0].rstrip("/")):
                    p.append("does not resolve at PIN: " + ticks[0])
            elif role == "memory slug":
                if not MEM_CELL_RE.match(path):
                    p.append("memory row is not exactly (memory: \x60<slug>\x60): " + path)
            elif role == "external":
                if not (FETCH_RE.search(path) or "[UNVERIFIED]" in path):
                    p.append("external row has neither a fetch date nor [UNVERIFIED]: " + path)
            elif role == "JUCE 8.0.15 source":
                jm = re.search(r"\x60(modules/juce_[^\x60]+)\x60", path)
                if not jm:
                    p.append("JUCE row has no backticked modules/juce_ path: " + path)
                elif not os.path.isdir(JUCE_DIR):
                    info.append("~/JUCE absent: JUCE row not checked: " + jm.group(1))
                elif not os.path.exists(os.path.join(JUCE_DIR, jm.group(1))):
                    p.append("JUCE path not under ~/JUCE: " + jm.group(1))
            else:
                p.append("Role not in the vocabulary: " + role)
        if ("All repo paths read at \x60%s\x60." % PIN) not in src.split("\n"):
            p.append("lacks the line: All repo paths read at \x60" + PIN + "\x60.")
    nb = preamble_bullets(pre)
    if not (4 <= nb <= 8):
        p.append("preamble has %d rule bullets, needs 4-8" % nb)
    if tail and heads[-len(tail):] != tail:
        p.append("trailing ## headings are not %s: %s" % (tail, heads[-len(tail):]))
    if "As Built" in heads and "As Built" not in tail:
        p.append("As Built on a doc without one (D-02)")
    ab = section(secs, "As Built") if "As Built" in tail else None
    if ab is not None:
        first = next((l for l in ab.split("\n") if l.strip()), "")
        if not re.match(r"^Verified \d{4}-\d{2}-\d{2} at \x60" + PIN + r"\x60\.$", first):
            p.append("As Built first line is not: Verified <yyyy-mm-dd> at \x60" + PIN + "\x60.")
        rows = table(ab, AB_HEADER)
        if rows is None:
            p.append("As Built lacks the Phase 29 table header")
        for r in rows or []:
            if len(r) != 6:
                p.append("As Built row has %d cell(s): %r" % (len(r), r))
                continue
            if r[1] not in AB_STATUS:
                p.append("Status cell invalid: " + r[1])
            if not subject_ok(r[0]):
                p.append("Subject starts with neither a PLUGINS.md name nor a backticked path resolving at PIN: " + r[0])
    for _, line in nonfence_lines(body):
        for m in LINECITE_RE.finditer(line):
            p.append("line-number citation: " + m.group(0))
        for m in DECISION_RE.finditer(line):
            p.append("decision id: " + m.group(0))
    return p, info


def fence_lines(text):
    """(doc line, line) for every line inside a fence (the fence markers excluded)."""
    closer = None
    for k, line in enumerate(text.split("\n"), 1):
        if closer is not None:
            if closer.match(line):
                closer = None
            else:
                yield k, line
            continue
        m = FENCE_RE.match(line)
        if m:
            run = m.group(1)
            closer = re.compile(r"^ {0,3}" + re.escape(run[0]) + "{" + str(len(run)) + ",}\\s*$")


def tables(content, header):
    """(number of tables whose header line is exactly header, data rows of all of them)."""
    lines = content.split("\n")
    n, rows, k = 0, [], 0
    while k < len(lines):
        if lines[k].strip() != header:
            k += 1
            continue
        n += 1
        k += 2
        while k < len(lines) and lines[k].strip().startswith("|"):
            rows.append([c.strip() for c in lines[k].strip().strip("|").split("|")])
            k += 1
    return n, rows


MEM_SLUG_CELL_RE = re.compile(r"^\x60([A-Za-z0-9][A-Za-z0-9_-]*)\x60$")
ENF_PATH_RE = re.compile(r"^\x60([^\x60]+)\x60(?:\s.*)?$")


def map_slugs(text):
    """Slugs in the INFRA-02 gate-map Memory cells (well-formed cells only)."""
    _, body = split_fm(text)
    _, rows = tables(body, GATE_HEADER)
    return [MEM_SLUG_CELL_RE.match(r[2]).group(1) for r in rows if len(r) == 4 and MEM_SLUG_CELL_RE.match(r[2])]


def census_gaps(text):
    have = set(map_slugs(text))
    return [s for s in CENSUS_ROWS if s not in have]


def a3(text, req, partial):
    """Doc content: INFRA-01 fences and stamp, INFRA-02 gate map vs census, INFRA-05 verdict and cost table, INFRA-06
    stub, census and probe section. partial: the census-coverage problem is left to an INFO line."""
    p = []
    _, body = split_fm(text)
    _, secs = sections(body)
    if req == "INFRA-01":
        for k, line in fence_lines(text):
            if WF_STEP_RE.match(line):
                p.append("workflow step restated in a fence at doc line %d" % k)
    if req in ("INFRA-01", "INFRA-05", "INFRA-06") and not ASOF_RE.search(text):
        p.append("no as-of stamp at PIN")
    if req == "INFRA-02":
        n_tab, rows = tables(body, GATE_HEADER)
        if n_tab == 0:
            p.append("no gate map table")
        seen = {}
        for r in rows:
            if len(r) != 4:
                p.append("gate row has %d cell(s): %r" % (len(r), r))
                continue
            m = MEM_SLUG_CELL_RE.match(r[2])
            if not m:
                p.append("Memory cell is not one backticked slug: " + r[2])
                continue
            slug = m.group(1)
            seen[slug] = seen.get(slug, 0) + 1
            if not r[1]:
                p.append("empty Rule for " + slug)
            em = ENF_PATH_RE.match(r[3])
            if r[3] != MANUAL and not (em and resolves(em.group(1).rstrip("/"))):
                p.append("Enforced by is neither manual / plan-level nor a backticked path resolving at PIN: " + r[3])
            if slug not in CENSUS:
                p.append("slug not in the manifest census: " + slug)
        for slug, c in sorted(seen.items()):
            if c > 1:
                p.append("slug has %d map rows: %s" % (c, slug))
        if not partial:
            for slug in census_gaps(text):
                p.append("census row slug has no map row: " + slug)
        n3 = sum(1 for _, l in nonfence_lines(body) if l.startswith("### "))
        if n3 < 4:
            p.append("fewer than 4 ### gate-type groups: %d" % n3)
    if req == "INFRA-05":
        v = section(secs, "Verdict")
        if v is None:
            p.append("no Verdict section")
        else:
            if "no migration this milestone" not in v.lower():
                p.append("Verdict lacks: no migration this milestone")
            if "Owner: maintainer" not in v:
                p.append("Verdict lacks: Owner: maintainer")
            if "Revisit when" not in v:
                p.append("Verdict lacks: Revisit when")
        cost = table(body, COST_HEADER)
        if cost is None:
            p.append("no migration-cost table")
        else:
            if len(cost) < 5:
                p.append("migration-cost table has %d row(s), needs >= 5" % len(cost))
            for r in cost:
                c = r[1] if len(r) > 1 else ""
                if not re.fullmatch(r"\d+", c):
                    p.append("Count at PIN is not an integer: " + c)
    if req == "INFRA-06":
        lines = body.split("\n")
        h = next((k for k, l in enumerate(lines) if l.startswith("# ")), None)
        first = next((l for l in lines[h + 1:] if l.strip()), "") if h is not None else ""
        if not STUB_RE.match(first):
            p.append("first line under the H1 is not the stub callout")
        cen = table(body, CENSUS_HEADER)
        if cen is None:
            p.append("no census table")
        else:
            for a in CENSUS_ATTRS:
                if not any(a in " ".join(r[:2]) for r in cen):
                    p.append("census lacks attribute " + a)
            for r in cen:
                for c in r[2:6]:
                    if not re.fullmatch(r"\d+", c):
                        p.append("census number cell is not an integer: " + c)
        ns = section(secs, "Next step: VoiceOver / Narrator probe") or ""
        if "VoiceOver" not in ns:
            p.append("Next step section lacks VoiceOver")
        if "Narrator" not in ns:
            p.append("Next step section lacks Narrator")
    return p


def a4(text):
    """PD-14 secrets, whole file."""
    p = []
    for m in TEAMID_RE.finditer(text):
        p.append("team-ID shape: " + m.group(0))
    if DEVID_RE.search(text):
        p.append("signing identity string")
    for m in EMAIL_RE.finditer(text):
        p.append("email shape: " + m.group(0))
    return p


def a5(text, req, today):
    """PD-3 externals: row counts, no URL in a lane A doc, fetch dates inside PIN_DATE..today, body URLs in Sources."""
    _, _, _, _, _, _, _, ext_min, ext_max, _, _ = BY_REQ[req]
    p = []
    ext = [r for r in (src_rows(text) or []) if len(r) > 1 and strip_paren(r[1]) == "external"]
    n = len(ext)
    if not (ext_min <= n <= ext_max):
        p.append("%d external Sources row(s), needs %d..%d" % (n, ext_min, ext_max))
    if ext_max == 0:
        for k, line in enumerate(text.split("\n"), 1):
            if URL_RE.search(line):
                p.append("URL in an internally sourced doc at doc line %d" % k)
        return p
    for k, line in nonfence_lines(text):
        if URL_RE.search(line) and not FETCH_RE.search(line):
            p.append("URL without a fetch date at doc line %d" % k)
        for d in FETCH_RE.findall(line):
            if not (PIN_DATE <= d <= today):
                p.append("fetch date %s outside %s..%s at doc line %d" % (d, PIN_DATE, today, k))
    src_urls = {u.rstrip(".,;:") for r in ext for u in BODY_URL_RE.findall(r[0])}
    body_urls = {u.rstrip(".,;:") for _, line in nonfence_lines(text) for u in BODY_URL_RE.findall(line)}
    for url in sorted(body_urls - src_urls):
        p.append("body URL not in Sources: " + url)
    return p


def a6(text, req):
    return ["required citation missing: " + tok for tok in BY_REQ[req][10] if tok not in text]


def words(s):
    """PD-10 tokens: NFKC-normalised, lowercased Python \\w+ runs."""
    s = unicodedata.normalize("NFKC", s)
    s = s.lower()
    return re.findall(r"\w+", s)


def ngrams(toks):
    return {tuple(toks[i:i + NGRAM]) for i in range(len(toks) - NGRAM + 1)}


_mem_body, _mem_grams = {}, {}


def mem_body(slug):
    """The memory file's text after its closing frontmatter ---, or None when no file exists (path never printed)."""
    if slug not in _mem_body:
        path = os.path.join(MEMDIR, slug + ".md")
        if not os.path.isfile(path):
            _mem_body[slug] = None
        else:
            t = read(path)
            m = re.match(r"---\n.*?\n---\n", t, re.S)
            _mem_body[slug] = t[m.end():] if m else t
    return _mem_body[slug]


def mem_grams(slug):
    if slug not in _mem_grams:
        _mem_grams[slug] = ngrams(words(mem_body(slug) or ""))
    return _mem_grams[slug]


def doc_side(text):
    """PD-10 (b) doc side: non-fence text with backtick spans and Markdown link targets removed."""
    out = []
    for _, line in nonfence_lines(text):
        line = re.sub(r"\x60[^\x60]*\x60", " ", line)
        out.append(re.sub(r"\]\([^)]*\)", "] ", line))
    return "\n".join(out)


def first_shared(toks, grams):
    """The first NGRAM-token run of toks found in grams, as words, else None."""
    for i in range(len(toks) - NGRAM + 1):
        g = tuple(toks[i:i + NGRAM])
        if g in grams:
            return " ".join(g)
    return None


def a7(text, req):
    """D-12 every cited slug resolves; PD-10 no NGRAM-token run shared with a cited memory file (b), and INFRA-02 no
    Rule cell sharing one with its own slug file (a, D-13)."""
    p = []
    cited = sorted(set(MEM_CITE_RE.findall(text) + (map_slugs(text) if req == "INFRA-02" else [])))
    for s in cited:
        if mem_body(s) is None:
            p.append("memory slug does not resolve: " + s)
    dtoks = words(doc_side(text))
    dgrams = ngrams(dtoks)
    for s in cited:
        if mem_body(s) is not None and dgrams & mem_grams(s):
            p.append("shares %d words with memory %s: %s" % (NGRAM, s, first_shared(dtoks, mem_grams(s))))
    if req == "INFRA-02":
        _, rows = tables(split_fm(text)[1], GATE_HEADER)
        for r in rows:
            m = MEM_SLUG_CELL_RE.match(r[2]) if len(r) == 4 else None
            w = first_shared(words(r[1]), mem_grams(m.group(1))) if m and mem_body(m.group(1)) is not None else None
            if w:
                p.append("Rule for %s shares %d words with its memory file: %s" % (m.group(1), NGRAM, w))
    return p


SIX_NAMES = {os.path.basename(f) for f in SIX}
BT_SIB_RE = re.compile(r"\x60(research/[^\x60\s]+\.md)\x60")


def a8(text, full, exists=os.path.isfile):
    """Links: relative *.md targets exist under research/ (siblings among the six only when full), hub rt-/lic-/host-
    fragments are registered anchors, sibling links carry no fragment, no backticked sibling path (PD-8)."""
    p = []
    for _, line in nonfence_lines(text):
        for tgt in MDLINK_RE.findall(line):
            if re.match(r"^[A-Za-z][A-Za-z0-9+.-]*:", tgt) or tgt.startswith("#"):
                continue
            path, _, frag = tgt.partition("#")
            if not path.endswith(".md"):
                continue
            rp = os.path.normpath(os.path.join("research", path))
            sib = rp in SIX
            if sib and frag:
                p.append("sibling link carries a fragment: " + tgt)
            if (full or not sib) and not exists(rp):
                p.append("link target missing: " + tgt)
            hub = os.path.basename(rp) if os.path.dirname(rp) == "research" else ""
            if hub in HUBS and frag.startswith(("rt-", "lic-", "host-")) and frag not in HUB_ANCHORS[hub]:
                p.append("unregistered hub anchor: " + tgt)
        for m in BT_SIB_RE.finditer(line):
            if m.group(1) in SIX:
                p.append("backticked sibling path: " + m.group(1))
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
        p2, info2 = a2(t, req, skip_length)
        for line in info2:
            print("INFO " + file + " " + line)
        case("A2 shape " + file, p2)
        if req == "INFRA-02" and partial_map:
            for s in census_gaps(t):
                print("INFO " + file + " --partial-map: census row slug has no map row yet: " + s)
        case("A3 content " + file, a3(t, req, partial_map))
        case("A4 secrets " + file, a4(t))
        case("A5 externals " + file, a5(t, req, TODAY))
        case("A6 required citations " + file, a6(t, req))
        if os.path.isdir(MEMDIR):
            case("A7 memory " + file, a7(t, req))
        else:
            skip("A7 memory " + file, "memory dir absent on this machine")
        case("A8 links " + file, a8(t, full))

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
SYN_MEM = CENSUS_ROWS[0] if CENSUS_ROWS else "pattern_new_lint_zero_must_agree_with_independent_scan"
SYN_URL = "https://example.org/spec"
STUB_LINE = "> **Stub** — current state and open questions only; no assistive-technology testing has been run."


def _cite_line(tok):
    """One body bullet that carries a PD-11 token in the form a real doc would write it."""
    if tok.startswith("(memory: "):
        return "- Cited for the control: " + tok + "."
    if tok.startswith("]("):
        return "- The shared system lives in [the counterpart doc" + tok + ")."
    if ".md#" in tok:
        return "- One sentence, then [the hub entry](" + (tok + "juce-security-releases" if tok.endswith("#lic-") else tok) + ")."
    return "- Cited for the control: \x60" + tok + "\x60."


def _gate_map():
    """INFRA-02: one GATE_HEADER table per ### group, four groups, one row per census `row` slug (PD-9)."""
    L = ["## Gate map", ""]
    k = 0
    for g in range(4):
        L += ["### Synthetic group %d" % (g + 1), "", GATE_HEADER, "|---|---|---|---|"]
        for s in CENSUS_ROWS[g::4]:
            k += 1
            enf = ("\x60.claude/scripts/check-research-corpus.sh\x60 (grep \x60research-lint\x60)" if k == 1 else MANUAL)
            L.append("| Synthetic group %d | Synthetic control rule %d for the gate map. | \x60%s\x60 | %s |"
                     % (g + 1, k, s, enf))
        L.append("")
    return L


def synthetic(req):
    """A stamped doc of req that must pass every assertion class (A1-A8)."""
    _, _, domain, dtype, juce, lo, _, ext_min, _, tail, toks = BY_REQ[req]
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
    if req == "INFRA-06":
        L += [STUB_LINE, ""]
    L += ["A synthetic doc used only to prove that every assertion of the Phase 32 gate can pass.", "",
          "- First synthetic rule for the positive control.",
          "- Second synthetic rule for the positive control.",
          "- Third synthetic rule for the positive control.",
          "- Fourth synthetic rule for the positive control.",
          "- Fifth synthetic rule for the positive control.", "",
          "## Sources", "",
          SRC_HEADER, "|---|---|",
          "| \x60.github/juce-version.txt\x60 | enforcing file |",
          "| (memory: \x60" + SYN_MEM + "\x60) | memory slug |"]
    if ext_min:
        L.append("| Example Org, Example spec (" + SYN_URL + ", fetched " + PIN_DATE + ") | external |")
    L += ["| \x60modules/juce_core/juce_core.h\x60 | JUCE 8.0.15 source |", "",
          "All repo paths read at \x60" + PIN + "\x60.", "",
          "## Body", "",
          "The synthetic body states one fact and nothing else.", ""]
    if req in ("INFRA-01", "INFRA-05", "INFRA-06"):
        L += ["The pinned values hold as of \x60" + PIN + "\x60 (" + PIN_DATE + ").", ""]
    if ext_min:
        L += ["The example spec is the one external source (" + SYN_URL + ", fetched " + PIN_DATE + ").", ""]
    if req == "INFRA-02":
        L += _gate_map()
    if req == "INFRA-05":
        L += ["## Migration cost", "", COST_HEADER, "|---|---|---|---|"]
        L += ["| Synthetic surface %d | %d | \x60synthetic_token_%d\x60 | Synthetic note. |" % (k, k, k) for k in range(1, 6)]
        L.append("")
    if req == "INFRA-06":
        L += ["## Census", "", CENSUS_HEADER, "|---|---|---|---|---|---|"]
        L += ["| %s | \x60%s\x60 | 10 | 2 | 0 | 6 |" % (a, a) for a in CENSUS_ATTRS]
        L.append("")
    have = "\n".join(L)
    cites = [_cite_line(t) for t in toks if t not in have]
    if cites:
        L += ["## Citations", ""] + cites + [""]
    T = []
    if "As Built" in tail:
        T += ["## As Built", "",
              "Verified " + PIN_DATE + " at \x60" + PIN + "\x60.", "",
              AB_HEADER, "|---|---|---|---|---|---|",
              "| O-Comp | shipped | 1.0.0 | none | \x60plugins/O-Comp/CMakeLists.txt\x60 (grep \x60VERSION\x60) | none |",
              "| \x60.github/juce-version.txt\x60 | shipped as written | " + JUCE_PIN + " | none "
              "| \x60.github/juce-version.txt\x60 (grep \x608.0\x60) | none |", ""]
    if "Verdict" in tail:
        T += ["## Verdict", "",
              "Verdict: no migration this milestone. Owner: maintainer. Revisit when: a synthetic trigger fires.", ""]
    if "Open questions" in tail:
        T += ["## Open questions", "", "- A synthetic open question.", "",
              "## Next step: VoiceOver / Narrator probe", "",
              "Run VoiceOver on macOS and Narrator on Windows, then record what each reader announces.", ""]
    n_fill = max(1, lo + 5 - len(L) - 2 - len(T))
    L += ["## Notes", ""] + ["Filler line %d of the synthetic positive control." % k for k in range(1, n_fill + 1)]
    return "\n".join(L + T) + "\n"


SYN = {r: synthetic(r) for r in BY_REQ}


def all_classes(text, req):
    """Every assertion class on one doc, as the positive controls run them."""
    return (a1(text, req, False) + a2(text, req, False)[0] + a3(text, req, False) + a4(text) + a5(text, req, TODAY)
            + a6(text, req) + (a7(text, req) if os.path.isdir(MEMDIR) else []) + a8(text, False))


if not os.path.isdir(MEMDIR):
    skip("POSCTL A7 on the synthetic docs", "memory dir absent on this machine")


for req in BY_REQ:
    posctl("synthetic %s doc (stamped) passes every class" % req, all_classes(SYN[req], req))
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


# ---- A2 shape
def _a2(req):
    return lambda t: a2(t, req, False)[0]


def _set_cell(i, v):
    def f(c):
        c = list(c)
        c[i] = v
        return c
    return f


def drop_filler(text):
    return "\n".join(l for l in text.split("\n") if not l.startswith("Filler line "))


def pad_to(text, n):
    """Filler lines after the Notes heading until the doc has n lines."""
    k = n - len(text.splitlines())
    m = re.search(r"(?m)^## Notes[ \t]*$", text)
    if not m or k <= 0:
        return text
    return text[:m.end()] + "\n" + "\n".join(["Filler line for the length control."] * k) + text[m.end():]


def set_bullets(text, n):
    """The preamble (text before ## Sources) holds exactly n `- ` bullets."""
    i = text.find("\n## Sources")
    if i < 0:
        return text
    lines = text[:i].split("\n")
    idx = [k for k, l in enumerate(lines) if l.startswith("- ")]
    if not idx or n == len(idx):
        return text
    if n < len(idx):
        drop = set(idx[n:])
        lines = [l for k, l in enumerate(lines) if k not in drop]
    else:
        lines[idx[-1] + 1:idx[-1] + 1] = ["- Extra synthetic rule %d." % k for k in range(n - len(idx))]
    return "\n".join(lines) + text[i:]


def swap_06_tail(text):
    m1 = re.search(r"(?m)^## Open questions[ \t]*$", text)
    m2 = re.search(r"(?m)^## Next step: VoiceOver / Narrator probe[ \t]*$", text)
    if not m1 or not m2 or m2.start() < m1.start():
        return text
    oq, ns = text[m1.start():m2.start()], text[m2.start():]
    return text[:m1.start()] + ns.rstrip("\n") + "\n\n" + oq.rstrip("\n") + "\n"


def overview_first(text):
    return re.sub(r"(?m)^## Sources[ \t]*$", "## Overview\n\nAn overview placed before Sources.\n\n## Sources", text, count=1)


HEAD_NOT_PIN = ".claude/scripts/tests/test-phase32-infra-docs.sh"
JUCE_ABSENT = "modules/juce_core/juce_absent_for_negctl.h"
neg_a2 = [
    ("A2 shrunk below 150 with Sources kept", "INFRA-01", drop_filler, "outside 150-600"),
    ("A2 padded above 600", "INFRA-01", lambda t: pad_to(t, 610), "outside 150-600"),
    ("A2 shrunk below 80", "INFRA-06", drop_filler, "outside 80-600"),
    ("A2 ## Overview inserted before Sources", "INFRA-01", overview_first, "first ## is not Sources"),
    ("A2 ## Sources renamed ## Source list", "INFRA-01",
     lambda t: re.sub(r"(?m)^## Sources[ \t]*$", "## Source list", t, count=1), "no Sources section"),
    ("A2 Sources header | File | Role |", "INFRA-01", lambda t: t.replace(SRC_HEADER, "| File | Role |", 1), "Sources has no"),
    ("A2 Sources row with one cell", "INFRA-01", lambda t: insert_row(t, SRC_HEADER, "| only |"), "Sources row has 1 cell(s)"),
    ("A2 Sources Role notes", "INFRA-01", lambda t: insert_row(t, SRC_HEADER, "| \x60PLUGINS.md\x60 | notes |"),
     "Role not in the vocabulary: notes"),
    ("A2 repo row with two backticked paths", "INFRA-01",
     lambda t: insert_row(t, SRC_HEADER, "| \x60PLUGINS.md\x60 and \x60CLAUDE.md\x60 | planning doc |"),
     "repo row needs exactly one backticked path"),
    ("A2 memory row without backticks", "INFRA-01",
     lambda t: insert_row(t, SRC_HEADER, "| (memory: " + SYN_MEM + ") | memory slug |"), "memory row is not exactly"),
    ("A2 external row without a fetch date", "INFRA-05",
     lambda t: insert_row(t, SRC_HEADER, "| Example Org, Undated spec (https://example.org/undated) | external |"),
     "external row has neither a fetch date nor [UNVERIFIED]"),
    ("A2 JUCE row without a path", "INFRA-06",
     lambda t: insert_row(t, SRC_HEADER, "| juce_core.h without a path | JUCE 8.0.15 source |"),
     "JUCE row has no backticked modules/juce_ path"),
    ("A2 All repo paths line removed", "INFRA-01", lambda t: t.replace("All repo paths read at \x60%s\x60.\n" % PIN, "", 1),
     "lacks the line: All repo paths read at"),
    ("A2 preamble bullets cut to 3", "INFRA-02", lambda t: set_bullets(t, 3), "preamble has 3 rule bullets"),
    ("A2 preamble bullets raised to 9", "INFRA-02", lambda t: set_bullets(t, 9), "preamble has 9 rule bullets"),
    ("A2 ## Extra after Verdict", "INFRA-05", lambda t: t.rstrip("\n") + "\n\n## Extra\n\nMore.\n",
     "trailing ## headings are not"),
    ("A2 As Built renamed ## As Shipped", "INFRA-03",
     lambda t: re.sub(r"(?m)^## As Built[ \t]*$", "## As Shipped", t, count=1), "trailing ## headings are not"),
    ("A2 Open questions and Next step swapped", "INFRA-06", swap_06_tail, "trailing ## headings are not"),
    ("A2 ## As Built appended to a doc without one", "INFRA-01",
     lambda t: t.rstrip("\n") + "\n\n## As Built\n\nVerified " + PIN_DATE + " at \x60" + PIN + "\x60.\n",
     "As Built on a doc without one"),
    ("A2 wrong sha in the Verified line", "INFRA-03",
     lambda t: re.sub(r"(?m)^(Verified \d{4}-\d{2}-\d{2} at \x60)[0-9a-f]{12}(\x60\.)$", r"\g<1>0000000000ff\g<2>", t, count=1),
     "As Built first line is not"),
    ("A2 As Built header | Open items | -> | Notes |", "INFRA-03",
     lambda t: t.replace(AB_HEADER, AB_HEADER.replace("| Open items |", "| Notes |"), 1),
     "As Built lacks the Phase 29 table header"),
    ("A2 As Built row with two cells", "INFRA-04", lambda t: insert_row(t, AB_HEADER, "| X | shipped |"),
     "As Built row has 2 cell(s)"),
    ("A2 As Built Status done", "INFRA-03", lambda t: mutate_row(t, AB_HEADER, lambda c: len(c) == 6, _set_cell(1, "done")),
     "Status cell invalid: done"),
    ("A2 As Built Subject Example subject", "INFRA-04",
     lambda t: mutate_row(t, AB_HEADER, lambda c: len(c) == 6, _set_cell(0, "Example subject")),
     "Subject starts with neither"),
    ("A2 Foo.h:120 inserted", "INFRA-01", lambda t: into_section(t, "Body", "See Foo.h:120 for the loop."),
     "line-number citation: Foo.h:120"),
    ("A2 Foo.h#L120 inserted", "INFRA-01", lambda t: into_section(t, "Body", "See Foo.h#L120 for the loop."),
     "line-number citation: Foo.h#L120"),
    ("A2 Foo.h line 120 inserted", "INFRA-01", lambda t: into_section(t, "Body", "See Foo.h line 120 for the loop."),
     "line-number citation: Foo.h line 120"),
    ("A2 Foo.h, line 120 inserted", "INFRA-01", lambda t: into_section(t, "Body", "See Foo.h, line 120 for the loop."),
     "line-number citation: Foo.h, line 120"),
    ("A2 (l. 120) inserted", "INFRA-01", lambda t: into_section(t, "Body", "See the loop (l. 120) for the ramp."),
     "line-number citation: (l. 120"),
    ("A2 D-12 inserted into a body section", "INFRA-02", lambda t: into_section(t, "Body", "Per D-12 this holds."),
     "decision id: D-12"),
]
for name, req, mut, expect in neg_a2:
    run_neg(name + " (" + req + ")", SYN[req], mut, _a2(req), expect)

# A2 Sources resolution at PIN, not at HEAD or on disk: the precondition is asserted first.
if not (os.path.exists(HEAD_NOT_PIN) and git("cat-file", "-e", "HEAD:" + HEAD_NOT_PIN).returncode == 0
        and not resolves(HEAD_NOT_PIN)):
    fails += 1
    print("FAIL NEGCTL A2 Sources row on disk and at HEAD but absent at PIN  precondition: " + HEAD_NOT_PIN
          + " must exist on disk and at HEAD and not at PIN")
else:
    run_neg("A2 Sources row on disk and at HEAD but absent at PIN (INFRA-01)", SYN["INFRA-01"],
            lambda t: insert_row(t, SRC_HEADER, "| \x60" + HEAD_NOT_PIN + "\x60 | script |"), _a2("INFRA-01"),
            "does not resolve at PIN: " + HEAD_NOT_PIN)
# A2 JUCE path existence under ~/JUCE: the precondition is asserted first.
if not os.path.isdir(JUCE_DIR) or os.path.exists(os.path.join(JUCE_DIR, JUCE_ABSENT)):
    fails += 1
    print("FAIL NEGCTL A2 JUCE path not under ~/JUCE  precondition: ~/JUCE must exist and lack " + JUCE_ABSENT)
else:
    run_neg("A2 JUCE row path absent under ~/JUCE (INFRA-03)", SYN["INFRA-03"],
            lambda t: insert_row(t, SRC_HEADER, "| \x60" + JUCE_ABSENT + "\x60 | JUCE 8.0.15 source |"), _a2("INFRA-03"),
            "JUCE path not under ~/JUCE: " + JUCE_ABSENT)

# ---- A3 doc content
def _a3(req, partial=False):
    return lambda t: a3(t, req, partial)


def _is_gate_row(c):
    return len(c) == 4 and MEM_SLUG_CELL_RE.match(c[2]) is not None


def drop_first_map_row(t):
    return drop_rows(t, GATE_HEADER, lambda c: len(c) == 4 and c[2] == "\x60" + CENSUS_ROWS[0] + "\x60")


def first_gate_row(t):
    _, rows = tables(split_fm(t)[1], GATE_HEADER)
    return _row(rows[0]) if rows else ""


def cut_h3(t):
    """One ### group heading removed (its rows stay), so the doc has one group fewer."""
    hs = re.findall(r"(?m)^### .*$", t)
    return t.replace(hs[-1] + "\n", "", 1) if hs else t


A3_RUN = "\x60\x60\x60yaml\nrun: echo x\n\x60\x60\x60"
NEXT_LINE = "Run VoiceOver on macOS and Narrator on Windows, then record what each reader announces."
neg_a3 = [
    ("A3 fence holding run: echo x", "INFRA-01", lambda t: into_section(t, "Body", A3_RUN),
     "workflow step restated in a fence"),
    ("A3 as-of stamp removed", "INFRA-01", lambda t: ASOF_RE.sub("at the pin", t), "no as-of stamp at PIN"),
    ("A3 as-of stamp removed", "INFRA-05", lambda t: ASOF_RE.sub("at the pin", t), "no as-of stamp at PIN"),
    ("A3 as-of stamp removed", "INFRA-06", lambda t: ASOF_RE.sub("at the pin", t), "no as-of stamp at PIN"),
    ("A3 gate map header renamed", "INFRA-02", lambda t: t.replace(GATE_HEADER, "| Gate | Rule | Memory | Enforced by |"),
     "no gate map table"),
    ("A3 a 3-cell gate row", "INFRA-02", lambda t: insert_row(t, GATE_HEADER, "| a | b | c |"), "gate row has 3 cell(s)"),
    ("A3 Memory cell with two slugs", "INFRA-02",
     lambda t: mutate_row(t, GATE_HEADER, _is_gate_row, lambda c: c[:2] + [c[2] + " \x60" + SYN_MEM + "\x60"] + c[3:]),
     "Memory cell is not one backticked slug"),
    ("A3 a Rule cell emptied", "INFRA-02", lambda t: mutate_row(t, GATE_HEADER, _is_gate_row, _set_cell(1, "")),
     "empty Rule for"),
    ("A3 Enforced by see the README", "INFRA-02",
     lambda t: mutate_row(t, GATE_HEADER, _is_gate_row, _set_cell(3, "see the README")), "Enforced by is neither"),
    ("A3 row for a slug outside the census", "INFRA-02",
     lambda t: insert_row(t, GATE_HEADER, "| Synthetic group 1 | A rule. | \x60pattern_not_in_census_negctl\x60 | "
                          + MANUAL + " |"), "slug not in the manifest census: pattern_not_in_census_negctl"),
    ("A3 a duplicated map row", "INFRA-02", lambda t: insert_row(t, GATE_HEADER, first_gate_row(t)) if first_gate_row(t) else t,
     "slug has 2 map rows"),
    ("A3 a census row slug's map row dropped", "INFRA-02", drop_first_map_row, "census row slug has no map row"),
    ("A3 ### groups cut to 3", "INFRA-02", cut_h3, "fewer than 4 ### gate-type groups: 3"),
    ("A3 Verdict heading renamed", "INFRA-05", lambda t: re.sub(r"(?m)^## Verdict[ \t]*$", "## Conclusion", t, count=1),
     "no Verdict section"),
    ("A3 verdict phrase removed", "INFRA-05", lambda t: t.replace("no migration this milestone", "a migration later", 1),
     "Verdict lacks: no migration this milestone"),
    ("A3 owner removed", "INFRA-05", lambda t: t.replace("Owner: maintainer. ", "", 1), "Verdict lacks: Owner: maintainer"),
    ("A3 revisit removed", "INFRA-05", lambda t: t.replace(" Revisit when: a synthetic trigger fires.", "", 1),
     "Verdict lacks: Revisit when"),
    ("A3 cost header changed", "INFRA-05", lambda t: t.replace(COST_HEADER, COST_HEADER.replace("| Migration note |", "| Note |")),
     "no migration-cost table"),
    ("A3 cost rows cut to 4", "INFRA-05",
     lambda t: drop_rows(t, COST_HEADER, lambda c: bool(c) and c[0] == "Synthetic surface 5"),
     "migration-cost table has 4 row(s)"),
    ("A3 a Count about 12", "INFRA-05", lambda t: mutate_row(t, COST_HEADER, lambda c: len(c) == 4, _set_cell(1, "about 12")),
     "Count at PIN is not an integer"),
    ("A3 stub line removed", "INFRA-06", lambda t: t.replace(STUB_LINE + "\n", "", 1),
     "first line under the H1 is not the stub callout"),
    ("A3 census header changed", "INFRA-06",
     lambda t: t.replace(CENSUS_HEADER, CENSUS_HEADER.replace("| Max per plugin |", "| Max |")), "no census table"),
    ("A3 alt= row dropped", "INFRA-06", lambda t: drop_rows(t, CENSUS_HEADER, lambda c: bool(c) and c[0] == "alt="),
     "census lacks attribute alt="),
    ("A3 a number cell n/a", "INFRA-06", lambda t: mutate_row(t, CENSUS_HEADER, lambda c: len(c) == 6, _set_cell(2, "n/a")),
     "census number cell is not an integer"),
    ("A3 VoiceOver removed from Next step", "INFRA-06",
     lambda t: t.replace(NEXT_LINE, "Run Narrator on Windows, then record what it announces.", 1),
     "Next step section lacks VoiceOver"),
    ("A3 Narrator removed from Next step", "INFRA-06",
     lambda t: t.replace(NEXT_LINE, "Run VoiceOver on macOS, then record what it announces.", 1),
     "Next step section lacks Narrator"),
]
for name, req, mut, expect in neg_a3:
    run_neg(name + " (" + req + ")", SYN[req], mut, _a3(req), expect)
_pm = drop_first_map_row(SYN["INFRA-02"])
posctl("A3 --partial-map: a census row slug without a map row is no problem (INFRA-02)",
       a3(_pm, "INFRA-02", True) if _pm != SYN["INFRA-02"] else ["mutation not applied"])

# ---- A4 secrets (the team-ID and identity strings are assembled from halves, so this file holds neither whole)
neg_a4 = [
    ("A4 team-ID shape inserted", lambda t: into_section(t, "Body", "Team " + "AB12C" + "D34EF" + " signs it."),
     "team-ID shape:"),
    ("A4 signing identity prefix inserted",
     lambda t: into_section(t, "Body", "The identity is " + "Developer ID " + "Application" + ": Example."),
     "signing identity string"),
    ("A4 email shape inserted", lambda t: into_section(t, "Body", "Write to " + "someone" + "@example.org for access."),
     "email shape:"),
]
for name, mut, expect in neg_a4:
    run_neg(name + " (INFRA-01)", SYN["INFRA-01"], mut, a4, expect)
_fp = into_section(SYN["INFRA-01"], "Body", "The workflow pins \x60actions/checkout@v4.4.0\x60, reads APPLE_TEAM_ID and "
                   "MACOS_CERTIFICATE_PWD, builds VST3 at 0123456789ab on macos-15.")
posctl("A4 false-positive guard", a4(_fp) if _fp != SYN["INFRA-01"] else ["mutation not applied"])


# ---- A5 externals
def _a5(req):
    return lambda t: a5(t, req, TODAY)


def five_externals(t):
    for k in range(4):
        t = insert_row(t, SRC_HEADER, "| Example Org %d, Extra spec (https://example.org/extra%d, fetched %s) | external |"
                       % (k, k, PIN_DATE))
    return t


neg_a5 = [
    ("A5 fifth external row", "INFRA-05", five_externals, "5 external Sources row(s), needs 1..4"),
    ("A5 every external row removed", "INFRA-05",
     lambda t: drop_rows(t, SRC_HEADER, lambda c: len(c) > 1 and strip_paren(c[1]) == "external"),
     "0 external Sources row(s), needs 1..4"),
    ("A5 a URL inside a fence", "INFRA-01", lambda t: into_section(t, "Body", "\x60\x60\x60\nhttps://example.org/x\n\x60\x60\x60"),
     "URL in an internally sourced doc"),
    ("A5 one external row", "INFRA-01",
     lambda t: insert_row(t, SRC_HEADER, "| Example Org, Example spec (" + SYN_URL + ", fetched " + PIN_DATE + ") | external |"),
     "1 external Sources row(s), needs 0..0"),
    ("A5 a URL line without a fetch date", "INFRA-05", lambda t: into_section(t, "Body", "See " + SYN_URL + " for the spec."),
     "URL without a fetch date"),
    ("A5 fetch date 2020-01-01", "INFRA-05",
     lambda t: into_section(t, "Body", "See " + SYN_URL + " (fetched 2020-01-01)."), "fetch date 2020-01-01 outside"),
    ("A5 fetch date 2999-01-01", "INFRA-06",
     lambda t: into_section(t, "Body", "See " + SYN_URL + " (fetched 2999-01-01)."), "fetch date 2999-01-01 outside"),
    ("A5 body URL not in Sources", "INFRA-05",
     lambda t: into_section(t, "Body", "See https://example.org/not-in-sources (fetched " + PIN_DATE + ")."),
     "body URL not in Sources: https://example.org/not-in-sources"),
]
for name, req, mut, expect in neg_a5:
    run_neg(name + " (" + req + ")", SYN[req], mut, _a5(req), expect)

# ---- A7 memory (SKIP when the memory dir is absent; the sweep then fails by design)
def mem_window(slug, n):
    """n consecutive all-ASCII-lowercase tokens of the slug's memory body, else None."""
    toks = words(mem_body(slug) or "")
    for i in range(len(toks) - n + 1):
        w = toks[i:i + n]
        if all(re.fullmatch(r"[a-z]+", x) for x in w):
            return w
    return None


def _fullwidth(w):
    """The first letter of the first word replaced by its fullwidth form (only NFKC folds it back)."""
    return [chr(ord(w[0][0]) - ord("a") + 0xFF41) + w[0][1:]] + w[1:]


def _paste(ws):
    """The words between two sentinel tokens that no memory file holds, so no run spills into neighbouring text."""
    return "Qzxv " + " ".join(ws) + " vxzq."


A7_PROSE_SLUG = next(t[len("(memory: \x60"):-2] for t in BY_REQ["INFRA-01"][10] if t.startswith("(memory: "))
if not os.path.isdir(MEMDIR):
    for nm in ("A7 invented slug in prose", "A7 invented slug in a Memory cell", "A7 8-word paste", "A7 uppercased paste",
               "A7 fullwidth paste", "A7 Rule paste from its own slug", "POSCTL A7 seven-word run passes"):
        skip(nm, "memory dir absent on this machine")
else:
    _a7 = lambda req: (lambda t: a7(t, req))
    run_neg("A7 invented slug in prose (INFRA-01)", SYN["INFRA-01"],
            lambda t: into_section(t, "Body", "As recorded (memory: \x60pattern_invented_for_negctl\x60)."), _a7("INFRA-01"),
            "memory slug does not resolve: pattern_invented_for_negctl")
    run_neg("A7 invented slug in a Memory cell (INFRA-02)", SYN["INFRA-02"],
            lambda t: mutate_row(t, GATE_HEADER, _is_gate_row, _set_cell(2, "\x60pattern_invented_for_negctl\x60")),
            _a7("INFRA-02"), "memory slug does not resolve")
    W8 = mem_window(A7_PROSE_SLUG, NGRAM)
    RW = mem_window(CENSUS_ROWS[0], NGRAM)
    if not W8 or not RW:
        fails += 1
        print("FAIL NEGCTL A7 paste controls  precondition: no run of %d lowercase words in a cited memory body" % NGRAM)
    else:
        for nm, ws in (("A7 8-word paste", W8), ("A7 uppercased paste", [x.upper() for x in W8]),
                       ("A7 fullwidth paste", _fullwidth(W8))):
            run_neg(nm + " (INFRA-01)", SYN["INFRA-01"], lambda t, ws=ws: into_section(t, "Body", _paste(ws)), _a7("INFRA-01"),
                    "shares 8 words with memory")
        run_neg("A7 Rule paste from its own slug (INFRA-02)", SYN["INFRA-02"],
                lambda t: mutate_row(t, GATE_HEADER, lambda c: _is_gate_row(c) and c[2] == "\x60" + CENSUS_ROWS[0] + "\x60",
                                     _set_cell(1, " ".join(RW) + ".")),
                _a7("INFRA-02"), "shares 8 words with its memory file")
        _s7 = into_section(SYN["INFRA-01"], "Body", _paste(W8[:7]))
        posctl("A7 seven-word run passes", a7(_s7, "INFRA-01") if _s7 != SYN["INFRA-01"] else ["mutation not applied"])

# ---- A8 links
_a8 = lambda t: a8(t, False)
neg_a8 = [
    ("A8 link to a missing doc", lambda t: into_section(t, "Body", "See [x](no-such-doc.md)."), "link target missing: no-such-doc.md"),
    ("A8 unregistered hub anchor", lambda t: into_section(t, "Body", "See [x](agpl-licensing-dependencies.md#lic-not-registered)."),
     "unregistered hub anchor"),
    ("A8 sibling link with a fragment", lambda t: into_section(t, "Body", "See [x](test-gate-map.md#section)."),
     "sibling link carries a fragment"),
    ("A8 backticked sibling path", lambda t: into_section(t, "Body", "See \x60research/test-gate-map.md\x60."),
     "backticked sibling path"),
]
for name, mut, expect in neg_a8:
    run_neg(name + " (INFRA-01)", SYN["INFRA-01"], mut, _a8, expect)
_no_sib = lambda f: f not in SIX and os.path.isfile(f)
_sl = into_section(SYN["INFRA-02"], "Body", "See [x](ci-signing-notarization.md).")
negctl("A8 full mode: a sibling target missing on disk (INFRA-02)", a8(SYN["INFRA-02"], True, _no_sib), a8(_sl, True, _no_sib),
       "link target missing: ci-signing-notarization.md")
posctl("A8 sibling target not checked outside full mode (INFRA-02)", a8(_sl, False, _no_sib))

# ---- A6 required citations: each requirement's first PD-11 token removed.
for req in BY_REQ:
    tok = BY_REQ[req][10][0]
    run_neg("A6 first required citation removed (%s): %s" % (req, tok), SYN[req], lambda t, tok=tok: t.replace(tok, ""),
            lambda t, req=req: a6(t, req), "required citation missing: " + tok)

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

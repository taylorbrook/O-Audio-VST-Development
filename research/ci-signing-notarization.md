---
title: "CI, signing and notarization failure map"
created: 2026-11-21
last_verified: 2026-11-21
summary: "Link map from each release-CI, code-signing and notarization failure family to the workflow or doc that enforces the rule and the memory slug that records it; the workflow file always wins over this map, so read the cited step instead of a copy of it."
domain: ci
type: reference
keywords:
  - ci
  - github-actions
  - release
  - codesign
  - notarization
  - release-tags
  - pluginval
  - changelog
stages: [4]
agents: [build]
status: current
plugins: [O-Octagon, O-Strata, O-ParametricEQ]
---

# CI, signing and notarization failure map

This map tells you which file enforces each release-CI rule and which memory slug records why, so a failed run can be traced to its cause without a copy of the workflow going stale here.

- Tag a release `<PluginName>-vX.Y.Z` only; any other shape pushes cleanly and starts no run. See [Tag glob and tag form](#tag-glob-and-tag-form).
- A macOS job that is cancelled with zero steps never got a runner; check the image name before reading logs. See [Runner image retirement](#runner-image-retirement).
- A green certificate import proves nothing until the identity checks pass; the signing secrets fail one rung at a time. See [Signing secret ladder](#signing-secret-ladder).
- A notary 403 about an agreement is an account action, not a CI fault. See [Notary failures](#notary-failures).
- `gh run rerun` replays the workflow at the tagged commit, so a CI fix needs a new tag. See [Release CI configures only the tagged plugin](#release-ci-configures-only-the-tagged-plugin).
- Release notes come from one bracket-form CHANGELOG section; normalise every heading or none. See [CHANGELOG heading form for release notes](#changelog-heading-form-for-release-notes).
- No workflow builds or runs a test target on push or pull request; the only test CI is a manual dispatch. See [What CI runs today](#what-ci-runs-today).

## Sources

| Path | Role |
|---|---|
| `.github/workflows/build-and-release.yml` | workflow |
| `.github/workflows/ci-tests.yml` | workflow |
| `.github/workflows/ui-static-gates.yml` | workflow |
| `.github/juce-version.txt` | enforcing file (JUCE pin) |
| `CLAUDE.md` | enforcing file (Rollback without branches; Plugin Cache Clearing) |
| `.claude/commands/publish.md` | command |
| `.claude/skills/plugin-publishing/SKILL.md` | skill |
| `.claude/skills/plugin-publishing/references/version-tagging.md` | skill (reference) |
| `.claude/skills/plugin-publishing/references/github-actions-setup.md` | skill (reference) |
| `plugins/O-Strata/tests/render-harness/main.cpp` | enforcing file (runner-load timing rows) |
| `plugins/O-Octagon/tests/unit/CMakeLists.txt` | cmake (no unit-test framework) |
| `research/agpl-licensing-dependencies.md` | research doc (lic-juce-security-releases) |
| `research/host-format-quirks.md` | research doc (host-au-cache, host-au-variant-shadowing) |
| (memory: `pattern_release_tag_format_must_match_ci_glob`) | memory slug |
| (memory: `pattern_release_tag_must_be_plugin_first_or_ci_never_fires`) | memory slug |
| (memory: `feedback_never_tag_unless_publish`) | memory slug |
| (memory: `pattern_ci_macos14_runner_retired`) | memory slug |
| (memory: `pattern_apple_signing_secrets_new_repo_ladder`) | memory slug |
| (memory: `pattern_ci_step_if_chain_skips_an_independent_check`) | memory slug |
| (memory: `pattern_release_ci_configures_all_siblings_fetchcontent`) | memory slug |
| (memory: `pattern_release_notes_extract_only_the_tagged_version`) | memory slug |
| (memory: `pattern_changelog_heading_must_be_bracket_form_and_partial_fix_is_worse`) | memory slug |
| (memory: `pattern_ci_pluginval10_catches_latent_nan`) | memory slug |
| (memory: `project_no_unit_test_framework_ci_never_runs_tests`) | memory slug |
| (memory: `pattern_absolute_slack_threshold_is_not_runner_portable`) | memory slug |
| (memory: `pattern_one_shot_latency_ratio_does_not_cancel_runner_load`) | memory slug |

All repo paths read at `f72c54ab11ad`.

## How to read this map

Each failure family below holds one or more entries of the same three-part form:

- **Rule**: one line, written for this map, saying what to do or what not to assume.
- **Enforced by**: the file that carries the rule today, as a repo path plus a `grep` token that finds the relevant step or comment in it, or a `CLAUDE.md` section name. Where no file can enforce the rule (an account action, a judgement about a timing row), the entry says so.
- **Memory**: the slug that records the incident behind the rule. Memory is the history; the enforcing file is the current truth.

The map never restates a workflow step.
Steps change on every CI fix, and a copied step here would keep describing the old behaviour after the workflow moved on.
To see what a step does, open the enforcing file and search for its token.

Authority, highest first: the workflow file at the pin, then `CLAUDE.md`, then the publish command and the plugin-publishing skill, then memory.
When two of them disagree, the workflow wins and the disagreement is a documentation bug in the lower source.

"As of `f72c54ab11ad` (2026-11-21)" marks a value that changes without notice (runner images, pinned action versions, the JUCE pin).
Read the current value from the cited file before relying on one.

Secrets are named only by the GitHub secret name the workflow itself uses.
No secret value, account identifier or signing-identity string appears in this map, and none should be added.

### Reading a red release run

Start from the symptom, then go to the family.

| Symptom | Family |
|---|---|
| The tag pushed, but no run appears in `gh run list` | [Tag glob and tag form](#tag-glob-and-tag-form) |
| The macOS job reads cancelled, with zero steps and equal start and end times | [Runner image retirement](#runner-image-retirement) |
| codesign reports that no identity was found after a clean import | [Signing secret ladder](#signing-secret-ladder) |
| The certificate import aborts on a duplicate keychain item | [Notary failures](#notary-failures) |
| notarytool returns 401, or 403 naming an agreement | [Notary failures](#notary-failures) |
| A check is missing from the run summary, with no error | [CI if: chains](#ci-if-chains) |
| Configure CMake fails inside another plugin's dependency fetch | [Release CI configures only the tagged plugin](#release-ci-configures-only-the-tagged-plugin) |
| A CI fix is on main, but a rerun of the release still fails the old way | [Release CI configures only the tagged plugin](#release-ci-configures-only-the-tagged-plugin) |
| The Release body is a single "Release Name vX" line, or the whole CHANGELOG | [CHANGELOG heading form for release notes](#changelog-heading-form-for-release-notes) |
| The Windows job fails on non-finite samples in a buffer | [pluginval-10 in CI](#pluginval-10-in-ci) |
| A timing row fails on the runner and passes locally | [pluginval-10 in CI](#pluginval-10-in-ci) |

## Failure families

### Tag glob and tag form

- **Rule** The release workflow fires only on a tag that contains `-v`, so a version-first tag creates no run and no Release. · **Enforced by** `.github/workflows/build-and-release.yml` (grep `'*-v*'`) · **Memory** (memory: `pattern_release_tag_format_must_match_ci_glob`)
- **Rule** The plugin directory is everything before the last `-v` and the version everything after it, so the plugin name must come first. · **Enforced by** `.github/workflows/build-and-release.yml` (grep `${TAG%-v*}`) · **Memory** (memory: `pattern_release_tag_must_be_plugin_first_or_ci_never_fires`)
- **Rule** Only the publish command creates a release tag; improvement and review work ends at commit and push. · **Enforced by** `CLAUDE.md` § "Rollback without branches" · **Memory** (memory: `feedback_never_tag_unless_publish`)

The same tag form is restated, and must stay in step, in three more places:

- `CLAUDE.md` § "Rollback without branches" names the plugin-first form and the legacy version-first tags that never built (grep `plugin name first`).
- `.claude/commands/publish.md` tags `{{PLUGIN_NAME}}-v{{VERSION}}` (grep `{{PLUGIN_NAME}}-v{{VERSION}}`).
- `.claude/skills/plugin-publishing/SKILL.md` (grep `Tag format:`) and its `references/version-tagging.md` (grep `PLUGIN_NAME="${TAG%-v*}"`), which shows the same parse the workflow runs.

A push that prints a new tag is not evidence of a release.
Confirm that a run exists for the tag before calling a publish done.
A path-scoped restore with `git restore --source=<tag>` works with either tag shape, so the legacy tags still serve rollback.

### Runner image retirement

- **Rule** A macOS job cancelled with zero steps means the requested image is gone; move the label and retag. · **Enforced by** `.github/workflows/build-and-release.yml` (grep `runs-on: macos-15`) · **Memory** (memory: `pattern_ci_macos14_runner_retired`)

The retirement is visible only in the job annotations, not in a log, because no step ever started.
Both build workflows carry the same macOS label at the pin: `.github/workflows/ci-tests.yml` (grep `runs-on: macos-15`).
The release workflow's own comment records why the label moved (grep `macos-14 image retired 2026-11`).
A label change is a CI fix, so the rerun rule under [Release CI configures only the tagged plugin](#release-ci-configures-only-the-tagged-plugin) applies: a new tag is needed.
The current labels are listed under [Volatile facts as of the pin](#volatile-facts-as-of-the-pin).

### Signing secret ladder

- **Rule** The signing identity name secret holds the bare name, because the codesign step builds the full identity string itself. · **Enforced by** `.github/workflows/build-and-release.yml` (grep `secrets.APPLE_IDENTITY_NAME`) · **Memory** (memory: `pattern_apple_signing_secrets_new_repo_ladder`)

Re-provisioning the signing secrets on a new repository fails one rung at a time.
Each fix lets the job get one step further before the next fault shows, so check every rung before the first run. Every token below is in `.github/workflows/build-and-release.yml`:

1. An empty secret. A secret set from a failed pipe is stored with no value and no error; the import step then decodes nothing (grep `secrets.MACOS_CERTIFICATE`).
2. A certificate file with no private key. The import succeeds and the keychain still holds no usable identity; the step fails fast on that (grep `0 valid identities`).
3. A missing intermediate certificate. The step adds Apple's intermediates itself and asserts a valid codesigning identity (grep `find-identity -v -p codesigning`).
4. A full identity string in the name secret. The codesign step wraps the name again and finds nothing; store the bare name (grep `secrets.APPLE_IDENTITY_NAME`).

The release workflow consumes eight secrets, listed by name in its header comment (grep `eight Apple signing secrets`).
That same header forbids any fork-reachable trigger on this workflow (grep `NEVER ADD A FORK-REACHABLE TRIGGER`), which is why test CI lives in a separate, secrets-free file.
A validate-only dispatch runs the macOS signing job too, so it tests a secrets change without a tag (grep `validate_only`).

### Notary failures

- **Rule** On the macos-15 image an import that reports a duplicate keychain item is skipped, and the identity checks are the gate. · **Enforced by** `.github/workflows/build-and-release.yml` (grep `already exists`) · **Memory** (memory: `pattern_ci_macos14_runner_retired`)
- **Rule** A notarytool 403 naming a missing or expired agreement is fixed by the Apple Account Holder accepting it, then a retag; no workflow change helps. · **Enforced by** no file (account action); the step that surfaces it is `.github/workflows/build-and-release.yml` (grep `notarytool submit`) · **Memory** (memory: `pattern_ci_macos14_runner_retired`)
- **Rule** A notarytool 401 means the Apple ID password secret is not a current app-specific password; test the pair locally before spending a run. · **Enforced by** `.github/workflows/build-and-release.yml` (grep `secrets.APPLE_ID_PASSWORD`) · **Memory** (memory: `pattern_apple_signing_secrets_new_repo_ladder`)

The duplicate-import entry sits here, beside the notary faults, because it surfaced in the same release as the agreement failure.
The macos-15 image already carries one of Apple's intermediate certificates, so a second import of it is reported as a duplicate.
At the pin each import in the release workflow is labelled and a duplicate is logged as a skip (grep `kc_import`); a real import failure still stops the step.
The step also requires the installer identity that productsign needs (grep `productsign needs the Installer identity too`).

Notarization runs twice in the macOS job, once for the signed bundles and once for the PKG (grep `name: Notarize PKG Installer`), and both submit with a wait (grep `--wait`).
A 403 fails the first submission, so nothing reaches the PKG step.

### CI if: chains

- **Rule** Write an independent later check as `!cancelled() && <condition>` so an earlier red step cannot hide it. · **Enforced by** `.github/workflows/ci-tests.yml` (grep `!cancelled() && inputs.plugin == 'O-Strata'`) · **Memory** (memory: `pattern_ci_step_if_chain_skips_an_independent_check`)

A plain `if:` on a step is implicitly ANDed with success of the steps before it.
Two checks written one after another are therefore a chain: the second is skipped when the first fails, and the run summary shows no failure for it.
At the pin the pattern is applied in three places:

- `.github/workflows/ci-tests.yml`, the orbit golden after the O-Strata harness (grep `name: Orbit golden`).
- `.github/workflows/ci-tests.yml`, the AU build and its auval step (grep `ON BOTH STEPS`).
- `.github/workflows/ui-static-gates.yml`, every gate after the first (grep `!cancelled()`).

The job still fails if either check fails; the guard only stops one failure from hiding another.
Keep a plain `if:` where the later step really consumes the earlier step's output.
When a red run is read, the per-step conclusions show `skipped` where the summary shows nothing.

### Release CI configures only the tagged plugin

- **Rule** Each release build skips every plugin directory except the tagged one, so a sibling's network fetch cannot break another plugin's release. · **Enforced by** `.github/workflows/build-and-release.yml` (grep `-DSKIP_PLUGINS="$SKIP"`) · **Memory** (memory: `pattern_release_ci_configures_all_siblings_fetchcontent`)

Both build jobs build the skip list from the tagged plugin name before Configure CMake (grep `SKIP_PLUGINS=$SKIP`).
The manual test workflow does the same from its `plugin` input (grep `SKIP_PLUGINS is constructed from the input`).
In both release jobs the skip list is seeded with O-Orbit before the loop adds the siblings (grep `SKIP="O-Orbit"`), so as of `f72c54ab11ad` (2026-11-21) a tag for O-Orbit itself configures no plugin and its release cannot build.
A rerun of a release run executes the workflow file of the tagged commit, not of main.
A CI fix therefore reaches an existing tag only by deleting that tag and tagging the fixed commit, and only while no Release exists for it.
A plugin whose own build fetches a network dependency is still exposed to that host when it is the plugin being released.

### CHANGELOG heading form for release notes

- **Rule** The release body is the one CHANGELOG section headed `## [<version>]`; other heading shapes yield bare notes. · **Enforced by** `.github/workflows/build-and-release.yml` (grep `Extract Release Notes`) · **Memory** (memory: `pattern_release_notes_extract_only_the_tagged_version`)
- **Rule** Normalise every version heading in a CHANGELOG at once; one bracketed heading above old-style ones turns the rest of the file into the notes. · **Enforced by** `.github/workflows/build-and-release.yml` (grep `captures until next ## [`) · **Memory** (memory: `pattern_changelog_heading_must_be_bracket_form_and_partial_fix_is_worse`)

The extractor starts at the tagged version's bracket heading and stops at the next bracket heading.
Two consequences follow:

- It is scoped to one version. A catch-up publish that ships several untagged versions describes only the newest one unless that section says what else it ships.
- It falls back to a one-line body when it finds no section (grep `NOTES="Release ${PLUGIN} v${VERSION}"`). Nothing in the run turns red.

The heading the publish flow writes is the bracket form in `.claude/skills/plugin-publishing/references/version-tagging.md` (grep `## [1.4.0] - 2026-01-24`).
A published Release body can be corrected afterwards with `gh release edit`, which needs no new tag and no rebuild.

### pluginval-10 in CI

- **Rule** The Windows release job gates the Release on pluginval at strictness 10, which finds output NaN that auval misses. · **Enforced by** `.github/workflows/build-and-release.yml` (grep `--strictness-level 10`) · **Memory** (memory: `pattern_ci_pluginval10_catches_latent_nan`)
- **Rule** A comparative timing row on a shared runner is a ratio with a duty-cycle witness that refuses a verdict on a contended machine, never an absolute slack constant. · **Enforced by** `plugins/O-Strata/tests/render-harness/main.cpp` (grep `machine contended, duty`) · **Memory** (memory: `pattern_absolute_slack_threshold_is_not_runner_portable`)
- **Rule** A single-event latency is asserted on its deterministic terms plus a generous hang guard; its milliseconds are printed, not gated. · **Enforced by** `plugins/O-Strata/tests/render-harness/main.cpp` (grep `HANG GUARD, not a budget`) · **Memory** (memory: `pattern_one_shot_latency_ratio_does_not_cancel_runner_load`)

The Release depends on the Windows job, so a pluginval failure blocks publication and burns the version tag.
Plugins released before this gate existed are the likely carriers of a latent NaN, so run the same strictness locally, more than once, before tagging one of them.
The manual test workflow runs the same validation on its Windows job (`.github/workflows/ci-tests.yml`, grep `Validate with pluginval (strictness 10)`).
pluginval at strictness 10 opens the editor, so on Windows a blank WebView fails as an editor-automation error or a timeout; auval never opens the editor.
The two timing entries sit here because their incidents came from runner load during the manual CI runs of the O-Strata harness; they are rules for writing such rows, and the harness is the one place that applies them at the pin.

## What CI runs today

As of `f72c54ab11ad` (2026-11-21) three workflows exist. None runs on a pull request.

| Workflow | Triggers | What it runs | Secrets |
|---|---|---|---|
| `.github/workflows/build-and-release.yml` | tag push matching the glob; manual validate-only dispatch | macOS VST3 and AU build, signing, notarization and PKG; Windows VST3 build, pluginval 10 and installer; Release creation | eight Apple signing secrets |
| `.github/workflows/ci-tests.yml` | manual dispatch only, one `plugin` choice | macOS probes and harnesses for the chosen plugin, an AU build and auval; Windows VST3 build and pluginval 10 | none |
| `.github/workflows/ui-static-gates.yml` | push to main; manual dispatch | Node-only i18n and UI gates over the checked-out sources | none |

**Release workflow.** The tag path always publishes; the dispatch path builds and validates and publishes nothing (grep `validate_only != 'true'`).
It never enables the test option (zero hits for `OUARICON_BUILD_TESTS` in the file at the pin) and builds only the format targets.
It runs no auval; the macOS job ends at the signed, notarized PKG.

**Manual test workflow.** Its header states the trigger policy: no build on push, dispatch by hand (grep `NO BUILD ON PUSH`).
The `plugin` input offers O-Octagon, O-Strata and O-ParametricEQ.
For O-Octagon the macOS job builds and runs the geometry and render probes, and the build itself is the gate for a compile-time golden (grep `name: Build test targets`).
For O-Strata it builds the render harness, runs every gate row and then the orbit golden (grep `name: Run render harness (--gate all)`).
For any choice it builds the AU and validates it with auval (grep `name: Install AU and validate (auval)`), and the Windows job builds the VST3 and runs pluginval 10.
O-ParametricEQ has no plugin-specific step, so it gets only the AU and VST3 validation.
Every other plugin's harness behind the shared test option has never run in CI (grep `37 carry the option`).

**UI static gates.** On every push to main the job recreates the configure-time module copies, then runs four Node gates. Each step is found in `.github/workflows/ui-static-gates.yml` by its command line:

- module copies first (grep `node scripts/sync-ui-modules.js`);
- the repo i18n consistency gate (grep `node scripts/check-i18n.js`);
- the French lint (grep `node scripts/i18n-fr-lint.js`);
- the Simplified Chinese lint (grep `node scripts/i18n-zh-lint.js`);
- the UI canon drift report, which never fails the job (grep `continue-on-error: true`).

Nothing is compiled, no JUCE is fetched and no secret is read.
The gate-by-gate view of these and of the local harnesses is in [test-gate-map](test-gate-map.md).

**What no workflow runs** (memory: `project_no_unit_test_framework_ci_never_runs_tests`):

- A unit-test framework. The repo has none; every `tests/` directory is a console-app harness, and the O-Octagon unit-test CMake file says so (`plugins/O-Octagon/tests/unit/CMakeLists.txt`, grep `THERE IS NO UNIT-TEST FRAMEWORK HERE`).
- Any build or test on push or pull request. The only automatic workflow on push is the Node-only UI gate set.
- An auval pass on the release path, and any human check that a Windows UI is correct.

Open gap: a secrets-free push and pull-request workflow that builds and runs the test targets does not exist; it is a recorded todo and is not designed here.

## Volatile facts as of the pin

Every value below is as of `f72c54ab11ad` (2026-11-21). Read the current value from the cited file; this table is not updated when the workflow is.

| Fact | Value at the pin | Read it from |
|---|---|---|
| Release macOS runner | `macos-15` | `.github/workflows/build-and-release.yml` (grep `runs-on: macos-15`) |
| Release Windows runner | `windows-latest` | `.github/workflows/build-and-release.yml` (grep `runs-on: windows-latest`) |
| Release tag-parse and publish jobs | `ubuntu-latest` | `.github/workflows/build-and-release.yml` (grep `runs-on: ubuntu-latest`) |
| Test workflow runners | `macos-15` and `windows-latest` | `.github/workflows/ci-tests.yml` (grep `runs-on: macos-15`) |
| UI gate runner and Node | `ubuntu-latest`, Node 24 | `.github/workflows/ui-static-gates.yml` (grep `node-version: 24`) |
| checkout action | commit-SHA pin, commented v4 (v4.4.0) | `.github/workflows/build-and-release.yml` (grep `# v4 (v4.4.0)`) |
| upload-artifact action | commit-SHA pin, commented v4 (v4.6.2) | `.github/workflows/build-and-release.yml` (grep `# v4 (v4.6.2)`) |
| download-artifact action | commit-SHA pin, commented v4 (v4.3.0) | `.github/workflows/build-and-release.yml` (grep `# v4 (v4.3.0)`) |
| GitHub Release action | commit-SHA pin, commented v2 (v2.6.2) | `.github/workflows/build-and-release.yml` (grep `# v2 (v2.6.2)`) |
| UI gate actions | tag pins `@v4`, not commit SHAs | `.github/workflows/ui-static-gates.yml` (grep `actions/setup-node@v4`) |
| pluginval | Tracktion's 1.0.3 Windows build, downloaded per run | `.github/workflows/build-and-release.yml` (grep `pluginval_Windows.zip`) |
| JUCE | 8.0.15 | `.github/juce-version.txt`; both build workflows read it in a step named Read JUCE version |

The release and test workflows pin third-party actions to commit SHAs because they run next to the signing secrets or share the release workflow's setup; the UI gate workflow holds no secrets and uses tag pins.
The plugin-publishing skill's `references/github-actions-setup.md` still lists the retired macOS image (grep `macos-14`); the workflow wins.
The JUCE pin lives in one file so the two build workflows cannot drift apart; the JUCE security releases after 8.0.15 are a deferred licensing and upgrade decision, recorded in [lic-juce-security-releases](agpl-licensing-dependencies.md#lic-juce-security-releases).

## Related hubs

- JUCE security releases after the pin: [lic-juce-security-releases](agpl-licensing-dependencies.md#lic-juce-security-releases).
- The local install sequence in `CLAUDE.md` § "Plugin Cache Clearing" is the AU cache and bundle-variant behaviour described in [host-au-cache](host-format-quirks.md#host-au-cache) and [host-au-variant-shadowing](host-format-quirks.md#host-au-variant-shadowing).
- The harnesses and gates the test workflows run, gate by gate: [test-gate-map](test-gate-map.md).

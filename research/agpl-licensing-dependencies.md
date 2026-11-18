---
title: "AGPL licensing and dependencies"
created: 2026-11-18
domain: licensing
type: reference
keywords:
  - agpl
  - licensing
  - dependencies
  - pay-what-you-want
  - spdx
  - saf
  - vst3-sdk
  - juce-licence
  - security-releases
summary: "Canonical record of the project's AGPL-3.0 licensing position: why JUCE is taken under AGPLv3, the pay-what-you-want context, every dependency linked today and its licence read from source, SAF per-module licences, the VST3 SDK and JUCE licences, and the deferred JUCE 8.0.16 / 8.0.17 security releases. Project position, not legal advice."
stages: [0, 4]
agents: [build, research]
status: current
---

# AGPL licensing and dependencies

- This hub records the project's own licensing position and the facts behind it; it is not legal advice. See [lic-agpl-position](#lic-agpl-position).
- Every plugin and the build system are AGPL-3.0-or-later, with JUCE taken under its AGPLv3 option; DRM, activation or iLok-style schemes and proprietary-only SDKs are ruled out. See [lic-agpl-position](#lic-agpl-position).
- O-Orbit builds only SAF's ISC core modules; `saf_sofa_reader` is ISC, `saf_tracker` and `saf_hades` are GPL-2.0-or-later, and all three are switched off. See [lic-saf-module-licences](#lic-saf-module-licences).

## How this hub is sourced

- **As of.** Repo facts are as of `5d7577c8` (2026-11-18) unless a section names another commit. A pin bump, a new `FetchContent_Declare`, a new submodule or a new bundled asset means re-reading the source; this hub claims nothing about future upstream licence changes.
- **Licence facts** are an SPDX id plus a source: a repo path, a JUCE-relative path read from the local JUCE checkout at the pin in `.github/juce-version.txt`, or a URL with its fetch date.
- **Judgments** about combining licences begin with "Project position:". They record what this project does and why; they are not instructions to anyone else.

## Position

<a id="lic-agpl-position"></a>
### AGPL-3.0 position

**Project licence.** The root `LICENSE` is the GNU Affero General Public License, version 3 (grep token `GNU AFFERO GENERAL PUBLIC LICENSE`), installed 2026-08-01. Source files carry the notice that `scripts/add-agpl-headers.py` writes, whose SPDX line is `SPDX-License-Identifier: AGPL-3.0-or-later` and whose grant reads "(at your option) any later version". The script skips third-party files (its `EXCLUDE_SUBSTRINGS` and `FOREIGN_NOTICE` checks), so JUCE-owned files keep their own headers. SPDX id: `AGPL-3.0-or-later`.

**Why JUCE is taken under AGPLv3.** JUCE 8 is dual-licensed: AGPLv3 or the commercial JUCE 8 licence. README.md (section License) and PUBLIC-RELEASE-READINESS.md (section 5.2, "The JUCE licensing question") give two reasons for the AGPLv3 option:

1. The repo redistributes JUCE-owned source: two patched files under `vendored/JUCE-overrides/` and the JUCE WebView JavaScript copied into each plugin's `js/juce/` folder. The commercial licence forbids distributing the Framework or a subset of it on its own (section 1.17); AGPLv3 permits redistribution.
2. The free Starter tier has an annual revenue limit that counts donations, so pay-what-you-want income would count against it. AGPLv3 has no revenue limit.

**What the position rules out.**

- Project position: no DRM, copy protection or technological measure that restricts users is added to any plugin. AGPLv3 section 3 ("Protecting Users' Legal Rights From Anti-Circumvention Law", in `LICENSE`) waives the right to forbid circumvention of such measures, and section 10 (grep token `further restrictions`) forbids imposing further restrictions on the rights the licence grants.
- Project position: no activation server, licence-key check, online validation or iLok-style dongle scheme ships in a plugin. Such a check would be AGPL-licensed code that every recipient may remove (sections 2 and 10 of `LICENSE`).
- Project position: no proprietary-only SDK or library is linked into a plugin. A binary's "Corresponding Source" must include the source of every library it links except System Libraries (`LICENSE` section 1, grep token `System Libraries`); a library available only without source cannot meet that (https://www.gnu.org/licenses/gpl-faq.html#FSWithNFLibs, fetched 2026-11-18). Operating-system frameworks such as Apple Accelerate fall under the System Libraries exception (https://www.gnu.org/licenses/gpl-faq.html#SystemLibraryException, fetched 2026-11-18).

**Compatibility records.**

- Project position: GPL-3.0 code can be combined with this AGPL-3.0 project. Section 13 of `LICENSE` (grep token `Use with the GNU General Public License`) permits linking or combining with a work under GPLv3, and the FSF licence list says the same for both directions (https://www.gnu.org/licenses/license-list.html#AGPLv3.0, fetched 2026-11-18).
- Project position: GPL-2.0-only code cannot be combined with this project; GPL-2.0-or-later code can, taken under GPLv3 (https://www.gnu.org/licenses/license-list.html#GPLv2, fetched 2026-11-18).
- Project position: ISC, Expat (MIT), BSD-2-Clause, BSD-3-Clause, BSL-1.0 and Apache-2.0 code can be combined with this project; the FSF lists each as GPLv3-compatible (https://www.gnu.org/licenses/license-list.html, entries `#ISC`, `#Expat`, `#FreeBSD`, `#ModifiedBSD`, `#boost`, `#apache2`, fetched 2026-11-18). MPL-2.0 code (Eigen) combines through MPL-2.0 section 3.3 (same page, `#MPL-2.0`, fetched 2026-11-18).
- Project position: fonts under OFL-1.1 can be bundled with this project; the FSF lists the OFL as a free licence for fonts (same page, `#SILOFL`, fetched 2026-11-18).

## Dependencies

<a id="lic-saf-module-licences"></a>
### SAF per-module licences

As of `5d7577c8` (2026-11-18), submodule `plugins/O-Orbit/libs/SAF` at `b6fe1882` (tag v1.3.4), the commit `.gitmodules` and `git ls-tree HEAD` name.

SAF's own `LICENSE.md` (in the submodule) says the framework is ISC by default and becomes GPLv2 when an optional GPL module is enabled. `framework/include/saf.h` encodes that rule: `SAF_LICENSE_STRING` is `"GNU GPLv2"` only when `SAF_ENABLE_TRACKER_MODULE` or `SAF_ENABLE_HADES_MODULE` is defined, otherwise `"ISC"`. Each module's licence below is read from its own header, never from a planning note.

| Module | SPDX id | Header and grep token | Built in O-Orbit |
|---|---|---|---|
| saf_utilities | ISC | `plugins/O-Orbit/libs/SAF/framework/modules/saf_utilities/saf_utilities.h`, `@license ISC` | yes (core) |
| saf_cdf4sap | ISC | `plugins/O-Orbit/libs/SAF/framework/modules/saf_cdf4sap/saf_cdf4sap.h`, `@license ISC` | yes (core) |
| saf_hoa | ISC | `plugins/O-Orbit/libs/SAF/framework/modules/saf_hoa/saf_hoa.h`, `@license ISC` | yes (core) |
| saf_hrir | ISC | `plugins/O-Orbit/libs/SAF/framework/modules/saf_hrir/saf_hrir.h`, `@license ISC` | yes (core) |
| saf_reverb | ISC | `plugins/O-Orbit/libs/SAF/framework/modules/saf_reverb/saf_reverb.h`, `@license ISC` | yes (core) |
| saf_sh | ISC | `plugins/O-Orbit/libs/SAF/framework/modules/saf_sh/saf_sh.h`, `@license ISC` | yes (core) |
| saf_vbap | ISC | `plugins/O-Orbit/libs/SAF/framework/modules/saf_vbap/saf_vbap.h`, `@license ISC` | yes (core) |
| saf_sofa_reader | ISC | `plugins/O-Orbit/libs/SAF/framework/modules/saf_sofa_reader/saf_sofa_reader.h`, `@license ISC` | no: `SAF_ENABLE_SOFA_READER_MODULE OFF` |
| saf_tracker | GPL-2.0-or-later | `plugins/O-Orbit/libs/SAF/framework/modules/saf_tracker/saf_tracker.h`, `either version 2 of the License, or (at your` | no: `SAF_ENABLE_TRACKER_MODULE OFF` |
| saf_hades | GPL-2.0-or-later | `plugins/O-Orbit/libs/SAF/framework/modules/saf_hades/saf_hades.h`, `either version 2 of the License, or (at your` | no: `SAF_ENABLE_HADES_MODULE OFF` |

- **Which modules are built.** `plugins/O-Orbit/CMakeLists.txt` sets the three `SAF_ENABLE_*` options to `OFF` with `CACHE BOOL "" FORCE` before `add_subdirectory(libs/SAF/framework saf_build)` (grep token `SAF_ENABLE_`). With all three off, `saf.h` defines `SAF_LICENSE_STRING` as `"ISC"`, so the SAF code in O-Orbit is the seven core modules only.
- **saf_sofa_reader is settled as ISC.** Its header carries the ISC permission text ("Permission to use, copy, modify, and/or distribute this software for any purpose with or without fee is hereby granted") and the tag `@license ISC`, and `saf.h` lists it as "saf_sofa_reader (ISC License)" under the optional modules. The GPLv2 reading in one older research doc is wrong; only `saf_tracker` and `saf_hades` are GPL.
- **Third-party code inside the core modules.** Several core headers name adapted code under BSD-3-Clause (for example `saf_sh.h` and `saf_vbap.h`, grep token `BSD-3-Clause License`) or MIT (`saf_utilities.h`). The obligation is to keep those notices.
- **Performance library.** On macOS the SAF build links Apple Accelerate when `SAF_PERFORMANCE_LIB` is unset (`plugins/O-Orbit/libs/SAF/framework/CMakeLists.txt`, grep token `SAF_USE_APPLE_ACCELERATE`). On Windows SAF requires `SAF_PERFORMANCE_LIB` to be set; the release workflow skips O-Orbit in its configure step (`.github/workflows/build-and-release.yml`, grep token `SKIP="O-Orbit"`).
- Project position: the seven ISC core modules combine with this AGPL-3.0 project, keeping SAF's ISC notice (https://www.gnu.org/licenses/license-list.html#ISC, fetched 2026-11-18).
- Project position: `saf_tracker` and `saf_hades` could also be combined, because their headers grant GPL-2.0-or-later and the later-version grant allows GPLv3, which section 13 of `LICENSE` lets this project combine with (https://www.gnu.org/licenses/license-list.html#GPLv2, fetched 2026-11-18). Enabling either would turn SAF's own licence string to GPLv2 and would need this table re-read; neither is enabled as of `5d7577c8`.

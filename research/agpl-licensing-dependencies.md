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
last_verified: 2026-11-18
juce_version: "8.0.15"
stages: [0, 4]
agents: [build, research]
status: current
---

# AGPL licensing and dependencies

- This hub records the project's own licensing position and the facts behind it; it is not legal advice. See [lic-agpl-position](#lic-agpl-position).
- Every plugin and the build system are AGPL-3.0-or-later, with JUCE taken under its AGPLv3 option; DRM, activation or iLok-style schemes and proprietary-only SDKs are ruled out. See [lic-agpl-position](#lic-agpl-position).
- Every plugin is free and pay-what-you-want; AGPL-3.0 lets the project charge any price or none, with source for every release. See [lic-pwyw](#lic-pwyw).
- Linked dependencies are permissive (ISC, MIT, BSD, Apache-2.0, MPL-2.0, OFL-1.1) or JUCE's AGPLv3 option; GPL-3.0 and AGPL-3.0 code such as IEM and Essentia is usable but not linked. See [lic-permitted-dependencies](#lic-permitted-dependencies).
- O-Orbit builds only SAF's ISC core modules; `saf_sofa_reader` is ISC, `saf_tracker` and `saf_hades` are GPL-2.0-or-later, and all three are switched off. See [lic-saf-module-licences](#lic-saf-module-licences).
- The VST3 SDK bundled in JUCE 8.0.15 is MIT-licensed (Steinberg); the old proprietary-or-GPLv3 terms no longer apply. See [lic-vst3-sdk-licence](#lic-vst3-sdk-licence).
- JUCE is dual-licensed AGPLv3 or commercial EULA (Starter, Indie, Pro, Educational); the project uses the AGPLv3 option, so no tier or revenue limit applies. See [lic-juce-licence-tiers](#lic-juce-licence-tiers).
- JUCE 8.0.16 hardens String input and 8.0.17 hardens XML, JSON, WAV and AIFF parsing; the pin stays 8.0.15, a deferred decision owned by the maintainer. See [lic-juce-security-releases](#lic-juce-security-releases).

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
2. The free Starter tier has an annual revenue limit that counts donations, so pay-what-you-want income would count against it (see [lic-pwyw](#lic-pwyw) and [lic-juce-licence-tiers](#lic-juce-licence-tiers)). AGPLv3 has no revenue limit.

**What the position rules out.**

- Project position: no DRM, copy protection or technological measure that restricts users is added to any plugin. AGPLv3 section 3 ("Protecting Users' Legal Rights From Anti-Circumvention Law", in `LICENSE`) waives the right to forbid circumvention of such measures, and section 10 (grep token `further restrictions`) forbids imposing further restrictions on the rights the licence grants.
- Project position: no activation server, licence-key check, online validation or iLok-style dongle scheme ships in a plugin. Such a check would be AGPL-licensed code that every recipient may remove (sections 2 and 10 of `LICENSE`). The activation workflow the project once had was removed when it moved to pay-what-you-want (see the `/add-licensing` record in [lic-permitted-dependencies](#lic-permitted-dependencies)).
- Project position: no proprietary-only SDK or library is linked into a plugin. A binary's "Corresponding Source" must include the source of every library it links except System Libraries (`LICENSE` section 1, grep token `System Libraries`); a library available only without source cannot meet that (https://www.gnu.org/licenses/gpl-faq.html#FSWithNFLibs, fetched 2026-11-18). Operating-system frameworks such as Apple Accelerate fall under the System Libraries exception (https://www.gnu.org/licenses/gpl-faq.html#SystemLibraryException, fetched 2026-11-18).

**Compatibility records.**

- Project position: GPL-3.0 code can be combined with this AGPL-3.0 project. Section 13 of `LICENSE` (grep token `Use with the GNU General Public License`) permits linking or combining with a work under GPLv3, and the FSF licence list says the same for both directions (https://www.gnu.org/licenses/license-list.html#AGPLv3.0, fetched 2026-11-18).
- Project position: GPL-2.0-only code cannot be combined with this project; GPL-2.0-or-later code can, taken under GPLv3 (https://www.gnu.org/licenses/license-list.html#GPLv2, fetched 2026-11-18).
- Project position: ISC, Expat (MIT), BSD-2-Clause, BSD-3-Clause, BSL-1.0 and Apache-2.0 code can be combined with this project; the FSF lists each as GPLv3-compatible (https://www.gnu.org/licenses/license-list.html, entries `#ISC`, `#Expat`, `#FreeBSD`, `#ModifiedBSD`, `#boost`, `#apache2`, fetched 2026-11-18). MPL-2.0 code (Eigen) combines through MPL-2.0 section 3.3 (same page, `#MPL-2.0`, fetched 2026-11-18).
- Project position: fonts under OFL-1.1 can be bundled with this project; the FSF lists the OFL as a free licence for fonts (same page, `#SILOFL`, fetched 2026-11-18).

<a id="lic-pwyw"></a>
### Pay-what-you-want context

**The model.** README.md says every plugin is free and pay-what-you-want and that there is no paid tier and no licence to buy (sections Support and License); users who want to pay contribute through the support link there. The project adopted this model in June 2026 and then removed its activation-based licensing (quick tasks `260622-pwy` and `260623-bmr`; see the `/add-licensing` record in [lic-permitted-dependencies](#lic-permitted-dependencies)).

**Why it shaped the JUCE choice.** The JUCE Starter tier's revenue limit counts donations and pay-what-you-want income, so a free catalogue funded by contributions would have to track that income against the limit and move to a paid tier on crossing it; the AGPLv3 option has no such limit (memory: `project_juce_agplv3_election_pwyw`; PUBLIC-RELEASE-READINESS.md section 5.2, "The second reason, specific to pay-what-you-want").

- Project position: charging, donations and pay-what-you-want are compatible with AGPL-3.0. Section 4 of `LICENSE` (grep token `charge any price or no price`) allows any price or none for each copy conveyed.
- Project position: every distributed binary is AGPL-3.0, and its Corresponding Source is this public repository at the release tag (`LICENSE` section 6, "Conveying Non-Source Forms"). A contribution buys nothing extra: no feature, build or licence is gated on payment.
- No revenue figures, payment-provider details or account details are recorded in this hub.

## Dependencies

<a id="lic-permitted-dependencies"></a>
### Permitted dependencies

The first table is derived from the repo: `.gitmodules`, every `FetchContent_Declare` in a tracked `CMakeLists.txt` (O-Texture and O-TextureForge only; O-Octagon has none), `git show HEAD:modules/registry.yaml`, and the fonts, data and libraries the plugins ship. No `.dylib`, `.dll` or `.so` file is tracked; the only shipped runtime library is downloaded at configure time. Versions come from the pin file named in each row.

#### Linked today

As of `5d7577c8` (2026-11-18). Rows marked "build only" are fetched at configure time and do not end up in a plugin binary.

| Dependency | SPDX id | Licence source | Version | Used by | Obligation |
|---|---|---|---|---|---|
| JUCE | AGPL-3.0-only (JUCE's AGPLv3 option; the JUCE grant names version 3 with no later-version clause) | `LICENSE.md` in the local JUCE checkout, "dual-licensed under the AGPLv3 and the commercial JUCE licence"; module headers such as `modules/juce_core/juce_core.h`, "You may also use this code under the terms of the AGPLv3" | 8.0.15 (`.github/juce-version.txt`) | every plugin; `vendored/JUCE-overrides/` and each plugin's `js/juce/` copies | Keep JUCE's own headers; ship source under AGPL-3.0; see [lic-juce-licence-tiers](#lic-juce-licence-tiers) |
| Third-party code bundled inside JUCE (FLAC, Ogg Vorbis, zlib, pnglib, jpeglib, HarfBuzz, SheenBidi, CHOC with QuickJS) | BSD-3-Clause, Zlib, IJG, MIT, Apache-2.0, ISC (per component) | `LICENSE.md` in the local JUCE checkout, section "The JUCE Framework Dependencies" | as bundled in JUCE 8.0.15 | every plugin, as far as each links the owning JUCE module | Keep each component's notice |
| VST3 SDK | MIT | `modules/juce_audio_processors_headless/format_types/VST3_SDK/LICENSE.txt` in the local JUCE checkout | as bundled in JUCE 8.0.15 | every plugin's VST3 build | Keep Steinberg's MIT notice; see [lic-vst3-sdk-licence](#lic-vst3-sdk-licence) |
| AudioUnitSDK | Apache-2.0 | `modules/juce_audio_plugin_client/AU/AudioUnitSDK/LICENSE.txt` in the local JUCE checkout | as bundled in JUCE 8.0.15 | every plugin's AU build (macOS) | Keep the Apache-2.0 notice |
| Spatial_Audio_Framework (core modules) | ISC | `plugins/O-Orbit/libs/SAF/LICENSE.md` and module headers | v1.3.4, submodule `b6fe1882` (`.gitmodules`, `git ls-tree`) | O-Orbit | Keep the ISC and adapted-code notices; see [lic-saf-module-licences](#lic-saf-module-licences) |
| Apple Accelerate | none (macOS system framework) | `plugins/O-Orbit/libs/SAF/framework/CMakeLists.txt`, grep token `SAF_USE_APPLE_ACCELERATE` | ships with macOS | O-Orbit (macOS) | None: a System Library under `LICENSE` section 1 |
| nanoflann | BSD-2-Clause | https://raw.githubusercontent.com/jlblancoc/nanoflann/1.10.1/COPYING (fetched 2026-11-18) | 1.10.1 (`plugins/O-TextureForge/CMakeLists.txt`, `GIT_TAG`) | O-TextureForge | Keep the copyright and licence notice |
| umappp | BSD-2-Clause | https://raw.githubusercontent.com/libscran/umappp/v3.3.2/LICENSE (fetched 2026-11-18) | v3.3.2 (`plugins/O-TextureForge/CMakeLists.txt`, `GIT_TAG`) | O-TextureForge | Keep the copyright and licence notice |
| Eigen | MPL-2.0 (some files BSD) | https://gitlab.com/libeigen/eigen/-/raw/5.0.0/COPYING.README (fetched 2026-11-18) | 5.0.0, the `GIT_TAG` in umappp's `extern/CMakeLists.txt` | O-TextureForge (header-only, through umappp) | Keep MPL-2.0 files under MPL-2.0 and say where their source is (MPL-2.0 section 3.3) |
| aarand, subpar, sanisizer, knncolle, irlba | MIT | `LICENSE` at each upstream default branch on GitHub (LTLA, knncolle and libscran orgs, fetched 2026-11-18) | unpinned: umappp's `extern/CMakeLists.txt` fetches each at `GIT_TAG master` | O-TextureForge (header-only, through umappp) | Keep each MIT notice; a fresh configure may pull newer code |
| anira | Apache-2.0 | https://raw.githubusercontent.com/anira-project/anira/v2.1.0/LICENSE (fetched 2026-11-18) | v2.1.0 (`plugins/O-Texture/CMakeLists.txt`, `GIT_TAG`) | O-Texture, build only: the fetch provisions ONNX Runtime and anira is not linked (comment above its `FetchContent_Declare`) | None in shipped binaries |
| moodycamel concurrentqueue, nlohmann json | BSD-2-Clause OR BSL-1.0; MIT | https://raw.githubusercontent.com/cameron314/concurrentqueue/v1.0.4/LICENSE.md and https://raw.githubusercontent.com/nlohmann/json/v3.12.0/LICENSE.MIT (fetched 2026-11-18) | the `GIT_TAG` values in the anira v2.1.0 `CMakeLists.txt` | O-Texture, build only (fetched with anira, not linked) | None in shipped binaries |
| ONNX Runtime | MIT | https://pypi.org/pypi/onnxruntime/1.19.2/json, field `license` (fetched 2026-11-18); the release archive also carries `LICENSE` and `ThirdPartyNotices.txt` | 1.19.2 (`plugins/O-Texture/CMakeLists.txt`, `ONNXRUNTIME_VERSION`) | O-Texture: the shared library is copied into the bundle's `Contents/Frameworks` on macOS | Ship the MIT notice and the third-party notices with the plugin |
| EB Garamond fonts | OFL-1.1 | `modules/ui/eb-garamond/OFL.txt`; module licence split in `modules/ui/eb-garamond/module.yaml` | eb-garamond module 1.0.0 (`git show HEAD:modules/registry.yaml`) | 45 plugins (CMakeLists naming `modules/ui/eb-garamond/fonts`, `git grep` at `5d7577c8`) | Keep `OFL.txt` and the copyright line with the fonts; the files are an OFL Modified Version, and `OFL.txt` declares no Reserved Font Name |
| O-TextureForge web UI bundle (regl-scatterplot, regl, pub-sub-es and their dependencies) | MIT, ISC (earcut, KDBush) | `plugins/O-TextureForge/Source/ui/package-lock.json` (`license` fields) and `plugins/O-TextureForge/Source/ui/public/js/app.bundle.js.LICENSE.txt` | regl-scatterplot 1.15.0 and the rest as locked in `package-lock.json` | O-TextureForge | Keep the notices webpack extracted into `app.bundle.js.LICENSE.txt` |
| SADIE II D1 binaural filters (data) | Apache-2.0 | `plugins/O-simpleAmbisonics/scripts/FILTERS.md` and the provenance block in `plugins/O-simpleAmbisonics/Source/dsp/BinauralFilterData.h` (grep token `Licensed under the Apache License`) | Zenodo record 12092466, sha256 recorded in the same header | O-simpleAmbisonics | Keep the University of York copyright and Apache-2.0 notice |
| Public-domain images | none (public domain) | `plugins/O-Bitrot/Source/ui/public/img/PROVENANCE.md`, `plugins/O-Emulator/Source/ui/public/img/PROVENANCE.md` | as recorded in each file | O-Bitrot, O-Emulator | None; provenance kept in the repo |

`git show HEAD:modules/registry.yaml` lists one shared module carrying third-party content, eb-garamond; every other shared module is project code under AGPL-3.0-or-later. Moodycamel's queue, which older notes list as a linked dependency, is reached only through the build-only anira fetch.

#### Usable under AGPL-3.0, not linked

Upstream licences read on 2026-11-18 at the default-branch commit named in each row. None of these is pinned or fetched by the repo.

| Dependency | SPDX id | Licence source | Version | Used by | Obligation |
|---|---|---|---|---|---|
| Essentia | AGPL-3.0-or-later | https://raw.githubusercontent.com/MTG/essentia/master/COPYING.txt and the header of `src/essentia/essentia.h` ("either version 3 of the License, or (at your option) any later version"), fetched 2026-11-18, `master` at `df27f949` | not pinned | none | If linked: whole plugin stays AGPL-3.0; keep Essentia's notices |
| IEM Plug-in Suite | GPL-3.0-or-later | https://git.iem.at/audioplugins/IEMPluginSuite/-/raw/master/LICENSE and the header of `AllRADecoder/Source/PluginProcessor.h`, fetched 2026-11-18 | not pinned | none | If code is taken: combine under `LICENSE` section 13; keep IEM's notices |
| Capicola | AGPL-3.0-only | https://raw.githubusercontent.com/heavylight-industries/capicola/main/LICENSE and its README section License ("GNU Affero General Public License v3.0", no later-version grant found), fetched 2026-11-18, `main` at `8c64e855` | not pinned | none (reference code for adaptive grain length) | If code is taken: same licence version as this project; keep its notices |
| Hairball | AGPL-3.0-or-later | https://raw.githubusercontent.com/SpeakingColors/hairball/main/LICENSE and its README section License ("AGPL-3.0-or-later"), fetched 2026-11-18, `main` at `20ab8228` | not pinned | none (reference for test setup) | If code is taken: keep its notices |

**What is permitted, and what is not.**

- Project position: a dependency is permitted when its licence is AGPL-3.0, GPL-3.0 (through `LICENSE` section 13), GPL-2.0-or-later taken as GPLv3, or a GPLv3-compatible permissive licence, and its notices are kept. The compatibility sources are in [lic-agpl-position](#lic-agpl-position).
- Project position: Essentia, the IEM Plug-in Suite, Capicola and Hairball are usable on those terms; adopting one means adding a row to the first table with its pin.
- Project position: GPL-2.0-only code, proprietary-only SDKs and binary-only libraries are not permitted, with operating-system frameworks as the System Libraries exception.
- Project position: DRM, copy protection and licence activation components are not permitted in any plugin, whatever their licence.
- Project position: JUCE's `LICENSE.md` lists the AAX SDK and the ASIO SDK as "Proprietary ... License/GPLv3". Neither is built: every plugin's `FORMATS` line reads `VST3 AU Standalone` (49 of 49 plugin `CMakeLists.txt`, `git grep` at `5d7577c8`), and no tracked CMake file or workflow sets `JUCE_ASIO`, which defaults to 0 in `modules/juce_audio_devices/juce_audio_devices.h` in the local JUCE checkout. Adding either would need this table re-read.

**The `/add-licensing` workflow at HEAD.** As of `5d7577c8` there is no `/add-licensing` command in `.claude/commands/`, no skill in `.claude/skills/`, no agent and no script of that name, no shared licensing module (its old `core/licensing` folder under `modules/` is gone), and no `OUARICON_LICENSING` flag in any plugin source, shared module, root `CMakeLists.txt` or workflow. Its history:

- `3fcfab52` (2026-06-22, quick task `260622-pwy`): the CI licensing gate in `.github/workflows/build-and-release.yml` was disabled when the project moved to pay-what-you-want.
- `d43a7010` (2026-06-23, quick task `260623-bmr`): the licensing module was deleted. It did licence-key activation against an online backend, offline validation with a signed token, periodic re-validation and an editor overlay until activated, behind a compile flag that was off by default.
- `83f74130` (2026-06-23, same task): the `add-licensing` skill that wired that module into a plugin was deleted.

The project's `CLAUDE.md` (section Project Structure) still names `/add-licensing {PluginFolder} {product-id}`, and plugin CHANGELOG entries from before June 2026 describe the old flag. Project position: the removed workflow was an activation scheme of the kind [lic-agpl-position](#lic-agpl-position) rules out, and none of it remains in code at `5d7577c8`.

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

## JUCE and the plugin SDKs

<a id="lic-vst3-sdk-licence"></a>
### VST3 SDK licence

**Licence.** The VST3 SDK that JUCE 8.0.15 bundles is MIT-licensed: `modules/juce_audio_processors_headless/format_types/VST3_SDK/LICENSE.txt` in the local JUCE checkout opens with "MIT License" and "Copyright (c) 2025, Steinberg Media Technologies GmbH", and JUCE's `LICENSE.md` lists "VST3 ... (MIT)" among its dependencies. The bundled `README.md` beside it is headed "Welcome to VST SDK 3.8.x". SPDX id: `MIT`.

**Earlier terms.** Before 3.8 the SDK was dual-licensed under the proprietary Steinberg VST3 License or GPL-3.0 (https://raw.githubusercontent.com/steinbergmedia/vst3sdk/v3.7.14_build_55/LICENSE.txt, fetched 2026-11-18); the 3.8.0 tag carries the MIT text (https://raw.githubusercontent.com/steinbergmedia/vst3sdk/v3.8.0_build_66/LICENSE.txt, fetched 2026-11-18). Notes that call the SDK "proprietary" or "GPLv3" describe the old terms, not the copy JUCE 8.0.15 builds.

**Trademark.** The MIT grant covers the code. Use of the "VST" name or logo follows Steinberg's separate trademark rules (bundled `README.md`, section "Trademark and Logo Usage", and `VST3_Usage_Guidelines.pdf` in the same folder).

- Project position: the MIT-licensed VST3 SDK combines with this AGPL-3.0 project, keeping Steinberg's notice (https://www.gnu.org/licenses/license-list.html#Expat, fetched 2026-11-18).

<a id="lic-juce-licence-tiers"></a>
### JUCE licence tiers

**What the shipped file says.** `LICENSE.md` in the local JUCE checkout (JUCE 8.0.15, the pin in `.github/juce-version.txt`) says the JUCE Framework modules are "dual-licensed under the AGPLv3 and the commercial JUCE licence", and that anyone not licensing them under the AGPLv3 is bound by the JUCE 8 End User Licence Agreement (section "The JUCE Licence"). Module headers repeat the AGPLv3 option ("You may also use this code under the terms of the AGPLv3", `modules/juce_core/juce_core.h`). The file does not list the commercial tiers.

**What the EULA adds** (https://juce.com/legal/juce-8-licence/, fetched 2026-11-18; licence terms only, never JUCE API facts):

| Tier | Annual revenue or funding limit | Note |
|---|---|---|
| Starter | up to $20,000 | free |
| Indie | up to $300,000 | subscription or perpetual |
| Pro | no limit | subscription or perpetual |
| Educational | no limit | educational institutions and purposes only (section 1.2.4, added 2 June 2025) |

- Section 1.2.1 counts revenue or funding "from all sources, including donations, sponsorship, advertising" over the previous 12 months.
- Section 1.13 forbids combining products made under different tiers; section 1.17 forbids distributing the Framework, or any subset of it, on its own.

**Which option the project uses.** The AGPLv3 option, for the reasons in [lic-agpl-position](#lic-agpl-position) and [lic-pwyw](#lic-pwyw) (README.md section License; PUBLIC-RELEASE-READINESS.md section 5.2).

- Project position: the plugins are built and distributed under JUCE's AGPLv3 option, so the EULA's tiers, revenue limits and section 1.17 do not apply to them; the AGPLv3 obligations in [lic-agpl-position](#lic-agpl-position) do.

## Security releases

<a id="lic-juce-security-releases"></a>
### JUCE 8.0.16 / 8.0.17 security releases (deferred decision)

**The releases** (GitHub release notes at each tag, fetched 2026-11-18; facts from the tags, never from JUCE's default branch, which is a newer major version):

| Release | Published | What it hardens |
|---|---|---|
| 8.0.16-security | 2026-10-13 | Protection against malformed String input (https://github.com/juce-framework/JUCE/releases/tag/8.0.16-security) |
| 8.0.17-security | 2026-11-02 | WAV and AIFF: a crash on malformed channel counts, and metadata parsing. XmlDocument: external entities only through a caller-supplied InputSource; entity expansion and element nesting depth limited. Nesting depth limited for JSON, for ValueTrees read from a stream and for OSC bundles. ZipFile symbolic links confined and oversized entries rejected. GIF LZW code size and PNG dimensions validated before decoding (https://github.com/juce-framework/JUCE/releases/tag/8.0.17-security) |

**Current pin.** 8.0.15, read from `.github/juce-version.txt`; `vendored/JUCE-overrides/MANIFEST.txt` records the same `juce_version`. Both build workflows read that file, so a bump moves release CI too; the workflow steps that read it are mapped in [ci-signing-notarization](ci-signing-notarization.md).

**Suite surfaces that parse input a user can supply.** As of `97e45514` (2026-11-18), `git grep` over `plugins/*/Source/` and `modules/`. The 8.0.16 String-input row: as of `c571f363` (2026-11-18), `git grep -l` over the `*.cpp` and `*.h` files under `plugins/` and `modules/`:

| Surface | Release item | Owners | Examples |
|---|---|---|---|
| Plugin state restore from the host (`getXmlFromBinary` in `setStateInformation`) | 8.0.17 XmlDocument limits | all 49 plugins | `plugins/O-Bells/Source/PluginProcessor.cpp`, `plugins/O-Bass/Source/PluginProcessor.cpp` |
| Preset files and WebView messages (`juce::JSON::parse` in the shared preset manager, its 4 plugin copies and editor message handlers) | 8.0.17 JSON nesting depth | 26 owners (plugins plus shared modules) name `JSON::parse` | `modules/persistence/preset-manager/cpp/OuariconPresetManager.h`, `plugins/O-Formant/Source/OuariconPresetManager.h` |
| Other XML files (`XmlDocument`, `parseXML`) | 8.0.17 XmlDocument limits | 3 plugins | `plugins/O-IntonationPad/Source/PresetManager.cpp`, `plugins/O-Octagon/Source/Data/VenueFile.cpp` |
| WAV / AIFF loading (`registerBasicFormats`, `WavAudioFormat`) | 8.0.17 WAV and AIFF parsing | 7 plugins | `plugins/O-MicrotonalSampler/Source/SampleLoader.cpp`, `plugins/O-Prism/Source/dsp/WavetableImporter.cpp` |
| ValueTree from a stream, ZipFile | 8.0.17 depth limit, symlinks | none found (`ValueTree::readFromStream`, `ZipFile`) | none |
| Strings decoded from host, file or WebView bytes (`String::fromUTF8`, `CharPointer_UTF8`, `loadFileAsString`, `readEntireStreamAsString`, `MemoryBlock::toString`) | 8.0.16 String input | 24 owners (22 plugins plus 2 shared modules) | `modules/persistence/preset-manager/cpp/OuariconPresetManager.h`, `plugins/O-Bells/Source/PluginProcessor.cpp` |

The owner counts are a token census, not a reachability analysis; the lint does not check this table. The load path behind the "Preset files and WebView messages" row (the JSON keys a preset file holds and the one pipeline every load, import and A/B recall runs) is described in [preset-state-migration](preset-state-migration.md).

**Decision record.**

- **Status:** deferred, no bump this milestone.
- **Decision owner:** the maintainer.
- **Revisit when** any of these holds:
  - a plugin starts loading presets, samples or other files from a source other than the user's own machine (for example a shared preset library or a download);
  - the Phase 32 JUCE 9 / CLAP evaluation is written, since it weighs the same pin; written 2026-11-21 as [juce9-clap-evaluation](juce9-clap-evaluation.md), whose verdict (no migration this milestone) keeps these security releases a separate deferred decision;
  - an advisory is published for a JUCE parser in the table above;
  - a pin bump is planned for any other reason. A bump must first move the corpus check's CHECK 12 fixture runs off the live JUCE pin (27-REVIEW-DISPOSITION.md, finding WR-03), and must regenerate `vendored/JUCE-overrides/MANIFEST.txt` with `scripts/check-juce-overrides.sh`.

This entry records facts and the open decision only; it makes no recommendation.

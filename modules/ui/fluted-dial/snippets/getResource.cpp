/*
   This file is part of the Ouaricon Audio fluted-dial module.
   Copyright (C) 2026  Ouaricon Audio

   SPDX-License-Identifier: AGPL-3.0-or-later

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU Affero General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU Affero General Public License for more details.

   You should have received a copy of the GNU Affero General Public License
   along with this program.  If not, see <https://www.gnu.org/licenses/>.
*/
// COPY-PASTE SNIPPET — not compiled (OuariconModules.cmake globs cpp/ only).
//
// Paste this branch into the plugin editor's getResource(), just before its
// final `return std::nullopt;`. It assumes:
//   - the plugin's own helper
//       makeBinaryResource (const char* data, int size, const char* mimeType)
//     returning std::optional<juce::WebBrowserComponent::Resource>;
//   - the plugin's single UI binary-data target uses NAMESPACE UIBinaryData.
//
// A target with no NAMESPACE uses the default `BinaryData`. An editor without
// the helper uses the brace form instead, in the file's own shape, e.g.
//
//     if (url == "/css/fluted-dial.css")
//     {
//         return juce::WebBrowserComponent::Resource {
//             makeVector (BinaryData::fluteddial_css, BinaryData::fluteddial_cssSize),
//             juce::String ("text/css; charset=utf-8") };
//     }
//
// Keep the literal one-branch-per-URL shape: scripts/serve-ui.js pairs each
// URL literal with the first binary-data symbol within ~400 characters, and a
// table or loop breaks the headless gates' tree placement.
//
// Symbol: juce_add_binary_data STRIPS hyphens (never converts them to
// underscores), so fluted-dial.css is fluteddial_css.

    // Shared fluted dial (modules/ui/fluted-dial).
    if (url == "/css/fluted-dial.css")
        return makeBinaryResource (UIBinaryData::fluteddial_css, UIBinaryData::fluteddial_cssSize, "text/css; charset=utf-8");

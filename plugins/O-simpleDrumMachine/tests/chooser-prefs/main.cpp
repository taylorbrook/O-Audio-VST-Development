/*
   This file is part of O-simpleDrumMachine, an Ouaricon Audio plugin.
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
/*
    chooser-prefs (PLAN-3.2 T15): the Load... chooser's last-folder prefs
    round trip, on the REAL helpers. prefs-check.sh extracts
    kLastSampleFolderKey / makeUiPrefsOptions / startFolder / storeLastFolder
    verbatim from Source/PluginEditor.cpp into prefs-helpers.inc and runs this
    under CFFIXED_USER_HOME=<scratch> (JUCE's mac home is NSHomeDirectory and
    ignores HOME), so the user's real settings file is never touched. The
    guard row aborts BEFORE any write when the settings file or ~/Music is
    not inside the scratch home.
*/
#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>
#include <juce_data_structures/juce_data_structures.h>
#include <iostream>

namespace
{
#include "prefs-helpers.inc"
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    if (argc < 2) { std::cout << "usage: chooser-prefs <scratch-home>\n"; return 2; }
    const juce::File home { juce::String (argv[1]) };
    int fails = 0;
    auto row = [&fails] (bool ok, const juce::String& what)
    {
        std::cout << (ok ? "PASS " : "FAIL ") << what << "\n";
        if (! ok) ++fails;
    };

    const auto settings = makeUiPrefsOptions().getDefaultFile();
    const auto music = juce::File::getSpecialLocation (juce::File::userMusicDirectory);
    std::cout << "INFO settings file " << settings.getFullPathName() << "\n";
    std::cout << "INFO music dir     " << music.getFullPathName() << "\n";
    if (! settings.isAChildOf (home) || ! music.isAChildOf (home))
    {
        std::cout << "FAIL guard: settings / Music not inside the scratch home — aborted before any write\n";
        return 2;
    }
    row (settings.getFileName() == "O-simpleDrumMachine.settings"
         && settings.getParentDirectory().getFileName() == "Ouaricon"
         && settings.getFullPathName().contains ("/Library/Application Support/Ouaricon/"),
         "prefs file = ~/Library/Application Support/Ouaricon/O-simpleDrumMachine.settings");

    row (! settings.exists() && startFolder() == music, "no prefs yet -> userMusicDirectory");

    const auto picked = home.getChildFile ("Samples").getChildFile ("Kits");
    picked.createDirectory();
    storeLastFolder (picked);
    row (settings.existsAsFile(), "storeLastFolder wrote the prefs file");
    row (startFolder() == picked, "write -> read back: startFolder() == " + picked.getFullPathName());
    {
        juce::PropertiesFile p (makeUiPrefsOptions());
        row (p.getValue ("lastSampleFolder") == picked.getFullPathName(), "key lastSampleFolder holds the folder path");
    }

    const auto second = home.getChildFile ("Other");
    second.createDirectory();
    storeLastFolder (second);
    row (startFolder() == second, "a second choice replaces the first");

    second.deleteRecursively();
    row (startFolder() == music, "stored folder deleted -> userMusicDirectory");

    for (const char* bad : { "relative/dir", "" })
    {
        juce::PropertiesFile p (makeUiPrefsOptions());
        p.setValue ("lastSampleFolder", juce::String (bad));
        p.saveIfNeeded();
        row (startFolder() == music, "stored '" + juce::String (bad) + "' -> userMusicDirectory");
    }

    const auto file = home.getChildFile ("plain.txt");
    file.replaceWithText ("x");
    storeLastFolder (file);              // a FILE path, not a directory
    row (startFolder() == music, "stored path is a file, not a folder -> userMusicDirectory");

    std::cout << "TALLY " << (fails == 0 ? "PASS" : "FAIL") << " " << fails << " failure(s)\n";
    return fails == 0 ? 0 : 1;
}

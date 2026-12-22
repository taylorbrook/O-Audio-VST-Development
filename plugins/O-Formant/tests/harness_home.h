/*
   This file is part of O-Formant, an Ouaricon Audio plugin.
   Copyright (C) 2026  Ouaricon Audio

   SPDX-License-Identifier: AGPL-3.0-or-later
*/
/*
    Keeps a test binary out of the user's real ~/Library.

    Constructing the processor writes the factory presets under the user's home.
    JUCE resolves that home through NSHomeDirectory(), which ignores HOME, so the
    process is started again with CFFIXED_USER_HOME pointing at a temporary
    folder. Call this first in main(), before any processor exists: it returns
    only when the redirect is in effect.
*/
#pragma once
#include <JuceHeader.h>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <unistd.h>

namespace harness
{
    inline void redirectHome (char** argv)
    {
        static const char* marker = "OFORMANT_HARNESS_HOME";

        if (std::getenv (marker) == nullptr)
        {
            const char* tmp = std::getenv ("TMPDIR");
            std::string dir = std::string (tmp != nullptr ? tmp : "/tmp") + "/oformant-harness.XXXXXX";
            if (mkdtemp (dir.data()) == nullptr) { std::perror ("mkdtemp"); std::exit (3); }
            setenv ("CFFIXED_USER_HOME", dir.c_str(), 1);
            setenv ("HOME", dir.c_str(), 1);
            setenv (marker, dir.c_str(), 1);
            execv (argv[0], argv);
            std::perror ("execv");
            std::exit (3);
        }

        // compared resolved: NSHomeDirectory() reports /private/tmp as /tmp
        const auto resolved = [] (const std::string& path)
        {
            char buf[PATH_MAX];
            return std::string (realpath (path.c_str(), buf) != nullptr ? buf : "");
        };
        const auto home = juce::File::getSpecialLocation (juce::File::userHomeDirectory).getFullPathName();
        const auto real = resolved (home.toStdString());
        if (real.empty() || real != resolved (std::getenv (marker)))
        {
            std::fprintf (stderr, "home redirect did not take effect (%s)\n", home.toRawUTF8());
            std::exit (3);
        }
    }

    /** Deletes the temporary home. Only the process that created it calls this. */
    inline void removeHome()
    {
        if (const char* dir = std::getenv ("OFORMANT_HARNESS_HOME"))
            if (std::string (dir).find ("oformant-harness.") != std::string::npos)
                juce::File (dir).deleteRecursively();
    }
}

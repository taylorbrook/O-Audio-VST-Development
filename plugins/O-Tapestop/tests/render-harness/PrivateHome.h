/*
  ==============================================================================

    O-Tapestop render harness — private home folder.

    TapestopProcessor's constructor writes the factory presets under
    ~/Library/Ouaricon Tapestop. A harness must never touch the user's real
    ones. JUCE's userHomeDirectory is NSHomeDirectory() on macOS, which ignores
    HOME but honours CFFIXED_USER_HOME at process start, so the harness
    re-executes itself with that pointing at a fresh temporary folder and then
    checks that it took effect.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <cstdio>
#include <cstdlib>

#if JUCE_MAC || JUCE_LINUX
 #include <unistd.h>
#endif

/** Call first in main(), before any processor exists. False = refuse to run. */
inline bool enterPrivateHome (char** argv)
{
   #if JUCE_MAC || JUCE_LINUX
    static constexpr const char* marker = "OTAPESTOP_HARNESS_HOME";

    if (std::getenv (marker) == nullptr)
    {
        char path[] = "/tmp/otapestop-harness-XXXXXX";

        if (mkdtemp (path) == nullptr)
            return false;

        setenv (marker, path, 1);
        setenv ("CFFIXED_USER_HOME", path, 1);
        setenv ("HOME", path, 1);

        const auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
        execv (exe.getFullPathName().toRawUTF8(), argv);
        std::fprintf (stderr, "harness: re-exec failed\n");
        return false;
    }

    const auto home   = juce::File::getSpecialLocation (juce::File::userHomeDirectory).getLinkedTarget();
    const auto wanted = juce::File (std::getenv (marker)).getLinkedTarget();

    if (home != wanted)
    {
        std::fprintf (stderr, "harness: home folder is still %s - refusing to run\n",
                      home.getFullPathName().toRawUTF8());
        return false;
    }
   #else
    juce::ignoreUnused (argv);
   #endif

    return true;
}

/** Removes the temporary home again. */
inline void leavePrivateHome()
{
   #if JUCE_MAC || JUCE_LINUX
    if (const char* path = std::getenv ("OTAPESTOP_HARNESS_HOME"))
        juce::File (path).deleteRecursively();
   #endif
}

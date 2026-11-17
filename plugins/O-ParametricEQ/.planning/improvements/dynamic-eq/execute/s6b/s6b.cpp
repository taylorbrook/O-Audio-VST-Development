/*
   This file is part of the Ouaricon Audio plugin suite.
   Copyright (C) 2026  Ouaricon Audio

   SPDX-License-Identifier: AGPL-3.0-or-later
*/
/*
    dynamic-eq W1, Task 1.3, row S6b: state blobs across builds.

    Built twice by build.sh, against two Source trees with the render
    harness's compile and link flags:
      - the frozen 0.11.0 tree (backups/O-ParametricEQ/v0.11.0/Source)
      - the working 0.12.0 tree

      s6b make <out.bin> <seed>    a fresh processor, every parameter random
                                   (legal values for the discrete ones), saved
      s6b roundtrip <in> <out>     a fresh processor loads <in>, saves <out>

    Prints the build's parameter count first, so a log shows which tree ran.
    Run it under CFFIXED_USER_HOME (the constructor writes the factory bank).
*/

#include <JuceHeader.h>
#include "PluginProcessor.h"

#include <cstdio>
#include <memory>

extern juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

static bool writeBlob (const juce::MemoryBlock& block, const char* path)
{
    juce::File f (juce::File::getCurrentWorkingDirectory().getChildFile (juce::String::fromUTF8 (path)));
    return f.replaceWithData (block.getData(), block.getSize());
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    if (argc < 4)
    {
        std::fprintf (stderr, "usage: s6b make <out> <seed> | s6b roundtrip <in> <out>\n");
        return 2;
    }

    std::unique_ptr<juce::AudioProcessor> p (createPluginFilter());
    std::printf ("params %d home %s\n", p->getParameters().size(),
                 juce::File::getSpecialLocation (juce::File::userHomeDirectory).getFullPathName().toRawUTF8());

    const juce::String mode (argv[1]);
    juce::MemoryBlock out;

    if (mode == "make")
    {
        juce::Random random ((juce::int64) juce::String (argv[3]).getLargeIntValue());

        for (auto* parameter : p->getParameters())
            if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (parameter))
            {
                const auto x = random.nextFloat();
                r->setValueNotifyingHost (r->isDiscrete() ? r->convertTo0to1 (r->convertFrom0to1 (x)) : x);
            }

        p->getStateInformation (out);
        return writeBlob (out, argv[2]) ? 0 : 1;
    }

    if (mode == "roundtrip")
    {
        juce::MemoryBlock in;
        const auto f = juce::File::getCurrentWorkingDirectory().getChildFile (juce::String::fromUTF8 (argv[2]));

        if (! f.loadFileAsData (in))
            return 1;

        p->setStateInformation (in.getData(), (int) in.getSize());
        p->getStateInformation (out);
        return writeBlob (out, argv[3]) ? 0 : 1;
    }

    return 2;
}

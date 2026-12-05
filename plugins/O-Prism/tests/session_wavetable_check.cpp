/*
   This file is part of O-Prism, an Ouaricon Audio plugin.
   Copyright (C) 2026  Ouaricon Audio

   SPDX-License-Identifier: AGPL-3.0-or-later
*/
/*
  ==============================================================================

    session_wavetable_check.cpp — O-Prism v1.31.0 session-embedded user
    wavetable gate.

    A session used to store only the NAME of a user table; the table lived in
    ~/.ouaricon/wavetables/<name>.wav. On a machine without that file the
    oscillator silently played its factory table and the next save dropped the
    name. v1.31.0 embeds the library .wav (zlib + base64, "wavgz") per
    oscillator and restores it.

    Every processor runs in a CHILD process (this binary re-invoked) with its
    own CFFIXED_USER_HOME — one temp home per simulated machine. Two reasons:
    the library lives under the home directory (NSHomeDirectory ignores
    HOME), and O-Prism renders drift ~1e-5 in-process by instance order, so
    bit-identity is only meaningful between fresh processes. The parent never
    constructs a processor and never touches the real home.

      [A] Save on machine A embeds the table: encoding "wavgz", data decodes
          to the library .wav byte for byte.
      [B] Move: restore on an EMPTY machine B renders bit-identically to A;
          B's library gains the file with A's exact bytes; B's re-save
          carries the same name and the same embedded string.
      [C] Collision: machine C already has a DIFFERENT table under the same
          name. The embedded copy wins: render == A, bound to "<name> 2",
          C's own file untouched. A second restore reuses "<name> 2" (no
          "<name> 3").
      [D] Old session (names only) on machine A: renders == A, and its
          re-save now embeds the table.
      [E] Old session on an empty machine: MISSING — factory render (==
          a session with no user table), the name survives two save/restore
          cycles, and choosing a factory table (clear) dismisses it.
      [F] Unreadable embedded data on an empty machine: MISSING, and the
          data string is re-saved verbatim.
      [G] Clearing an override drops the embedded copy from the next save
          (copyState carries the last restored child).
      [H] Saving an edit over the bound table re-embeds the new file.
      [I] Embedded data recorded for a different name (a 1.30.x re-save after
          choosing another table) is ignored, not restored.
      [N] Negative control: the user-table render differs from the factory
          render, so [B]/[C]/[D] cannot pass by both sides playing factory.

    Usage:  O-Prism-session-wavetable-check
    Exit code = number of failed checks.

  ==============================================================================
*/

#include <JuceHeader.h>
#include "PluginProcessor.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <vector>

extern juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

namespace
{

int failures = 0;

void check (bool ok, const juce::String& what)
{
    std::cout << (ok ? "  ok    " : "  FAIL  ") << what << "\n";
    if (! ok)
        ++failures;
}

constexpr double kSampleRate = 48000.0;
constexpr int    kBlockSize  = 512;
const juce::String kTableName ("Imported");   // the drag-and-drop default: the likely collision

// ─── codec (mirror of PluginProcessor.cpp UserTableBlob, for verification) ──

bool decodeBlob (const juce::String& b64, juce::MemoryBlock& wav)
{
    juce::MemoryOutputStream z;
    if (! juce::Base64::convertFromBase64 (z, b64) || z.getDataSize() == 0)
        return false;
    juce::MemoryInputStream zin (z.getData(), z.getDataSize(), false);
    juce::GZIPDecompressorInputStream gz (zin);
    juce::MemoryOutputStream out;
    out.writeFromInputStream (gz, -1);
    wav = out.getMemoryBlock();
    return wav.getSize() > 44;
}

// ─── state helpers ──────────────────────────────────────────────────────────

std::unique_ptr<juce::XmlElement> stateXml (const juce::MemoryBlock& blob)
{
    return std::unique_ptr<juce::XmlElement> (
        juce::AudioProcessor::getXmlFromBinary (blob.getData(), static_cast<int> (blob.getSize())));
}

juce::MemoryBlock xmlToBlob (const juce::XmlElement& xml)
{
    juce::MemoryBlock out;
    juce::AudioProcessor::copyXmlToBinary (xml, out);
    return out;
}

juce::String userProp (const juce::MemoryBlock& blob, const juce::String& prop)
{
    auto xml = stateXml (blob);
    if (xml == nullptr)
        return {};
    if (auto* c = xml->getChildByName ("userWavetables"))
        return c->getStringAttribute (prop);
    return {};
}

bool hasUserProp (const juce::MemoryBlock& blob, const juce::String& prop)
{
    auto xml = stateXml (blob);
    auto* c = xml != nullptr ? xml->getChildByName ("userWavetables") : nullptr;
    return c != nullptr && c->hasAttribute (prop);
}

/** Rewrite the userWavetables child: set or remove properties. */
juce::MemoryBlock editUserProps (const juce::MemoryBlock& blob,
                                 const juce::StringPairArray& set, const juce::StringArray& remove)
{
    auto xml = stateXml (blob);
    if (xml == nullptr)
        return {};
    auto* c = xml->getChildByName ("userWavetables");
    if (c == nullptr)
        c = xml->createNewChildElement ("userWavetables");
    for (auto& k : remove)
        c->removeAttribute (k);
    for (auto& k : set.getAllKeys())
        c->setAttribute (k, set[k]);
    return xmlToBlob (*xml);
}

bool readFile (const juce::File& f, juce::MemoryBlock& mb) { mb.reset(); return f.loadFileAsData (mb); }
void writeFile (const juce::File& f, const juce::MemoryBlock& mb) { f.replaceWithData (mb.getData(), mb.getSize()); }

// ─── a deterministic source table (float32 WAV, N frames of 2048) ───────────

juce::MemoryBlock makeSourceWav (int frames, float flavour)
{
    const int n = frames * 2048;
    juce::AudioBuffer<float> buf (1, n);
    for (int f = 0; f < frames; ++f)
        for (int i = 0; i < 2048; ++i)
        {
            const double ph = juce::MathConstants<double>::twoPi * i / 2048.0;
            const double m = static_cast<double> (f) / juce::jmax (1, frames - 1);
            double v = std::sin (ph) * (1.0 - m) + std::sin (3.0 * ph + flavour) * 0.6 * m
                     + 0.25 * std::sin ((5.0 + flavour) * ph);
            buf.setSample (0, f * 2048 + i, static_cast<float> (0.7 * v));
        }

    juce::MemoryBlock mb;
    {
        auto* mos = new juce::MemoryOutputStream (mb, false);
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (mos, 44100.0, 1, 32, {}, 0));
        if (w == nullptr) { delete mos; return {}; }
        w->writeFromAudioSampleBuffer (buf, 0, n);
    }
    return mb;
}

// ═══════════════════════════════════════════════════════════════════════════
// CHILD side: one processor per process, home verified first.
// ═══════════════════════════════════════════════════════════════════════════

std::unique_ptr<juce::AudioProcessor> makeProc()
{
    std::unique_ptr<juce::AudioProcessor> p (createPluginFilter());
    p->setPlayConfigDetails (0, 2, kSampleRate, kBlockSize);
    p->prepareToPlay (kSampleRate, kBlockSize);
    return p;
}

std::vector<float> renderChord (juce::AudioProcessor& proc)
{
    const int numBlocks = static_cast<int> (std::ceil (0.75 * kSampleRate / kBlockSize));
    juce::AudioBuffer<float> buf (proc.getTotalNumOutputChannels(), kBlockSize);
    std::vector<float> out;
    for (int b = 0; b < numBlocks; ++b)
    {
        juce::MidiBuffer midi;
        if (b == 0)
            for (int n : { 48, 55, 60, 64 })
                midi.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 0);
        buf.clear();
        proc.processBlock (buf, midi);
        for (int c = 0; c < buf.getNumChannels(); ++c)
            out.insert (out.end(), buf.getReadPointer (c), buf.getReadPointer (c) + kBlockSize);
    }
    return out;
}

/** Child ops. argv: <op> <expectedHome> <dir> [args...]. Files in <dir>:
      in.state, out.raw, out.state, out.info  */
int childMain (const juce::StringArray& a)
{
    const juce::String op = a[1];
    const juce::File expectedHome (a[2]);
    const juce::File dir (a[3]);

    const auto home = juce::File::getSpecialLocation (juce::File::userHomeDirectory);
    if (home != expectedHome)
    {
        std::cerr << "home not redirected: " << home.getFullPathName() << "\n";
        return 3;   // never touch the real library
    }

    auto proc = makeProc();
    auto* prism = dynamic_cast<OPrismAudioProcessor*> (proc.get());
    if (prism == nullptr)
        return 4;

    if (op == "make")   // import <dir>/src.wav, bind osc A, save
    {
        auto name = prism->getUserWavetableManager().importFile (dir.getChildFile (kTableName + ".wav"));
        if (name.isEmpty())
            return 5;
        prism->selectUserWavetable (0, name);
    }
    else if (op == "restore" || op == "restore-clear" || op == "restore-edit")
    {
        juce::MemoryBlock in;
        readFile (dir.getChildFile ("in.state"), in);
        proc->setStateInformation (in.getData(), static_cast<int> (in.getSize()));

        if (op == "restore-clear")
            prism->clearUserWavetableOverride (0);

        if (op == "restore-edit")
        {
            const auto name = prism->getActiveUserTableName (0);
            prism->startEditing (0);
            std::vector<float> mags (32);
            for (size_t k = 0; k < mags.size(); ++k)
                mags[k] = 1.0f / static_cast<float> (k + 1);
            prism->editWavetable ([&] (WavetableEditor& e) { e.setFrameHarmonics (0, mags); });
            const bool ok = prism->saveEditedWavetable (name);
            prism->stopEditing (0);
            if (! ok)
                return 6;
        }
    }
    else
    {
        return 2;
    }

    auto audio = renderChord (*proc);
    dir.getChildFile ("out.raw").replaceWithData (audio.data(), audio.size() * sizeof (float));

    juce::MemoryBlock st;
    proc->getStateInformation (st);
    writeFile (dir.getChildFile ("out.state"), st);

    juce::StringArray info;
    info.add ("activeA=" + prism->getActiveUserTableName (0));
    info.add ("userA=" + juce::String (prism->isUserTableActive (0) ? 1 : 0));
    info.add ("missingA=" + prism->getMissingUserTableName (0));
    info.add ("library=" + prism->getUserWavetableManager().getTableNames().joinIntoString ("|"));
    dir.getChildFile ("out.info").replaceWithText (info.joinIntoString ("\n") + "\n", false, false, "\n");
    return 0;
}

// ═══════════════════════════════════════════════════════════════════════════
// PARENT side
// ═══════════════════════════════════════════════════════════════════════════

struct Run
{
    bool ok = false;
    juce::MemoryBlock audio, state;
    juce::StringPairArray info;
    juce::String lib (const juce::String& k) const { return info[k]; }
};

juce::File gSelf;
juce::File gRoot;

/** A fresh simulated machine: its own home with an (optionally seeded) library. */
juce::File makeHome (const juce::String& tag)
{
    auto h = gRoot.getChildFile ("home-" + tag);
    h.deleteRecursively();
    h.getChildFile (".ouaricon").getChildFile ("wavetables").createDirectory();
    return h;
}

juce::File libDir (const juce::File& home) { return home.getChildFile (".ouaricon").getChildFile ("wavetables"); }

Run runChild (const juce::String& op, const juce::File& home, const juce::MemoryBlock* inState,
              const juce::String& tag)
{
    Run r;
    auto dir = gRoot.getChildFile ("run-" + tag);
    dir.deleteRecursively();
    dir.createDirectory();
    if (inState != nullptr)
        writeFile (dir.getChildFile ("in.state"), *inState);
    if (op == "make")
        writeFile (dir.getChildFile (kTableName + ".wav"), makeSourceWav (16, 0.0f));

    ::setenv ("CFFIXED_USER_HOME", home.getFullPathName().toRawUTF8(), 1);
    ::setenv ("HOME", home.getFullPathName().toRawUTF8(), 1);

    juce::ChildProcess child;
    const bool started = child.start (juce::StringArray { gSelf.getFullPathName(), op,
                                                          home.getFullPathName(), dir.getFullPathName() },
                                      juce::ChildProcess::wantStdErr);
    const auto err = started ? child.readAllProcessOutput() : juce::String();
    const bool finished = started && child.waitForProcessToFinish (180000);
    const auto code = finished ? (int) child.getExitCode() : -1;
    if (code != 0)
        std::cout << "  child " << op << " [" << tag << "] exit " << code << " " << err << "\n";

    r.ok = code == 0;
    readFile (dir.getChildFile ("out.raw"), r.audio);
    readFile (dir.getChildFile ("out.state"), r.state);
    for (auto& line : juce::StringArray::fromLines (dir.getChildFile ("out.info").loadFileAsString()))
        if (line.contains ("="))
            r.info.set (line.upToFirstOccurrenceOf ("=", false, false), line.fromFirstOccurrenceOf ("=", false, false));
    return r;
}

bool sameAudio (const Run& x, const Run& y)
{
    return x.ok && y.ok && x.audio.getSize() > 0 && x.audio == y.audio;
}

double peak (const juce::MemoryBlock& raw)
{
    auto* f = static_cast<const float*> (raw.getData());
    double p = 0.0;
    for (size_t i = 0; i < raw.getSize() / sizeof (float); ++i)
        p = std::max (p, (double) std::abs (f[i]));
    return p;
}

} // namespace

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    juce::StringArray args;
    for (int i = 0; i < argc; ++i)
        args.add (argv[i]);

    if (argc >= 4)
        return childMain (args);

    gSelf = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
    gRoot = juce::File::getSpecialLocation (juce::File::tempDirectory)
                .getChildFile ("oprism-session-wt-" + juce::String (juce::Time::currentTimeMillis()));
    gRoot.createDirectory();

    std::cout << "O-Prism session-embedded user wavetable gate (child processes, temp homes)\n";

    const auto homeA = makeHome ("A");

    // ─── [A] ─────────────────────────────────────────────────────────────
    std::cout << "\n[A] save embeds the library .wav\n";
    const auto made = runChild ("make", homeA, nullptr, "make");
    check (made.ok, "machine A: import + bind + save");
    const auto boundName = made.lib ("activeA");
    check (boundName == kTableName, "osc A bound to \"" + boundName + "\"");

    juce::MemoryBlock libA, decoded;
    readFile (libDir (homeA).getChildFile (boundName + ".wav"), libA);
    check (userProp (made.state, "oscAUserTableEncoding") == "wavgz", "encoding is wavgz");
    check (decodeBlob (userProp (made.state, "oscAUserTableData"), decoded) && decoded == libA,
           "embedded data decodes to the library .wav byte for byte (" + juce::String ((int) libA.getSize()) + " bytes)");
    check (! hasUserProp (made.state, "oscBUserTableData"), "osc B (factory) embeds nothing");

    // Reference render: the saved session reopened on A (library present).
    const auto onA = runChild ("restore", homeA, &made.state, "A-reopen");
    check (onA.ok && onA.lib ("activeA") == kTableName && onA.lib ("userA") == "1", "reopen on A binds the table");

    // ─── [N] negative control ────────────────────────────────────────────
    std::cout << "\n[N] the user table is audible\n";
    const auto factoryState = editUserProps (made.state, {}, { "oscAUserTable", "oscAUserTableEncoding", "oscAUserTableData" });
    const auto onFactory = runChild ("restore", makeHome ("F"), &factoryState, "factory");
    check (onFactory.ok && onFactory.lib ("userA") == "0", "control session plays the factory table");
    check (peak (onA.audio) > 1e-3 && ! sameAudio (onA, onFactory),
           "user-table render differs from the factory render");

    // ─── [B] ─────────────────────────────────────────────────────────────
    std::cout << "\n[B] move to an empty machine\n";
    const auto homeB = makeHome ("B");
    const auto onB = runChild ("restore", homeB, &made.state, "B");
    check (onB.ok && onB.lib ("activeA") == kTableName && onB.lib ("userA") == "1" && onB.lib ("missingA").isEmpty(),
           "B binds \"" + onB.lib ("activeA") + "\", nothing missing");
    check (sameAudio (onA, onB), "B render == A render, bit-identical (fresh processes)");
    juce::MemoryBlock libB;
    check (readFile (libDir (homeB).getChildFile (kTableName + ".wav"), libB) && libB == libA,
           "B's library gained the file with A's exact bytes");
    check (userProp (onB.state, "oscAUserTable") == kTableName
           && userProp (onB.state, "oscAUserTableData") == userProp (made.state, "oscAUserTableData"),
           "B's re-save: same name, same embedded string");

    // ─── [C] ─────────────────────────────────────────────────────────────
    std::cout << "\n[C] same name, different table on the target machine\n";
    const auto homeC = makeHome ("C");
    const auto otherWav = makeSourceWav (8, 1.3f);
    // C's own "Imported" must be a real library file the importer accepts.
    writeFile (libDir (homeC).getChildFile (kTableName + ".wav"), otherWav);
    const auto onC = runChild ("restore", homeC, &made.state, "C");
    check (onC.ok && onC.lib ("activeA") == kTableName + " 2", "C binds \"" + onC.lib ("activeA") + "\" (embedded wins)");
    check (sameAudio (onA, onC), "C render == A render, bit-identical");
    juce::MemoryBlock cOwn, cNew;
    check (readFile (libDir (homeC).getChildFile (kTableName + ".wav"), cOwn) && cOwn == otherWav,
           "C's own \"" + kTableName + "\" is untouched");
    check (readFile (libDir (homeC).getChildFile (kTableName + " 2.wav"), cNew) && cNew == libA,
           "\"" + kTableName + " 2\" holds A's exact bytes");
    const auto onC2 = runChild ("restore", homeC, &made.state, "C2");
    check (onC2.ok && onC2.lib ("activeA") == kTableName + " 2"
           && ! libDir (homeC).getChildFile (kTableName + " 3.wav").exists(),
           "a second restore reuses \"" + kTableName + " 2\" (library: " + onC2.lib ("library") + ")");

    // ─── [D] ─────────────────────────────────────────────────────────────
    std::cout << "\n[D] old session (names only) on a machine with the table\n";
    const auto oldState = editUserProps (made.state, {}, { "oscAUserTableEncoding", "oscAUserTableData" });
    check (userProp (oldState, "oscAUserTable") == kTableName && ! hasUserProp (oldState, "oscAUserTableData"),
           "old-format session built (name only)");
    const auto oldOnA = runChild ("restore", homeA, &oldState, "D");
    check (oldOnA.ok && oldOnA.lib ("activeA") == kTableName && oldOnA.lib ("userA") == "1", "binds by name, as before");
    check (sameAudio (onA, oldOnA), "old-session render == embedded-session render");
    check (userProp (oldOnA.state, "oscAUserTableData") == userProp (made.state, "oscAUserTableData"),
           "its re-save now embeds the table");

    // ─── [E] ─────────────────────────────────────────────────────────────
    std::cout << "\n[E] old session on a machine without the table\n";
    const auto homeE = makeHome ("E");
    const auto e1 = runChild ("restore", homeE, &oldState, "E1");
    check (e1.ok && e1.lib ("missingA") == kTableName && e1.lib ("userA") == "0", "MISSING \"" + e1.lib ("missingA") + "\", factory plays");
    check (sameAudio (e1, onFactory), "render == the no-user-table session (factory, unchanged sound)");
    check (userProp (e1.state, "oscAUserTable") == kTableName && ! hasUserProp (e1.state, "oscAUserTableData"),
           "save 1 keeps the name");
    const auto e2 = runChild ("restore", homeE, &e1.state, "E2");
    check (e2.ok && e2.lib ("missingA") == kTableName && userProp (e2.state, "oscAUserTable") == kTableName,
           "save 2 still keeps it (survives repeated saves)");
    const auto e3 = runChild ("restore-clear", homeE, &e2.state, "E3");
    check (e3.ok && e3.lib ("missingA").isEmpty() && userProp (e3.state, "oscAUserTable").isEmpty(),
           "choosing a factory table (clear) dismisses it");
    check (libDir (homeE).findChildFiles (juce::File::findFiles, false, "*.wav").isEmpty(),
           "nothing was written to E's library");

    // ─── [F] ─────────────────────────────────────────────────────────────
    std::cout << "\n[F] unreadable embedded data\n";
    juce::StringPairArray corrupt;
    corrupt.set ("oscAUserTableData", "bm90IGEgd2F2ZXRhYmxl");   // valid base64, not zlib
    const auto badState = editUserProps (made.state, corrupt, {});
    const auto f1 = runChild ("restore", makeHome ("Fx"), &badState, "F");
    check (f1.ok && f1.lib ("missingA") == kTableName, "MISSING on an empty machine");
    check (userProp (f1.state, "oscAUserTableData") == "bm90IGEgd2F2ZXRhYmxl"
           && userProp (f1.state, "oscAUserTableEncoding") == "wavgz",
           "the data string is re-saved verbatim");
    const auto f2 = runChild ("restore", homeA, &badState, "F-A");
    check (f2.ok && f2.lib ("activeA") == kTableName && sameAudio (onA, f2),
           "on A it falls back to the local table by name (render == A)");

    // ─── [G] ─────────────────────────────────────────────────────────────
    std::cout << "\n[G] clearing an override drops the embedded copy\n";
    const auto g = runChild ("restore-clear", homeA, &made.state, "G");
    check (g.ok && userProp (g.state, "oscAUserTable").isEmpty()
           && ! hasUserProp (g.state, "oscAUserTableData") && ! hasUserProp (g.state, "oscAUserTableEncoding"),
           "no name, no data, no encoding after clear");

    // ─── [H] ─────────────────────────────────────────────────────────────
    std::cout << "\n[H] saving an edit over the bound table re-embeds it\n";
    const auto homeH = makeHome ("H");
    const auto h = runChild ("restore-edit", homeH, &made.state, "H");
    juce::MemoryBlock libH, decH;
    readFile (libDir (homeH).getChildFile (kTableName + ".wav"), libH);
    check (h.ok && libH.getSize() > 0 && libH != libA, "the edit rewrote the library file");
    check (decodeBlob (userProp (h.state, "oscAUserTableData"), decH) && decH == libH,
           "embedded data == the edited file");

    // ─── [I] ─────────────────────────────────────────────────────────────
    std::cout << "\n[I] embedded data saved for another name is ignored\n";
    check (userProp (made.state, "oscAUserTableDataName") == kTableName, "the data records the name it belongs to");
    {
        // What a 1.30.x re-save looks like after the user picked another
        // (missing here) table: the name changes, the old data rides along.
        juce::StringPairArray renamed;
        renamed.set ("oscAUserTable", "Something Else");
        const auto staleState = editUserProps (made.state, renamed, {});
        const auto i1 = runChild ("restore", makeHome ("I"), &staleState, "I");
        check (i1.ok && i1.lib ("missingA") == "Something Else" && i1.lib ("userA") == "0",
               "the stale copy is not restored: \"Something Else\" is MISSING");
        check (! hasUserProp (i1.state, "oscAUserTableData"), "and the stale copy is not re-saved");
    }

    gRoot.deleteRecursively();
    std::cout << "\n" << (failures == 0 ? "ALL PASS" : juce::String (failures) + " FAILED") << "\n";
    return failures;
}

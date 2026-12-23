/*
   This file is part of O-AmbiComp, an Ouaricon Audio plugin.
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
  ==============================================================================

    O-AmbiComp - AuBypassReset (0.9.1)
    Ouaricon Audio
    Developer: Taylor Brook

    Tells one AudioProcessor::reset() call from all the others: the one JUCE's
    AU wrapper makes itself when the host switches bypass on.

    juce_audio_plugin_client_AU_1.mm, SetProperty (kAudioUnitProperty_
    BypassEffect), value 0 -> 1, on the caller's thread and with nothing in
    between:

        bypassParam->setValueNotifyingHost (1.0f);
        Reset (0, 0);                                   -> processor.reset()

    The stream does not stop there, so that reset() must not clear the delay.
    A reset() the host asks for (stop, locate, bounce start) must.

    HOW. As a listener of the bypass parameter this notes the thread and the
    time of a switch to on. A reset() is the wrapper's own if it is the FIRST
    one after that switch, on the SAME thread, with no block rendered on that
    thread in between, within kWindowMs. Everything else is the host's:
      - a second reset(), or one before the switch
      - one from another thread than the switch
      - one after a block on the switch's thread (offline hosts)
      - one after a state load or prepareToPlay() (forget())
    A block that the audio thread runs between the wrapper's two calls does not
    matter: the thread is another one and the note stands.

    LIMIT. A host that sets the Bypass PARAMETER to on and calls Reset() right
    after it, on one thread within kWindowMs and without rendering, makes
    exactly the wrapper's calls. That reset() is then taken for the wrapper's
    and the delay keeps its 5 ms.

    Attached in the AU only. In every other format nothing is ever noted and
    consume() is false. Lock-free, no allocation: the parameter may be
    automated on the audio thread. The time is stored before the thread, and
    read only by a call that found its own thread there.

  ==============================================================================
*/

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include <atomic>

namespace AmbiComp
{

class AuBypassReset final : public juce::AudioProcessorParameter::Listener
{
public:
    // Between the wrapper's two calls lie the host's own property and
    // parameter listeners, which run synchronously. If they take longer than
    // this, the switch costs the 5 ms gap it cost up to 0.9.0.
    static constexpr juce::uint32 kWindowMs = 100;

    // Any thread. True once per switch: this reset() is the wrapper's own.
    bool consume() noexcept
    {
        auto self = juce::Thread::getCurrentThreadId();

        return switchThread.compare_exchange_strong (self, nullptr, std::memory_order_acq_rel)
               && juce::Time::getMillisecondCounter() - switchTime.load (std::memory_order_relaxed) <= kWindowMs;
    }

    // Audio thread, once per block.
    void blockRendered() noexcept
    {
        if (switchThread.load (std::memory_order_relaxed) == nullptr)
            return;

        auto self = juce::Thread::getCurrentThreadId();
        switchThread.compare_exchange_strong (self, nullptr, std::memory_order_acq_rel);
    }

    void forget() noexcept      { switchThread.store (nullptr, std::memory_order_release); }

    void parameterValueChanged (int, float newValue) override
    {
        if (newValue < 0.5f)
        {
            forget();
            return;
        }

        switchTime.store (juce::Time::getMillisecondCounter(), std::memory_order_relaxed);
        switchThread.store (juce::Thread::getCurrentThreadId(), std::memory_order_release);
    }

    void parameterGestureChanged (int, bool) override {}

private:
    std::atomic<juce::Thread::ThreadID> switchThread { nullptr };
    std::atomic<juce::uint32>           switchTime   { 0 };
};

} // namespace AmbiComp

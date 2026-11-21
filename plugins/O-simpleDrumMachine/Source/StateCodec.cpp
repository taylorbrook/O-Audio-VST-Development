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

#include "StateCodec.h"

#include <cstring>

namespace
{
    constexpr char kMagic[4] = { 'O', 'S', 'D', 'M' };

    // Deeper than any tree this plugin writes (root -> Pads -> Pad = 3), and
    // shallow enough that a hostile nesting cannot exhaust the stack.
    constexpr int kMaxDepth = 64;

    // var stream markers (juce_core/containers/juce_Variant.cpp). Only the
    // FIXED-size ones need special handling: JUCE reads exactly their payload
    // size whatever the length prefix says, so the walker must do the same to
    // stay in step with the real reader.
    constexpr juce::uint8 kVarInt       = 1;
    constexpr juce::uint8 kVarBoolTrue  = 2;
    constexpr juce::uint8 kVarBoolFalse = 3;
    constexpr juce::uint8 kVarDouble    = 4;
    constexpr juce::uint8 kVarInt64     = 6;
    constexpr juce::uint8 kVarArray     = 7;

    //==========================================================================
    // A bounds-checked mirror of the ValueTree / var stream readers. Every read
    // that would run past the end is a structural failure, never a short read.
    struct Walker
    {
        const juce::uint8* bytes = nullptr;
        size_t size = 0;
        size_t pos  = 0;

        size_t remaining() const noexcept { return size - pos; }

        bool readByte (juce::uint8& out) noexcept
        {
            if (pos >= size)
                return false;
            out = bytes[pos++];
            return true;
        }

        bool skip (size_t n) noexcept
        {
            if (n > remaining())
                return false;
            pos += n;
            return true;
        }

        // InputStream::writeString layout: UTF-8 bytes + a terminating 0.
        bool readCString (bool& isEmpty) noexcept
        {
            const size_t start = pos;
            while (pos < size)
            {
                if (bytes[pos++] == 0)
                {
                    isEmpty = (pos - start) == 1;
                    return true;
                }
            }
            return false;                                   // unterminated
        }

        // InputStream::readCompressedInt layout.
        bool readCompressedInt (int& out) noexcept
        {
            juce::uint8 sizeByte = 0;
            if (! readByte (sizeByte))
                return false;

            if (sizeByte == 0)
            {
                out = 0;
                return true;
            }

            const int numBytes = sizeByte & 0x7f;
            if (numBytes > 4 || (size_t) numBytes > remaining())
                return false;

            juce::uint32 value = 0;
            for (int i = 0; i < numBytes; ++i)
                value |= (juce::uint32) bytes[pos + (size_t) i] << (8 * i);
            pos += (size_t) numBytes;

            if (value > 0x7fffffffu)                        // JUCE never writes this; refuse it
                return false;

            const auto magnitude = (int) value;
            out = (sizeByte & 0x80) != 0 ? -magnitude : magnitude;
            return true;
        }

        bool walkVar (int depth) noexcept
        {
            int numBytes = 0;
            if (! readCompressedInt (numBytes) || numBytes < 0)
                return false;

            if (numBytes == 0)
                return true;                                // void var

            if ((size_t) numBytes > remaining())
                return false;

            juce::uint8 marker = 0;
            if (! readByte (marker))
                return false;

            switch (marker)
            {
                case kVarInt:       return skip (4);
                case kVarInt64:     return skip (8);
                case kVarDouble:    return skip (8);
                case kVarBoolTrue:
                case kVarBoolFalse: return true;

                case kVarArray:
                {
                    if (depth >= kMaxDepth)
                        return false;

                    int count = 0;
                    if (! readCompressedInt (count) || count < 0 || (size_t) count > remaining())
                        return false;

                    for (int i = 0; i < count; ++i)
                        if (! walkVar (depth + 1))
                            return false;

                    return true;
                }

                default:                                    // string, binary, unknown
                    return skip ((size_t) numBytes - 1);
            }
        }

        bool walkTree (int depth) noexcept
        {
            if (depth >= kMaxDepth)
                return false;

            bool typeEmpty = true;
            if (! readCString (typeEmpty) || typeEmpty)
                return false;

            int numProps = 0;
            if (! readCompressedInt (numProps) || numProps < 0 || (size_t) numProps > remaining())
                return false;

            for (int i = 0; i < numProps; ++i)
            {
                bool nameEmpty = true;
                if (! readCString (nameEmpty) || nameEmpty)
                    return false;
                if (! walkVar (depth + 1))
                    return false;
            }

            int numChildren = 0;
            if (! readCompressedInt (numChildren) || numChildren < 0 || (size_t) numChildren > remaining())
                return false;

            for (int i = 0; i < numChildren; ++i)
                if (! walkTree (depth + 1))
                    return false;

            return true;
        }
    };
}

namespace StateCodec
{
    juce::MemoryBlock encodeStateWithVersion (const juce::ValueTree& tree, juce::uint32 version)
    {
        juce::MemoryBlock block;
        {
            juce::MemoryOutputStream out (block, false);
            out.write (kMagic, sizeof (kMagic));
            out.writeInt ((int) version);                   // little-endian
            tree.writeToStream (out);
            out.flush();
        }
        return block;
    }

    void encodeStateInto (juce::MemoryBlock& dest, const juce::ValueTree& tree, size_t sizeHint)
    {
        dest.ensureSize (kHeaderSize + sizeHint + 1, false);
        {
            juce::MemoryOutputStream out (dest, false);
            out.write (kMagic, sizeof (kMagic));
            out.writeInt ((int) kStateVersion);             // little-endian
            tree.writeToStream (out);
            out.flush();
        }   // the stream trims dest to the bytes written
    }

    juce::MemoryBlock encodeState (const juce::ValueTree& tree)
    {
        juce::MemoryBlock block;
        encodeStateInto (block, tree, 0);
        return block;
    }

    bool hasMagic (const void* data, size_t sizeInBytes)
    {
        return data != nullptr
            && sizeInBytes >= sizeof (kMagic)
            && std::memcmp (data, kMagic, sizeof (kMagic)) == 0;
    }

    juce::ValueTree decodeState (const void* data, size_t sizeInBytes, juce::uint32& versionOut)
    {
        versionOut = 0;

        // Header first: nothing below is read until size, magic and version pass.
        if (data == nullptr || sizeInBytes < kHeaderSize || ! hasMagic (data, sizeInBytes))
            return {};

        const auto* bytes = static_cast<const juce::uint8*> (data);
        const juce::uint32 version = juce::ByteOrder::littleEndianInt (bytes + 4);

        if (version == 0)
            return {};

        versionOut = version;

        const size_t bodySize = sizeInBytes - kHeaderSize;
        if (bodySize == 0)
            return {};

        // Structural walk: every count and length must fit in the bytes left.
        // A truncated or corrupt body fails here, before JUCE's reader sees it.
        Walker walker { bytes + kHeaderSize, bodySize, 0 };
        if (! walker.walkTree (0))
            return {};

        return juce::ValueTree::readFromData (bytes + kHeaderSize, bodySize);
    }
}

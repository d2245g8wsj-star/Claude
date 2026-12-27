#pragma once

#include <juce_data_structures/juce_data_structures.h>

#include <atomic>

namespace indiewave
{

/** Which sound a plugin has. Now and then a repair in the audio path changes
    what comes out. Sessions made before it keep the sound they were saved
    with; new instances have the repaired one; and a session can be moved over
    by hand, and back.

    The state says which with a property: 1 for the sound before the repair, 2
    for the one after. Before there was a choice nothing was written, so a
    state without the property is one of the earlier ones. */
class SoundVersion
{
public:
    bool usesEarlier() const noexcept                 { return earlier.load (std::memory_order_relaxed); }
    void setUsesEarlier (bool shouldUse) noexcept     { earlier.store (shouldUse, std::memory_order_relaxed); }

    /** True for a session that came in with the earlier sound, whichever it
        uses now: the only kind in which there is something to choose. */
    bool isFromEarlierVersion() const noexcept        { return cameEarlier.load (std::memory_order_relaxed); }

    void write (juce::ValueTree& state) const         { state.setProperty (property(), usesEarlier() ? 1 : 2, nullptr); }

    void read (const juce::ValueTree& state)
    {
        const auto isEarlier = (int) state.getProperty (property(), 1) < 2;
        cameEarlier.store (isEarlier, std::memory_order_relaxed);
        setUsesEarlier (isEarlier);
    }

private:
    static juce::Identifier property() { return "sound"; }

    std::atomic<bool> earlier { false }, cameEarlier { false };
};

} // namespace indiewave

#pragma once

#include "Panel.h"

/** What the units with two channels have in common. */
namespace indiewave::rendered
{

inline float valueOf (juce::AudioProcessorValueTreeState& s, juce::StringRef id) { return s.getRawParameterValue (id)->load(); }
inline bool  isOn    (juce::AudioProcessorValueTreeState& s, juce::StringRef id) { return valueOf (s, id) >= 0.5f; }

inline void setParameter (juce::AudioProcessorValueTreeState& s, juce::StringRef id, float value)
{
    auto* parameter = s.getParameter (id);
    parameter->beginChangeGesture();
    parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
    parameter->endChangeGesture();
}

/** Gives `to` the value `from` has. */
inline void carryOver (juce::AudioProcessorValueTreeState& s, juce::StringRef from, juce::StringRef to)
{
    setParameter (s, to, valueOf (s, from));
}

/** Moves other parameters along with a knob while a hand is on it, as the
    hardware's linking does. Each moves by the knob's travel since the drag
    began, times its sign, so stepped ones land on whole steps rather than
    losing small moves to rounding. Automation and recalled state set each
    parameter as it was saved. */
class Follow
{
public:
    using Followers = std::vector<std::pair<juce::RangedAudioParameter*, float>>;

    Follow (juce::Slider& knob, std::function<bool()> isLinked, Followers targets)
        : source (knob), linked (std::move (isLinked)), followers (std::move (targets))
    {
        source.onDragStart   = [this] { begin(); };
        source.onValueChange = [this] { update(); };
        source.onDragEnd     = [this] { end(); };
    }

private:
    void begin()
    {
        dragging = linked();
        if (! dragging)
            return;

        sourceStart = (float) source.getValue();
        starts.clear();

        for (auto& [parameter, sign] : followers)
        {
            starts.push_back (parameter->convertFrom0to1 (parameter->getValue()));
            parameter->beginChangeGesture();
        }
    }

    void update()
    {
        if (! dragging)
            return;

        const auto travel = (float) source.getValue() - sourceStart;

        for (size_t i = 0; i < followers.size(); ++i)
        {
            auto [parameter, sign] = followers[i];
            const auto target = parameter->getNormalisableRange().snapToLegalValue (starts[i] + sign * travel);
            parameter->setValueNotifyingHost (parameter->convertTo0to1 (target));
        }
    }

    void end()
    {
        if (dragging)
            for (auto& [parameter, sign] : followers)
                parameter->endChangeGesture();

        dragging = false;
    }

    juce::Slider& source;
    std::function<bool()> linked;
    Followers followers;
    std::vector<float> starts;
    float sourceStart { 0.0f };
    bool dragging { false };

    JUCE_DECLARE_NON_COPYABLE (Follow)
};

/** The valve units' second set of controls: out in mid/side unless folded
    away, and in dual mono when the channels are split. */
class SecondSet
{
public:
    enum Mode { dualMono = 0, stereo, midSide };

    SecondSet (juce::AudioProcessorValueTreeState& s, juce::StringArray ids) : state (s), perChannel (std::move (ids)) {}

    int mode() const { return juce::roundToInt (valueOf (state, "mode")); }

    bool wantsOpen() const
    {
        switch (mode())
        {
            case midSide:  return (bool) state.state.getProperty (openProperty(), true);
            case dualMono: return isOn (state, "dual_split");
            default:       return false;
        }
    }

    /** The SPLIT key. */
    void toggle()
    {
        if (mode() == midSide)
        {
            state.state.setProperty (openProperty(), ! wantsOpen(), nullptr);
            return;
        }

        if (mode() == stereo && isOn (state, "dual_split"))
        {
            setParameter (state, "mode", (float) dualMono);
            return;
        }

        // Splitting starts the right channel where the left is, so nothing
        // moves until a control is turned.
        const auto splitting = ! isOn (state, "dual_split");

        if (splitting)
            for (const auto& id : perChannel)
                carryOver (state, id, "side_" + id);

        if (mode() == stereo)
            setParameter (state, "mode", (float) dualMono);

        setParameter (state, "dual_split", splitting ? 1.0f : 0.0f);
    }

    /** The two keys on the second unit: right in dual mono, or side. The unit
        stays out. */
    void show (Mode wanted)
    {
        setParameter (state, "mode", (float) wanted);

        if (! wantsOpen())
            toggle();
    }

private:
    static juce::Identifier openProperty() { return "midSideOpen"; }

    juce::AudioProcessorValueTreeState& state;
    juce::StringArray perChannel;
};

/** A reading shown as a figure: it follows in a few frames, and its highest
    stays for three seconds. */
struct Reading
{
    void push (float now)
    {
        value += (now - value) * 0.4f;

        if (now >= max || --ticks <= 0)
        {
            max = now;
            ticks = 90;
        }
    }

    juce::String text() const { return figure (value < 0.05f ? 0.0f : -value, -100.0f); }
    juce::String maxText() const { return "MAX " + figure (max < 0.05f ? 0.0f : -max, -100.0f); }

    float value { 0.0f }, max { 0.0f };
    int ticks { 0 };
};

/** A level in dB: it rises at once and falls, 24 dB a second unless told
    otherwise; its highest stays for a second and a half. */
struct Peak
{
    explicit Peak (float fallPerFrame = 0.8f, float floorDb = -100.0f) : level (floorDb), hold (floorDb), fall (fallPerFrame) {}

    void push (float now)
    {
        level = juce::jmax (now, level - fall);

        if (level >= hold)
        {
            hold = level;
            ticks = 45;
        }
        else if (--ticks <= 0)
        {
            hold = juce::jmax (level, hold - fall);
        }
    }

    float level, hold;

private:
    float fall;
    int ticks { 0 };
};

/** The bars of the valve units: -13 to +26 dBu, 1.5 dB a segment, falling
    24 dB a second. */
inline void pushDbu (RowControl& row, float peak, float dbfsAtZeroDbu)
{
    row.push ((toDb (peak) - dbfsAtZeroDbu + 13.0f) / 39.0f, 0.8f / 39.0f);
}

/** STEREO, DUAL and M/S for the units that keep a link and a mid/side switch:
    stereo is linked, left/right; the other two start unlinked. */
inline void setLinkMode (juce::AudioProcessorValueTreeState& s, int index)
{
    setParameter (s, "link",     index == 0 ? 1.0f : 0.0f);
    setParameter (s, "mid_side", index == 2 ? 1.0f : 0.0f);
}

inline int linkMode (juce::AudioProcessorValueTreeState& s)
{
    return isOn (s, "mid_side") ? 2 : isOn (s, "link") ? 0 : 1;
}

} // namespace indiewave::rendered

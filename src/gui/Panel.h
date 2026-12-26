#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "../dsp/Shaper.h"
#include "../dsp/Meters.h"
#include "../dsp/WaveformTap.h"

namespace crest::panel
{

/** The two live views behind the display's glass, in the colours of the
    printing beside them. The grids are part of the rendered plate. */

inline const juce::Colour warm  { 0xffffdfae };
inline const juce::Colour amber { 0xffffa63d };
inline const juce::Colour dim   { 0xffd0a873 };
inline const juce::Colour red   { 0xffff5a36 };

/** The transfer curve. */
class Scope final : public juce::Component,
                    private juce::Timer
{
public:
    Scope (juce::AudioProcessorValueTreeState&, MeterSource&, const std::atomic<float>& liveKnee);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void rebuild();
    juce::Point<float> toPixels (float x, float y) const;

    juce::AudioProcessorValueTreeState& apvts;
    MeterSource&                        meters;
    const std::atomic<float>&           adaptedKnee;

    Shaper     shaper, baseShaper;
    juce::Path curvePath, basePath;
    juce::Rectangle<float> plot;

    float lastKnee { -1.0f }, lastBias { -1.0f }, lastLive { -1.0f };
    int   lastMode { -1 };
    float drive    { 0.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Scope)
};

/** The scrolling picture of what the clipper is doing.

    Two envelopes, drawn one over the other: what went into the shaper and what
    came out. The gap between them is the material that was removed, in the red
    of the CLIP row, so the clipping is shown rather than described. Scrolls right to left.
*/
class Waveform final : public juce::Component,
                       private juce::Timer
{
public:
    explicit Waveform (const WaveformTap&);

    void paint (juce::Graphics&) override;

private:
    void timerCallback() override;

    const WaveformTap& tap;
    int lastSeen { 0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Waveform)
};

} // namespace crest::panel

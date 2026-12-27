#pragma once

#include "PluginProcessor.h"
#include "gui/Layout.h"
#include "indiewave/rendered/Channels.h"

namespace lantern
{

/** One unit for both channels; the second channel's controls come out below it
    in mid/side and when dual mono is split. The curves of both are in the window. */
class LanternEditor final : public indiewave::rendered::Editor
{
public:
    explicit LanternEditor (LanternProcessor&);

private:
    void refresh() override;

    LanternProcessor& processor;
    indiewave::rendered::SoundKey soundKey;
    indiewave::rendered::SecondSet second;
    std::vector<std::unique_ptr<indiewave::rendered::Follow>> links;

    /** The meters' last readings: reduction, drive, input, output. */
    std::array<std::array<MeterSource::Held, 4>, 2> held {};

    /** The response of each set, in the window. */
    class Curve final : public juce::Component
    {
    public:
        static constexpr int points = 160;

        static float frequencyAt (int point) noexcept;     ///< 20 Hz to 40 kHz

        struct Band { float hz { 0.0f }; bool in { false }; };
        void set (std::vector<float> first, std::vector<float> second, std::array<Band, eq::numBands> bands);
        void paint (juce::Graphics&) override;

    private:
        std::vector<float> curves[2];
        std::array<Band, eq::numBands> bands;
    };

    std::vector<float> curveOf (bool secondSet) const;

    Curve curve;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LanternEditor)
};

} // namespace lantern

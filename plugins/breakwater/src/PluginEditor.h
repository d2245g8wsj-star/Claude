#pragma once

#include "PluginProcessor.h"
#include "gui/Layout.h"
#include "indiewave/rendered/Channels.h"

namespace breakwater
{

/** The limiter, its display, and below it the advanced settings. */
class BreakwaterEditor final : public indiewave::rendered::Editor
{
public:
    explicit BreakwaterEditor (BreakwaterProcessor&);
    ~BreakwaterEditor() override;

private:
    void refresh() override;
    void widthChosen (int width) override;

    /** About ten seconds of what went in, what came out and what the limiter
        took, scrolling right to left. Input and output are filled envelopes,
        output over input, so what shows above the colour is what was removed.
        The reduction hangs from the top on the same scale. */
    class Scope final : public juce::Component
    {
    public:
        explicit Scope (MeterSource&);

        void refresh (float ceilingDb, const juce::String& footer);
        void paint (juce::Graphics&) override;

    private:
        static constexpr int numColumns = 1400;

        MeterSource& source;
        std::vector<History::Column> columns;
        int readIndex, newest { 0 };
        float ceilingDb { -1.0f };
        juce::String footer;
    };

    /** The loudness figures: a click starts the measurement again. */
    class Reset final : public juce::Component,
                        public juce::SettableTooltipClient
    {
    public:
        explicit Reset (MeterSource&);
        void mouseDown (const juce::MouseEvent&) override { source.resetRequested.store (true); }

    private:
        MeterSource& source;
    };

    juce::String caption() const;
    juce::String footer() const;
    void refreshLoudness();

    BreakwaterProcessor& processor;
    indiewave::rendered::SoundKey soundKey;
    std::unique_ptr<juce::PropertiesFile> userSettings;
    Scope scope;
    Reset reset;

    std::array<indiewave::rendered::Peak, 2> in, out;
    indiewave::rendered::Peak reduction { 0.6f, 0.0f }, compressor { 0.5f, 0.0f };
    float inMax { -100.0f }, outMax { -100.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BreakwaterEditor)
};

} // namespace breakwater

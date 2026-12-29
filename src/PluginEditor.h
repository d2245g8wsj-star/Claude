#pragma once

#include "PluginProcessor.h"
#include "gui/Layout.h"
#include "gui/Panel.h"

namespace crest
{

/** Every coordinate in the editor is in these units; the face is scaled as one. */
inline constexpr int designWidth  = layout::width;
inline constexpr int designHeight = layout::height;

/**
    The gold panel, rendered in Blender (see art/). There are two pictures of
    it, one with every lamp out and one with every lamp on. The face is the
    first; a lit segment, key or lamp is the same place in the second, so each
    glows as it was rendered. Pointers, figures and curves are drawn live.
*/
class CrestEditor final : public juce::AudioProcessorEditor,
                          private juce::Timer
{
public:
    explicit CrestEditor (CrestProcessor&);
    ~CrestEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    /** The two pictures, kept at the size they are shown at. */
    class Plates
    {
    public:
        Plates();

        /** Draws a part of the panel. `g` is in the editor's units. */
        void draw (juce::Graphics& g, bool lit, juce::Rectangle<int> area, float opacity = 1.0f);

        /** Called by the timer: once the size has stopped changing, scales the
            pictures to it. True when they changed. */
        bool settle();

    private:
        juce::Image source[2], scaled[2];
        int wanted { 0 }, previous { 0 };
    };

    class Knob final : public juce::Slider
    {
    public:
        Knob (juce::AudioProcessorValueTreeState&, const layout::Knob&);

        void paint (juce::Graphics&) override;
        bool hitTest (int x, int y) override;
        void mouseEnter (const juce::MouseEvent&) override { repaint(); }
        void mouseExit  (const juce::MouseEvent&) override { repaint(); }

    private:
        const layout::Knob& place;
        juce::AudioProcessorValueTreeState::SliderAttachment attachment;
    };

    /** A key that picks one choice of a parameter, or switches one on and off. */
    class Key final : public juce::Button
    {
    public:
        Key (Plates&, juce::RangedAudioParameter&, const layout::Key&, int choice);

        void paintButton (juce::Graphics&, bool highlighted, bool down) override;
        void clicked() override;

    private:
        Plates& plates;
        const layout::Key& place;
        const int choice;       // -1 for a switch
        juce::ParameterAttachment attachment;
    };

    /** Shown in a session from before 0.13 only: which sound it is running,
        and the way over to the other. */
    class SoundKey final : public juce::Button
    {
    public:
        explicit SoundKey (CrestProcessor&);

        void paintButton (juce::Graphics&, bool highlighted, bool down) override;
        void clicked() override;
        void refresh();

    private:
        CrestProcessor& processor;
        juce::Font font;
    };

    /** The LED rows and the figures beside them. */
    class Meter final : public juce::Component
    {
    public:
        Meter (CrestProcessor&, Plates&);

        void paint (juce::Graphics&) override;
        void refresh();

    private:
        struct Row
        {
            float level { 0.0f }, hold { 0.0f };    // along the row, 0 to 1
            int ticks { 0 };

            void push (float position, float fall);
        };

        CrestProcessor& processor;
        Plates& plates;
        juce::Font figures;
        std::array<Row, 5> rows;
        std::array<float, 4> db { -100.0f, -100.0f, -100.0f, -100.0f };
        float clip { 0.0f }, peak { -100.0f }, ceiling { 1.0f };
        int peakTicks { 0 };
        juce::StringArray texts;
        juce::String latency, version, shown;
    };

    /** What is behind the display's glass: the waveform and the transfer curve.
        A click on a title hides that view, and the other takes the whole of the
        glass. With both there, the grids and titles are those of the plate. */
    class Display final : public juce::Component
    {
    public:
        explicit Display (CrestProcessor&);

        void paint (juce::Graphics&) override;
        void refresh();

    private:
        class Title final : public juce::Button
        {
        public:
            Title (Display&, const juce::String& name, const juce::Identifier& setting, float x);

            void paintButton (juce::Graphics&, bool highlighted, bool down) override;
            void clicked() override;

            const juce::Identifier setting;

        private:
            Display& display;
        };

        bool shows (const Title&) const;

        CrestProcessor& processor;
        juce::Font font;
        juce::Image glass;
        panel::Waveform waveform;
        panel::Scope scope;
        Title waveformTitle, transferTitle;
        bool waveformShown { true }, transferShown { true };
    };

    class Face final : public juce::Component
    {
    public:
        explicit Face (CrestProcessor&);

        void paint (juce::Graphics&) override;
        void refresh();

    private:
        CrestProcessor& processor;
        Plates plates;
        std::vector<std::unique_ptr<juce::Component>> controls;
        Meter meter;
        SoundKey sound;
        Display display;
        bool powered { true };

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Face)
    };

    /** The tooltips, and the value beside a knob that is being turned. */
    class Style final : public juce::LookAndFeel_V4
    {
    public:
        Style();
        void drawTooltip (juce::Graphics&, const juce::String&, int width, int height) override;
    };

    CrestProcessor&     processor;
    Style               lookAndFeel;
    juce::TooltipWindow tooltips { this, 650 };
    Face                face;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CrestEditor)
};

} // namespace crest

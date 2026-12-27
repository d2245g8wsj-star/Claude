#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Layout.h"
#include "indiewave/SoundVersion.h"

/**
    The rendered panels of the range. Each unit is rendered in Blender twice
    (see art/range), once with every lamp out and once with every lamp on. The
    face is the first picture; a lit key, segment or lamp is the same place in
    the second. Pointers, needles, figures and curves are drawn live.
*/
namespace indiewave::rendered
{

/** Two JPEGs in the plugin's binary data. */
struct Pictures { const void* off; int offSize; const void* lit; int litSize; };

/** The two pictures of a unit, kept at the size they are shown at. */
class Plates
{
public:
    Plates (const Unit& u, Pictures p) : unit (u), pictures (p) {}

    void setPictures (Pictures);

    /** Draws a part of the panel. `g` is in the editor's units. */
    void draw (juce::Graphics& g, bool lit, juce::Rectangle<int> area, float opacity = 1.0f);

    /** Called by the timer: once the size has stopped changing, scales the
        pictures to it. True when they changed. */
    bool settle();

private:
    void load();

    const Unit& unit;
    Pictures pictures;
    juce::Image source[2], scaled[2];
    int wanted { 0 }, previous { 0 };
};

class KnobControl final : public juce::Slider
{
public:
    KnobControl (juce::AudioProcessorValueTreeState&, const Knob&, bool darkPointer);

    void paint (juce::Graphics&) override;
    bool hitTest (int x, int y) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit  (const juce::MouseEvent&) override { repaint(); }

    const Knob& place;

private:
    const bool dark;
    juce::AudioProcessorValueTreeState::SliderAttachment attachment;
};

/** A key, or a toggle: picks one choice of a parameter or switches one on and
    off. Without a parameter its state is the editor's to set. */
class KeyControl final : public juce::Button
{
public:
    KeyControl (Plates&, juce::RangedAudioParameter*, const juce::String& id, int choice, int rest, juce::Rectangle<float> face, juce::Rectangle<int> lit);

    void paintButton (juce::Graphics&, bool highlighted, bool down) override;
    void clicked() override;
    bool hitTest (int x, int y) override;

    void setLit (bool on) { setToggleState (on, juce::dontSendNotification); }

    /** For a toggle: what of the lit picture belongs to it, in the unit's
        pixels. Its shadow may lie beside the next toggle's lever. */
    void setLitShape (juce::RectangleList<int> shape) { litShape = std::move (shape); }

    const juce::String id;
    const int choice;

private:
    Plates& plates;
    const int rest;
    const juce::Rectangle<float> face;
    juce::RectangleList<int> litShape;
    std::unique_ptr<juce::ParameterAttachment> attachment;
};

/** A row or column of LED segments. */
class RowControl final : public juce::Component
{
public:
    RowControl (Plates&, const Row&);

    /** `position` 0 to 1 along the row; it rises at once and falls `fall` a
        frame. The highest is held for a second and a half when `keep`. */
    void push (float position, float fall, bool keep = true);
    void paint (juce::Graphics&) override;

    const Row& place;

private:
    Plates& plates;
    float level { 0.0f }, hold { 0.0f };
    int ticks { 0 }, shownLevel { -1 }, shownHold { -1 };
};

/** A moving coil's needle over the rendered paper. */
class NeedleControl final : public juce::Component
{
public:
    explicit NeedleControl (const Needle&);

    /** In the units of the printed scale. */
    void push (float value);
    void paint (juce::Graphics&) override;

    const Needle& place;

private:
    float position;
};

/** The figures behind the glass. */
class Figures final : public juce::Component
{
public:
    explicit Figures (const Unit&);

    void write (juce::StringRef id, const juce::String& text) { write (id, text, {}); }
    void write (juce::StringRef id, const juce::String& text, juce::Colour);
    void paint (juce::Graphics&) override;

private:
    struct Text { const Figure& place; juce::String text; juce::Colour colour; juce::Rectangle<int> area; };
    std::vector<Text> texts;
};

/** One rack unit with its controls. */
class Face final : public juce::Component
{
public:
    Face (juce::AudioProcessorValueTreeState&, const Unit&, Pictures);

    void paint (juce::Graphics&) override;
    void settle() { if (plates.settle()) repaint(); }

    /** By id. These are looked up once, when the editor is made; asking for one
        that is not on the panel is a mistake in the editor. */
    KnobControl&   knob (juce::StringRef id);
    KeyControl&    key (juce::StringRef id, int choice = -1);
    RowControl&    row (juce::StringRef id);
    NeedleControl& needle (juce::StringRef id);
    juce::Rectangle<float> place (juce::StringRef id) const;

    /** How bright a lamp burns, 0 to 1. */
    void light (juce::StringRef id, float brightness);

    /** Controls with no part to play for now are dimmed. */
    void dim (std::initializer_list<const char*> ids, bool shouldBeDim);

    /** The other finish. */
    void setPictures (Pictures);

    const Unit& unit;
    Figures figures;

private:
    Plates plates;
    std::vector<std::unique_ptr<KnobControl>>   knobs;
    std::vector<std::unique_ptr<KeyControl>>    keys;
    std::vector<std::unique_ptr<RowControl>>    rows;
    std::vector<std::unique_ptr<NeedleControl>> needles;
    std::vector<float> lamps;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Face)
};

/** The typeface of the figures at an em of `size` units. */
juce::Font figureFont (float size);

/** Text with its middle at `y`, as the prints place theirs. */
void drawFigure (juce::Graphics&, const juce::String&, float x, float y, float size, juce::Colour,
                 juce::Justification = juce::Justification::left);

/** One decimal with a true minus; minus infinity at or below the floor. */
juce::String figure (float value, float floorDb, int decimals = 1);

/** Where a value sits on a scale, straight between its marks. */
float positionOn (const std::vector<Mark>& scale, float value);

inline float toDb (float gain) { return juce::Decibels::gainToDecibels (gain, -100.0f); }

/** For a session that came in with an earlier sound: takes it to the present
    one, and back. In any other session it is not there. */
class SoundKey final : public juce::Button
{
public:
    /** `repaired` says in a few words what is better. Right of centre in the
        margin under the panels. */
    SoundKey (SoundVersion&, const Unit&, const juce::String& repaired);

    /** @param matters  false while the two sounds are the same at the present
                        settings. */
    void refresh (bool matters = true);

    void clicked() override;
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;

private:
    SoundVersion& sound;
    const Theme& theme;
    const juce::String repaired;
};

/** A plugin's window: one unit, and a second that comes out below it. */
class Editor : public juce::AudioProcessorEditor,
               private juce::Timer
{
public:
    Editor (juce::AudioProcessor&, juce::AudioProcessorValueTreeState&,
            const Unit& first, Pictures, const Unit* second = nullptr, Pictures = {});
    ~Editor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    bool isOpen() const noexcept { return unfolded; }

protected:
    /** Thirty times a second. */
    virtual void refresh() = 0;

    /** The width a hand left the window at. By default kept in the session. */
    virtual void widthChosen (int width);

    void setOpen (bool);

    /** To be called at the end of the plugin's constructor. */
    void begin (bool opened, int defaultWidth);

    juce::AudioProcessorValueTreeState& state;
    Face face;
    std::unique_ptr<Face> below;

private:
    /** The tooltips, and the value beside a knob that is being turned. */
    class Style final : public juce::LookAndFeel_V4
    {
    public:
        explicit Style (const Theme&);
        void drawTooltip (juce::Graphics&, const juce::String&, int width, int height) override;

    private:
        juce::Colour text, edge;
    };

    void timerCallback() override;
    int heightInUnits() const;
    void applyWidth();

    Style style;
    juce::TooltipWindow tooltips { this, 650 };
    bool unfolded { false }, applying { true };
    int chosen { 0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Editor)
};

} // namespace indiewave::rendered

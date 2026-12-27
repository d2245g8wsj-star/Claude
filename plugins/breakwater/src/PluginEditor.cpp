#include "PluginEditor.h"
#include "BreakwaterPanel.h"

namespace breakwater
{

namespace rendered = indiewave::rendered;

namespace
{
    /** Where the editor remembers whether the advanced panel was open, and how
        large it was: in the plugin's state, so a project reopens as it was
        left, and in a user settings file, so a new instance opens at the size
        last used anywhere. The size is counted in the width of the panel
        before 0.7, so that sessions from then open as wide as they were. */
    const juce::Identifier advancedProperty { "advancedView" };
    const juce::Identifier scaleProperty    { "editorScale" };
    constexpr double widthAtScaleOne = 1328.0;

    std::unique_ptr<juce::PropertiesFile> openUserSettings()
    {
        juce::PropertiesFile::Options options;
        options.applicationName     = "Breakwater";
        options.folderName          = "IndieWave Audio";
        options.filenameSuffix      = ".settings";
        options.osxLibrarySubFolder = "Application Support";
        return std::make_unique<juce::PropertiesFile> (options);
    }
}

BreakwaterEditor::BreakwaterEditor (BreakwaterProcessor& p)
    : Editor (p, p.apvts, layout::first(), { BreakwaterPanel::off_jpg, BreakwaterPanel::off_jpgSize, BreakwaterPanel::lit_jpg, BreakwaterPanel::lit_jpgSize },
              &layout::second(), { BreakwaterPanel::off2_jpg, BreakwaterPanel::off2_jpgSize, BreakwaterPanel::lit2_jpg, BreakwaterPanel::lit2_jpgSize }),
      processor (p),
      soundKey (p.sound, layout::first(), "the right step size and dither shaping"),
      userSettings (openUserSettings()),
      scope (p.meters),
      reset (p.meters)
{
    face.key (pid::engine, (int) Engine::modern).setTooltip ("Lookahead limiting with a leveller and eight styles");
    face.key (pid::engine, (int) Engine::analog).setTooltip ("No lookahead: transients keep their shape, like a circuit");
    for (int i = 0; i < (int) styles.size(); ++i)
        face.key (pid::style, i).setTooltip (juce::String (styles[(size_t) i].name) + ": " + styles[(size_t) i].description);

    face.knob (pid::transients).setTooltip ("Pushes drum fronts up before the limiter, or softens them");
    face.knob (pid::lowPunch).setTooltip ("The same, for the kick and bass only");
    face.knob (pid::detail).setTooltip ("Lifts the quiet details between the hits");
    face.knob (pid::target).setTooltip ("The loudness the integrated reading is compared against");
    below->knob (pid::window).setTooltip ("Holds the detector for a quarter of a note's period, so a fast limiter "
                                          "does not follow the cycles of a bass note. C0 is the longest.");
    below->knob (pid::balance).setTooltip ("How the low end and the rest share the reduction: towards Lows the top stays "
                                           "bright, towards Highs the low end stays full");
    below->key (pid::adaptiveLink).setTooltip ("Links the channels more as they become more alike, measured by correlation");
    below->key (pid::sidechain).setTooltip ("Detect on the sidechain input instead of the programme. "
                                            "The true peak stage still watches the programme.");

    auto& advanced = face.key ("!open");
    advanced.setTooltip ("Show the timing, compressor, tone and output settings");
    advanced.onClick = [this]
    {
        state.state.setProperty (advancedProperty, ! isOpen(), nullptr);
        setOpen (! isOpen());
    };

    scope.setBounds (face.place ("scope").toNearestInt());
    reset.setBounds (face.place ("loudness").toNearestInt());
    face.addAndMakeVisible (scope);
    face.addAndMakeVisible (reset);

    // The project's own size first; failing that, the last size used anywhere.
    const auto scale = (double) state.state.getProperty (scaleProperty, userSettings->getDoubleValue (scaleProperty.toString(), 1.0));
    face.addChildComponent (soundKey);
    soundKey.refresh();

    begin (state.state.getProperty (advancedProperty, false), juce::roundToInt (scale * widthAtScaleOne));
}

BreakwaterEditor::~BreakwaterEditor()
{
    userSettings->saveIfNeeded();
}

void BreakwaterEditor::widthChosen (int width)
{
    const auto scale = width / widthAtScaleOne;
    state.state.setProperty (scaleProperty, scale, nullptr);
    userSettings->setValue (scaleProperty.toString(), scale);
}

juce::String BreakwaterEditor::caption() const
{
    if (rendered::isOn (state, pid::delta))
        return "DELTA: what the limiter removes";

    if (rendered::valueOf (state, pid::engine) >= 0.5f)
        return "ANALOG: no lookahead, transients pass with their shape";

    const auto& s = styles[(size_t) juce::jlimit (0, (int) styles.size() - 1, juce::roundToInt (rendered::valueOf (state, pid::style)))];
    return juce::String (s.name).toUpperCase() + ": " + s.description;
}

juce::String BreakwaterEditor::footer() const
{
    auto text = "CORRELATION " + rendered::figure (processor.meters.correlation.load(), -10.0f, 2)
                + "     LINK " + juce::String (juce::roundToInt (processor.meters.link.load() * 100.0f)) + " %";

    if (rendered::isOn (state, pid::compOn))
        text += "     COMP " + rendered::figure (-compressor.level, -200.0f) + " dB";

    if (rendered::isOn (state, pid::sidechain))
        text += "     SIDECHAIN";

    return text;
}

void BreakwaterEditor::refresh()
{
    soundKey.refresh ((WordLength) juce::roundToInt (rendered::valueOf (state, pid::wordLength)) != WordLength::off);

    auto& m = processor.meters;
    const auto place = [] (float db) { return (db + 48.0f) / 48.0f; };

    for (size_t ch = 0; ch < 2; ++ch)
    {
        const auto inputDb = rendered::toDb (m.inputPeak[ch].take()), outputDb = rendered::toDb (m.outputPeak[ch].take());
        in[ch].push (inputDb);
        out[ch].push (outputDb);
        inMax  = juce::jmax (inMax, inputDb);
        outMax = juce::jmax (outMax, outputDb);
        face.row (ch == 0 ? "inL" : "inR").push (place (in[ch].level), 1.0f);
        face.row (ch == 0 ? "outL" : "outR").push (place (out[ch].level), 1.0f);
    }

    reduction.push (m.reduction.take());
    compressor.push (m.compressorReduction.take());
    face.row ("reduction").push (reduction.level / 48.0f, 1.0f);

    const auto& theme = layout::first().theme;
    const juce::Colour warning (theme.red);
    face.figures.write ("in max", rendered::figure (inMax, -99.0f));
    face.figures.write ("reduction max", juce::String (reduction.hold, 1));
    face.figures.write ("out max", rendered::figure (outMax, -99.0f), outMax > -0.01f ? warning : juce::Colour());
    face.figures.write ("caption", caption());
    face.figures.write ("reduction now", "GR " + rendered::figure (-reduction.level, -200.0f) + " dB   MAX " + rendered::figure (-reduction.hold, -200.0f));

    refreshLoudness();
    scope.refresh (rendered::valueOf (state, pid::ceiling), footer());

    // Controls that do nothing in the current mode stay in place, dimmed.
    const auto modern = rendered::valueOf (state, pid::engine) < 0.5f, compressing = rendered::isOn (state, pid::compOn);
    face.dim ({ pid::style }, ! modern);
    below->dim ({ pid::lookahead }, ! modern);
    below->dim ({ pid::compMode, pid::compThreshold, pid::compRatio, pid::compAttack, pid::compRelease, pid::compHighPass }, ! compressing);
    below->figures.write ("comp reduction", compressing ? rendered::figure (-compressor.level, -200.0f) : juce::String ("--"));
    below->row ("comp").push (compressing ? compressor.level / 12.0f : 0.0f, 1.0f, false);

    face.light ("!power", rendered::isOn (state, pid::bypass) ? 0.0f : 1.0f);
    face.key ("!open").setLit (isOpen());
}

void BreakwaterEditor::refreshLoudness()
{
    auto& m = processor.meters;
    auto& figures = face.figures;
    const auto& theme = layout::first().theme;
    const auto lufs = [] (float v) { return v <= -69.9f ? juce::String ("--") : rendered::figure (v, -200.0f); };
    const auto withSign = [] (float v) { return (v > 0.05f ? "+" : "") + rendered::figure (v, -200.0f); };

    const auto integrated = m.integrated.load(), truePeak = rendered::toDb (m.truePeakMax.load()), vu = m.vu.load();
    figures.write ("INTEGRATED", lufs (integrated));
    figures.write ("SHORT TERM", lufs (m.shortTerm.load()));
    figures.write ("MOMENTARY",  lufs (m.momentary.load()));
    figures.write ("RANGE",      juce::String (m.range.load(), 1));
    figures.write ("TRUE PEAK",  truePeak <= -99.0f ? juce::String ("--") : rendered::figure (truePeak, -200.0f, 2),
                   juce::Colour (truePeak > rendered::valueOf (state, pid::ceiling) + 0.05f ? theme.red : theme.warm));
    figures.write ("REDUCTION",  rendered::figure (-reduction.level, -200.0f));
    figures.write ("VU",         vu <= -60.0f ? juce::String ("--") : withSign (vu));
    figures.write ("MATCH",      withSign (m.matchGainDb.load()));

    // Against the delivery target: in the panel's colour within a unit.
    const auto target = loudnessTargets[(size_t) juce::jlimit (0, (int) loudnessTargets.size() - 1,
                                                               juce::roundToInt (rendered::valueOf (state, pid::target)))].lufs;
    const auto known = target < -0.5f && integrated > -69.9f;
    figures.write ("TO TARGET", known ? withSign (integrated - target) : juce::String ("--"),
                   juce::Colour (! known ? theme.dim : std::abs (integrated - target) <= 1.0f ? theme.amber : theme.red));
}

// ---------------------------------------------------------------------------

BreakwaterEditor::Reset::Reset (MeterSource& s) : source (s)
{
    setTooltip ("Click to reset the integrated loudness, range and true peak. VU is referenced to -18 dBFS.");
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

BreakwaterEditor::Scope::Scope (MeterSource& s)
    : source (s), columns ((size_t) numColumns), readIndex (s.history.getWriteIndex())
{
    setInterceptsMouseClicks (false, false);
}

void BreakwaterEditor::Scope::refresh (float newCeiling, const juce::String& newFooter)
{
    const auto writeIndex = source.history.getWriteIndex();

    if (writeIndex == readIndex && juce::exactlyEqual (newCeiling, ceilingDb) && newFooter == footer)
        return;

    // After a long pause only the most recent screenful matters. A smaller
    // index is a history that started again.
    if (writeIndex < readIndex || writeIndex - readIndex > numColumns)
        readIndex = juce::jmax (0, writeIndex - numColumns);

    while (readIndex < writeIndex)
    {
        newest = (newest + 1) % numColumns;
        columns[(size_t) newest] = source.history.getColumn (readIndex++);
    }

    ceilingDb = newCeiling;
    footer = newFooter;
    repaint();
}

void BreakwaterEditor::Scope::paint (juce::Graphics& g)
{
    constexpr float range = 24.0f;      // as printed on the plate
    const auto plot = getLocalBounds().toFloat();
    const auto& theme = layout::first().theme;
    const auto yFor = [plot] (float db) { return plot.getY() + juce::jlimit (0.0f, 1.0f, -db / range) * plot.getHeight(); };

    // The oldest at the left.
    juce::Path input, output, outline, reduction, reductionLine;
    for (auto* p : { &input, &output })
        p->startNewSubPath (plot.getX(), plot.getBottom());
    reduction.startNewSubPath (plot.getX(), plot.getY());

    for (int i = 0; i < numColumns; ++i)
    {
        const auto& c = columns[(size_t) ((newest + 1 + i) % numColumns)];
        const auto x = plot.getX() + plot.getWidth() * (float) i / (float) (numColumns - 1);
        const auto y = yFor (rendered::toDb (c.output)), r = yFor (-c.reduction);

        input .lineTo (x, yFor (rendered::toDb (c.input)));
        output.lineTo (x, y);
        reduction.lineTo (x, r);
        if (i == 0) { outline.startNewSubPath (x, y); reductionLine.startNewSubPath (x, r); }
        else        { outline.lineTo (x, y);          reductionLine.lineTo (x, r); }
    }

    for (auto* p : { &input, &output })
    {
        p->lineTo (plot.getRight(), plot.getBottom());
        p->closeSubPath();
    }
    reduction.lineTo (plot.getRight(), plot.getY());
    reduction.closeSubPath();

    g.setColour (juce::Colour (0xff2c4a4b));
    g.fillPath (input);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff35bfa9), 0.0f, plot.getY(), juce::Colour (0xff0d3f3b), 0.0f, plot.getBottom(), false));
    g.fillPath (output);
    g.setColour (juce::Colour (0xff7df0dd));
    g.strokePath (outline, juce::PathStrokeType (1.0f));
    g.setColour (juce::Colour (0xffd8481f).withAlpha (0.62f));
    g.fillPath (reduction);
    g.setColour (juce::Colour (0xffff8a5c));
    g.strokePath (reductionLine, juce::PathStrokeType (1.4f));

    // The ceiling.
    const auto y = yFor (ceilingDb);
    const float dashes[] = { 5.0f, 4.0f };
    g.setColour (juce::Colours::white.withAlpha (0.8f));
    g.drawDashedLine ({ plot.getX(), y, plot.getRight(), y }, dashes, 2, 1.0f);
    rendered::drawFigure (g, "CEILING " + rendered::figure (ceilingDb, -200.0f), plot.getX() + 6.0f, y + (ceilingDb < -22.0f ? -8.0f : 9.0f), 9.0f,
                          juce::Colours::white.withAlpha (0.75f));
    rendered::drawFigure (g, footer, plot.getX() + 6.0f, plot.getBottom() - 10.0f, 9.0f, juce::Colour (theme.warm).withAlpha (0.8f));
}

} // namespace breakwater

#include "PluginEditor.h"
#include "LanternPanel.h"

namespace lantern
{

namespace rendered = indiewave::rendered;

LanternEditor::LanternEditor (LanternProcessor& p)
    : Editor (p, p.apvts, layout::first(), { LanternPanel::off_jpg, LanternPanel::off_jpgSize, LanternPanel::lit_jpg, LanternPanel::lit_jpgSize },
              &layout::second(), { LanternPanel::off2_jpg, LanternPanel::off2_jpgSize, LanternPanel::lit2_jpg, LanternPanel::lit2_jpgSize }),
      processor (p),
      soundKey (p.sound, layout::first(), "the valves with grid current and the iron with hysteresis"),
      second (p.apvts, pid::perChannel())
{
    face.key ("!open").setTooltip ("Fold the second set of controls out or away. In dual mono, folded, the right channel follows the left");
    face.key ("!open").onClick = [this] { second.toggle(); };
    for (int which : { 1, 2 })
        below->key ("!which", which).onClick = [this, which] { second.show (which == 1 ? rendered::SecondSet::dualMono : rendered::SecondSet::midSide); };

    // Switching IRON leaves the output knob where it is: the stage switched to
    // takes the value the other one had, for both channels.
    auto& iron = face.key (pid::iron);
    iron.onClick = [this, &iron]
    {
        const auto toIron = iron.getToggleState();
        for (const juce::String prefix : { "", "side_" })
            rendered::carryOver (state, prefix + (toIron ? pid::output : pid::outputIron), prefix + (toIron ? pid::outputIron : pid::output));
    };

    // Iron link: the iron's output and the pad move together.
    links.push_back (std::make_unique<rendered::Follow> (face.knob (pid::outputIron),
        [this] { return rendered::isOn (state, pid::ironLink) && rendered::isOn (state, pid::iron); },
        rendered::Follow::Followers { { state.getParameter (pid::ironPad), 1.0f } }));

    for (const juce::String prefix : { "", "side_" })
        for (int b = 1; b <= eq::numBands; ++b)
            (prefix.isEmpty() ? face : *below).key (prefix + pid::listen, b).setTooltip ("Listen: focus on this band");

    // A few units over the plot, so a line at its edge is not cut.
    curve.setBounds (face.place ("curve").expanded (6.0f).toNearestInt());
    curve.setInterceptsMouseClicks (false, false);
    face.addAndMakeVisible (curve);

    face.addChildComponent (soundKey);
    soundKey.refresh();

    begin (second.wantsOpen(), (int) state.state.getProperty ("editorWidth", layout::first().width * 4 / 5));
}

void LanternEditor::refresh()
{
    soundKey.refresh();

    std::array<float, 2> drive {}, out {};
    for (size_t ch = 0; ch < 2; ++ch)
    {
        auto& m = processor.meters.channels[ch];
        drive[ch] = MeterSource::take (m.thdDrive, held[ch][1]);
        out[ch]   = MeterSource::take (m.outPeak, held[ch][3]);
    }

    // Alone, the first unit shows whichever channel works harder; with the
    // second out, each shows its own.
    const auto open = second.wantsOpen();
    const auto first = [open] (const std::array<float, 2>& v) { return open ? v[0] : juce::jmax (v[0], v[1]); };

    rendered::pushDbu (face.row ("out"), first (out), level::dbfsAtZeroDbu);
    rendered::pushDbu (below->row ("out2"), out[1], level::dbfsAtZeroDbu);

    std::array<Curve::Band, eq::numBands> bands;
    const auto settings = processor.settingsFor (false);
    for (size_t b = 0; b < bands.size(); ++b)
        bands[b] = { (float) settings.bands[b].hz, settings.bands[b].in };
    curve.set (curveOf (false), open ? curveOf (true) : std::vector<float> {}, bands);

    // The heater lamp just glows at 1 % THD on the operating level.
    const auto valve = processor.sound.usesEarlier() ? tube::Curve::earlierTanh : tube::Curve::triode;
    const auto heatScale = 0.5f / (level::nominalAmplitude() * tube::ThdCalibration::get (valve).driveFor (1.0f));
    face.light ("!heat", first (drive) * heatScale);
    below->light ("!heat2", drive[1] * heatScale);
    face.light ("!power", rendered::isOn (state, pid::bypass) ? 0.0f : 1.0f);

    // The pad and its link act only with the iron in.
    const auto iron = rendered::isOn (state, pid::iron);
    face.dim ({ pid::ironPad, pid::ironLink }, ! iron);

    face.knob (pid::output).setVisible (! iron);
    face.knob (pid::outputIron).setVisible (iron);
    below->knob (pid::side (pid::output)).setVisible (! iron);
    below->knob (pid::side (pid::outputIron)).setVisible (iron);

    face.key ("!open").setLit (open);
    below->key ("!which", 1).setLit (second.mode() == rendered::SecondSet::dualMono);
    below->key ("!which", 2).setLit (second.mode() == rendered::SecondSet::midSide);
    setOpen (open);
}

std::vector<float> LanternEditor::curveOf (bool secondSet) const
{
    const auto settings = processor.settingsFor (secondSet);
    std::vector<float> response ((size_t) Curve::points);
    for (int i = 0; i < Curve::points; ++i)
        response[(size_t) i] = (float) eq::responseDb (settings, Curve::frequencyAt (i));
    return response;
}

// ---------------------------------------------------------------------------

float LanternEditor::Curve::frequencyAt (int point) noexcept
{
    return 20.0f * std::pow (2000.0f, (float) point / (float) (points - 1));
}

void LanternEditor::Curve::set (std::vector<float> a, std::vector<float> b, std::array<Band, eq::numBands> newBands)
{
    const auto same = [] (const Band& x, const Band& y) { return juce::exactlyEqual (x.hz, y.hz) && x.in == y.in; };

    if (a == curves[0] && b == curves[1] && std::equal (bands.begin(), bands.end(), newBands.begin(), same))
        return;

    curves[0] = std::move (a);
    curves[1] = std::move (b);
    bands = newBands;
    repaint();
}

void LanternEditor::Curve::paint (juce::Graphics& g)
{
    const auto plot = getLocalBounds().toFloat().reduced (6.0f);
    const auto& theme = layout::first().theme;

    // The plate's grid: 20 Hz to 40 kHz, 18 dB either way.
    const auto xFor = [plot] (float hz) { return plot.getX() + plot.getWidth() * std::log (hz / 20.0f) / std::log (2000.0f); };
    const auto yFor = [plot] (float db) { return plot.getCentreY() - plot.getHeight() * 0.5f * db / 18.0f; };

    const auto pathOf = [&] (const std::vector<float>& values)
    {
        juce::Path p;
        for (int i = 0; i < points; ++i)
        {
            const juce::Point<float> at { xFor (frequencyAt (i)), yFor (values[(size_t) i]) };
            if (i == 0) p.startNewSubPath (at); else p.lineTo (at);
        }
        return p;
    };

    const auto stroke = [&g] (const juce::Path& p, juce::Colour colour, float width)
    {
        g.setColour (colour.withAlpha (0.16f));
        g.strokePath (p, juce::PathStrokeType (3.4f * width, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (colour);
        g.strokePath (p, juce::PathStrokeType (width, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    };

    // A curve that leaves the scale leaves the picture.
    g.saveState();
    g.reduceClipRegion (plot.toNearestInt());

    if (curves[1].size() == (size_t) points)
        stroke (pathOf (curves[1]), juce::Colour (0xff6fd0c4), 1.8f);

    if (curves[0].size() != (size_t) points)
    {
        g.restoreState();
        return;
    }

    const auto line = pathOf (curves[0]);
    auto area = line;
    area.lineTo (plot.getRight(), plot.getCentreY());
    area.lineTo (plot.getX(), plot.getCentreY());
    area.closeSubPath();
    g.setColour (juce::Colour (0xff7a3c0c).withAlpha (0.55f));
    g.fillPath (area);
    stroke (line, juce::Colour (theme.amber), 2.4f);
    g.restoreState();

    // The bands sit on the curve where they work.
    const char* const names[] { "LF", "LMF", "HMF", "HF" };
    for (size_t b = 0; b < bands.size(); ++b)
    {
        if (! bands[b].in)
            continue;

        const auto x = xFor (bands[b].hz);
        const auto at = juce::jlimit (0, points - 1, juce::roundToInt ((float) (points - 1) * (x - plot.getX()) / plot.getWidth()));
        const auto db = juce::jlimit (-18.0f, 18.0f, curves[0][(size_t) at]), y = yFor (db);
        g.setColour (juce::Colour (theme.warm));
        g.fillEllipse (juce::Rectangle<float> (9.0f, 9.0f).withCentre ({ x, y }));
        rendered::drawFigure (g, names[b], x, y + (db > 0.0f ? 17.0f : -15.0f), 9.0f, juce::Colour (theme.warm), juce::Justification::horizontallyCentred);
    }
}

} // namespace lantern

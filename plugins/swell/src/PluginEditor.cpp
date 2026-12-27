#include "PluginEditor.h"
#include "SwellPanel.h"

namespace swell
{

namespace rendered = indiewave::rendered;

SwellEditor::SwellEditor (SwellProcessor& p)
    : Editor (p, p.apvts, layout::first(), { SwellPanel::off_jpg, SwellPanel::off_jpgSize, SwellPanel::lit_jpg, SwellPanel::lit_jpgSize },
              &layout::second(), { SwellPanel::off2_jpg, SwellPanel::off2_jpgSize, SwellPanel::lit2_jpg, SwellPanel::lit2_jpgSize }),
      processor (p)
{
    for (int which : { 1, 2 })
        below->key ("!which", which).onClick = [this, which]
        {
            rendered::setParameter (state, pid::mode, (float) (which == 1 ? StripMode::dualMono : StripMode::midSide));
        };

    begin (juce::roundToInt (rendered::valueOf (state, pid::mode)) != (int) StripMode::stereo, (int) state.state.getProperty ("editorWidth", layout::first().width * 4 / 5));
}

void SwellEditor::refresh()
{
    static const std::vector<rendered::Mark> scale { { 0.0f, -48.0f }, { 0.33f, -24.0f }, { 0.6f, -12.0f }, { 0.8f, -6.0f }, { 1.0f, 0.0f } };

    const auto mode = static_cast<StripMode> (juce::roundToInt (rendered::valueOf (state, pid::mode)));
    const auto open = mode != StripMode::stereo, midSide = mode == StripMode::midSide;
    float drives[2][MeterSource::numBands];

    for (size_t ch = 0; ch < 2; ++ch)
    {
        auto& m = processor.meters.channels[ch];
        peaks[ch].push (rendered::toDb (MeterSource::take (m.outputPeak)));
        face.row (ch == 0 ? "out1" : "out2").push (rendered::positionOn (scale, peaks[ch].level), 1.0f);

        for (size_t band = 0; band < MeterSource::numBands; ++band)
            drives[ch][band] = MeterSource::take (m.bandDrive[band]);
    }

    // The strips meter their own output, before mid/side goes back to left
    // and right.
    face.figures.write ("name1", midSide ? "M" : "L");
    face.figures.write ("name2", midSide ? "S" : "R");
    face.figures.write ("peak", rendered::figure (juce::jmax (peaks[0].hold, peaks[1].hold), -90.0f));

    // How hard each band works its transformer; one strip shows the harder
    // working side. A square law, so gentle use shows too.
    const char* const rows[2][MeterSource::numBands] { { "a_lo", "a_mid", "a_hi" }, { "b_lo", "b_mid", "b_hi" } };
    for (size_t band = 0; band < MeterSource::numBands; ++band)
    {
        const auto place = [] (float drive) { return std::sqrt (juce::jlimit (0.0f, 1.0f, drive)); };
        face  .row (rows[0][band]).push (place (open ? drives[0][band] : juce::jmax (drives[0][band], drives[1][band])), 0.04f, false);
        below->row (rows[1][band]).push (place (drives[1][band]), 0.04f, false);
    }

    face.light ("!power", rendered::isOn (state, pid::bypass) ? 0.0f : 1.0f);
    below->key ("!which", 1).setLit (mode == StripMode::dualMono);
    below->key ("!which", 2).setLit (midSide);
    setOpen (open);
}

} // namespace swell

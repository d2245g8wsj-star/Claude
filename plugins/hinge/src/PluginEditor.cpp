#include "PluginEditor.h"
#include "HingePanel.h"

namespace hinge
{

namespace rendered = indiewave::rendered;

HingeEditor::HingeEditor (HingeProcessor& p)
    : Editor (p, p.apvts, layout::first(), { HingePanel::off_jpg, HingePanel::off_jpgSize, HingePanel::lit_jpg, HingePanel::lit_jpgSize },
              &layout::second(), { HingePanel::off2_jpg, HingePanel::off2_jpgSize, HingePanel::lit2_jpg, HingePanel::lit2_jpgSize }),
      processor (p)
{
    for (int i = 0; i < 3; ++i)
        face.key ("!mode", i).onClick = [this, i] { rendered::setLinkMode (state, i); };
    for (int which : { 1, 2 })
        below->key ("!which", which).onClick = [this, which] { rendered::setLinkMode (state, which); };
    face.key (pid::link).setTooltip ("Linked, one set of controls works on both channels");

    begin (! rendered::isOn (state, pid::link), (int) state.state.getProperty ("editorWidth", layout::first().width * 4 / 5));
}

void HingeEditor::refresh()
{
    static const std::vector<rendered::Mark> scale { { 0.0f, -40.0f }, { 0.05f, -36.0f }, { 0.33f, -18.0f }, { 0.6f, -9.0f }, { 1.0f, 0.0f } };

    const auto open = ! rendered::isOn (state, pid::link), midSide = rendered::isOn (state, pid::midSide);
    float moves[2][MeterSource::numShelves];

    for (size_t ch = 0; ch < 2; ++ch)
    {
        auto& m = processor.meters.channels[ch];
        peaks[ch].push (rendered::toDb (MeterSource::take (m.outputPeak)));
        face.row (ch == 0 ? "out1" : "out2").push (rendered::positionOn (scale, peaks[ch].level), 1.0f);

        for (size_t s = 0; s < MeterSource::numShelves; ++s)
            moves[ch][s] = MeterSource::take (m.shelfMovement[s]);
    }

    face.figures.write ("name1", midSide ? "M" : "L");
    face.figures.write ("name2", midSide ? "S" : "R");
    face.figures.write ("peak", rendered::figure (juce::jmax (peaks[0].hold, peaks[1].hold), -90.0f));

    // How far the dynamics move each shelf, 5 dB along the row. One strip
    // shows the side that moves more.
    const char* const rows[2][MeterSource::numShelves] { { "a_lo", "a_hi" }, { "b_lo", "b_hi" } };
    for (size_t s = 0; s < MeterSource::numShelves; ++s)
    {
        face  .row (rows[0][s]).push ((open ? moves[0][s] : juce::jmax (moves[0][s], moves[1][s])) / 5.0f, 0.03f, false);
        below->row (rows[1][s]).push (moves[1][s] / 5.0f, 0.03f, false);
    }

    const auto mode = rendered::linkMode (state);
    for (int i = 0; i < 3; ++i)
        face.key ("!mode", i).setLit (i == mode);

    face.light ("!power", rendered::isOn (state, pid::bypass) ? 0.0f : 1.0f);
    below->key ("!which", 1).setLit (! midSide);
    below->key ("!which", 2).setLit (midSide);
    setOpen (open);
}

} // namespace hinge

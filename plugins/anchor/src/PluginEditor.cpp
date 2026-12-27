#include "PluginEditor.h"
#include "AnchorPanel.h"

namespace anchor
{

namespace rendered = indiewave::rendered;

AnchorEditor::AnchorEditor (AnchorProcessor& p)
    : Editor (p, p.apvts, layout::first(), { AnchorPanel::off_jpg, AnchorPanel::off_jpgSize, AnchorPanel::lit_jpg, AnchorPanel::lit_jpgSize },
              &layout::second(), { AnchorPanel::off2_jpg, AnchorPanel::off2_jpgSize, AnchorPanel::lit2_jpg, AnchorPanel::lit2_jpgSize }),
      processor (p),
      soundKey (p.sound, layout::first(), "the valves with grid current and the iron with hysteresis"),
      second (p.apvts, { pid::threshold, pid::ratio, pid::attack, pid::release, pid::feedback, pid::scFilter,
                         pid::listen, pid::thd, pid::mix, pid::makeUp, pid::makeUpIron, pid::mute })
{
    face.key ("!open").setTooltip ("Fold the second set of controls out or away. In dual mono, folded, the right channel follows the left");
    face.key ("!open").onClick = [this] { second.toggle(); };
    for (int which : { 1, 2 })
        below->key ("!which", which).onClick = [this, which] { second.show (which == 1 ? rendered::SecondSet::dualMono : rendered::SecondSet::midSide); };

    // Switching IRON leaves the make up knob where it is: the stage switched to
    // takes the value the other one had, for both channels.
    auto& iron = face.key (pid::iron);
    iron.onClick = [this, &iron]
    {
        const auto toIron = iron.getToggleState();
        for (const juce::String prefix : { "", "side_" })
            rendered::carryOver (state, prefix + (toIron ? pid::makeUp : pid::makeUpIron), prefix + (toIron ? pid::makeUpIron : pid::makeUp));
    };

    // Iron link: the iron's make up and the pad move together.
    links.push_back (std::make_unique<rendered::Follow> (face.knob (pid::makeUpIron),
        [this] { return rendered::isOn (state, pid::ironLink); },
        rendered::Follow::Followers { { state.getParameter (pid::ironPad), 1.0f } }));

    face.addChildComponent (soundKey);
    soundKey.refresh();

    begin (second.wantsOpen(), (int) state.state.getProperty ("editorWidth", layout::first().width * 4 / 5));
}

void AnchorEditor::refresh()
{
    soundKey.refresh();

    std::array<float, 2> reduction {}, drive {}, in {}, out {};
    for (size_t ch = 0; ch < 2; ++ch)
    {
        auto& m = processor.meters.channels[ch];
        reduction[ch] = MeterSource::take (m.reductionDb, held[ch][0]);
        drive[ch]     = MeterSource::take (m.thdDrive, held[ch][1]);
        in[ch]        = MeterSource::take (m.inPeak, held[ch][2]);
        out[ch]       = MeterSource::take (m.outPeak, held[ch][3]);
    }

    // Alone, the first unit shows whichever channel works harder; with the
    // second out, each shows its own.
    const auto open = second.wantsOpen();
    const auto first = [open] (const std::array<float, 2>& v) { return open ? v[0] : juce::jmax (v[0], v[1]); };

    face.needle ("gr").push (first (reduction));
    rendered::pushDbu (face.row ("in"),  first (in),  level::dbfsAtZeroDbu);
    rendered::pushDbu (face.row ("out"), first (out), level::dbfsAtZeroDbu);
    shown[0].push (first (reduction));
    face.figures.write ("reduction", shown[0].text());
    face.figures.write ("max", shown[0].maxText());

    shown[1].push (reduction[1]);
    below->row ("gr2").push (reduction[1] / 20.0f, 0.02f);
    rendered::pushDbu (below->row ("in2"),  in[1],  level::dbfsAtZeroDbu);
    rendered::pushDbu (below->row ("out2"), out[1], level::dbfsAtZeroDbu);
    below->figures.write ("reduction2", shown[1].text());

    // The heater lamp just glows at 1 % THD on the operating level.
    const auto valve = processor.sound.usesEarlier() ? tube::Curve::earlierTanh : tube::Curve::triode;
    const auto heatScale = 0.5f / (level::nominalAmplitude() * tube::ThdCalibration::get (valve).driveFor (1.0f));
    face.light ("!heat", first (drive) * heatScale);
    below->light ("!heat", drive[1] * heatScale);
    face.light ("!power", rendered::isOn (state, pid::bypass) ? 0.0f : 1.0f);

    // The pad and its link act only with the iron in.
    const auto iron = rendered::isOn (state, pid::iron);
    face.dim ({ pid::ironPad, pid::ironLink }, ! iron);

    face.knob (pid::makeUp).setVisible (! iron);
    face.knob (pid::makeUpIron).setVisible (iron);
    below->knob (pid::side (pid::makeUp)).setVisible (! iron);
    below->knob (pid::side (pid::makeUpIron)).setVisible (iron);

    face.key ("!open").setLit (open);
    below->key ("!which", 1).setLit (second.mode() == rendered::SecondSet::dualMono);
    below->key ("!which", 2).setLit (second.mode() == rendered::SecondSet::midSide);
    setOpen (open);
}

} // namespace anchor

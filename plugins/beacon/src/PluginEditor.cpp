#include "PluginEditor.h"
#include "BeaconPanel.h"

namespace beacon
{

namespace rendered = indiewave::rendered;

BeaconEditor::BeaconEditor (BeaconProcessor& p)
    : Editor (p, p.apvts, layout::first(), { BeaconPanel::off_jpg, BeaconPanel::off_jpgSize, BeaconPanel::lit_jpg, BeaconPanel::lit_jpgSize },
              &layout::second(), { BeaconPanel::off2_jpg, BeaconPanel::off2_jpgSize, BeaconPanel::lit2_jpg, BeaconPanel::lit2_jpgSize }),
      processor (p),
      second (p.apvts, { pid::input, pid::threshold, pid::attack, pid::release, pid::feedFwd, pid::limit,
                         pid::hpf, pid::hpfIn, pid::bell, pid::bellIn, pid::listen,
                         pid::thd, pid::tube, pid::tubeIn, pid::mix, pid::output, pid::dynLink })
{
    face.key ("!open").setTooltip ("Fold the second set of controls out or away. In dual mono, folded, the right channel follows the left");
    face.key ("!open").onClick = [this] { second.toggle(); };
    for (int which : { 1, 2 })
        below->key ("!which", which).onClick = [this, which] { second.show (which == 1 ? rendered::SecondSet::dualMono : rendered::SecondSet::midSide); };

    // Dynamic link: input and threshold move together, output the other way,
    // so the drive changes and the level does not.
    for (auto* unit : { &face, below.get() })
    {
        const juce::String prefix (unit == &face ? "" : "side_");
        const auto linked = [this, prefix] { return rendered::isOn (state, prefix + pid::dynLink); };
        const auto parameter = [this, prefix] (const char* id) { return state.getParameter (prefix + id); };

        links.push_back (std::make_unique<rendered::Follow> (unit->knob (prefix + pid::input), linked,
            rendered::Follow::Followers { { parameter (pid::threshold), 1.0f }, { parameter (pid::output), -1.0f } }));
        links.push_back (std::make_unique<rendered::Follow> (unit->knob (prefix + pid::threshold), linked,
            rendered::Follow::Followers { { parameter (pid::input), 1.0f }, { parameter (pid::output), -1.0f } }));
    }

    // Iron link: output and pad move together while the iron is in.
    links.push_back (std::make_unique<rendered::Follow> (face.knob (pid::output),
        [this] { return rendered::isOn (state, pid::ironLink) && rendered::isOn (state, pid::iron); },
        rendered::Follow::Followers { { state.getParameter (pid::ironPad), 1.0f } }));

    begin (second.wantsOpen(), (int) state.state.getProperty ("editorWidth", layout::first().width * 4 / 5));
}

void BeaconEditor::refresh()
{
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
    static const float heatScale = 0.5f / (level::nominalAmplitude() * tube::ThdCalibration::get().driveFor (1.0f));
    face.light ("!heat", first (drive) * heatScale);
    below->light ("!heat", drive[1] * heatScale);
    face.light ("!power", rendered::isOn (state, pid::bypass) ? 0.0f : 1.0f);

    // The pad and its link act only with the iron in.
    const auto iron = rendered::isOn (state, pid::iron);
    face.dim ({ pid::ironPad, pid::ironLink }, ! iron);

    face.key ("!open").setLit (open);
    below->key ("!which", 1).setLit (second.mode() == rendered::SecondSet::dualMono);
    below->key ("!which", 2).setLit (second.mode() == rendered::SecondSet::midSide);
    setOpen (open);
}

} // namespace beacon

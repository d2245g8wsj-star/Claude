#include "PluginEditor.h"
#include "TidePanel.h"

namespace tide
{

namespace rendered = indiewave::rendered;

TideEditor::TideEditor (TideProcessor& p)
    : Editor (p, p.apvts, layout::first(), { TidePanel::off_jpg, TidePanel::off_jpgSize, TidePanel::lit_jpg, TidePanel::lit_jpgSize })
{
    face.key (pid::cue, 0).setTooltip ("Cue: hear only the left or mid. Click again for both");
    face.key (pid::cue, 2).setTooltip ("Cue: hear only the right or side. Click again for both");

    begin (false, (int) state.state.getProperty ("editorWidth", layout::first().width * 4 / 5));
}

void TideEditor::refresh()
{
    // Linked, the left half drives both channels, so the right half would only
    // be pretending. It stays in place, dimmed.
    face.dim ({ "b_lo_freq", "b_mid_freq", "b_hi_freq", "b_hpf_freq", "b_lo_gain", "b_mid_gain", "b_hi_gain", "b_level",
                "b_lo_shelf", "b_hi_shelf", "b_hpf_in", "b_hpf_x5" }, rendered::isOn (state, pid::link));

    face.light ("!power", rendered::isOn (state, pid::bypass) ? 0.0f : 1.0f);
}

} // namespace tide

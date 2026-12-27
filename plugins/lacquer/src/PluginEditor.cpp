#include "PluginEditor.h"
#include "LacquerPanel.h"

namespace lacquer
{

namespace rendered = indiewave::rendered;

namespace
{
    /** The pictures of a unit in the finish the plugin's state names: 0 is white. */
    rendered::Pictures pictures (int finish, bool second)
    {
        if (second)
            return finish == 0 ? rendered::Pictures { LacquerPanel::white_off2_jpg, LacquerPanel::white_off2_jpgSize, LacquerPanel::white_lit2_jpg, LacquerPanel::white_lit2_jpgSize }
                               : rendered::Pictures { LacquerPanel::off2_jpg, LacquerPanel::off2_jpgSize, LacquerPanel::lit2_jpg, LacquerPanel::lit2_jpgSize };

        return finish == 0 ? rendered::Pictures { LacquerPanel::white_off_jpg, LacquerPanel::white_off_jpgSize, LacquerPanel::white_lit_jpg, LacquerPanel::white_lit_jpgSize }
                           : rendered::Pictures { LacquerPanel::off_jpg, LacquerPanel::off_jpgSize, LacquerPanel::lit_jpg, LacquerPanel::lit_jpgSize };
    }
}

LacquerEditor::LacquerEditor (LacquerProcessor& p)
    : Editor (p, p.apvts, layout::first(), pictures (p.getFinish(), false), &layout::second(), pictures (p.getFinish(), true)),
      processor (p),
      finish (p.getFinish())
{
    for (int i = 0; i < 3; ++i)
        face.key ("!mode", i).onClick = [this, i] { rendered::setLinkMode (state, i); };
    for (int which : { 1, 2 })
        below->key ("!which", which).onClick = [this, which] { rendered::setLinkMode (state, which); };
    face.key (pid::link).setTooltip ("Linked, one set of controls works on both channels");

    for (int i = 0; i < 2; ++i)
        face.key ("!finish", i).onClick = [this, i]
        {
            processor.setFinish (i);
            showFinish (i);
        };

    begin (! rendered::isOn (state, pid::link), (int) state.state.getProperty ("editorWidth", layout::first().width * 4 / 5));
}

void LacquerEditor::showFinish (int wanted)
{
    if (wanted == finish)
        return;

    finish = wanted;
    face.setPictures (pictures (finish, false));
    below->setPictures (pictures (finish, true));
}

void LacquerEditor::refresh()
{
    // The finish lives in the plugin's state, so recalling a session or a
    // preset can change it under an open editor.
    showFinish (processor.getFinish());

    const auto mode = rendered::linkMode (state);
    for (int i = 0; i < 3; ++i)
        face.key ("!mode", i).setLit (i == mode);

    for (int i = 0; i < 2; ++i)
        face.key ("!finish", i).setLit (i == finish);

    face.light ("!power", rendered::isOn (state, pid::bypass) ? 0.0f : 1.0f);
    below->key ("!which", 1).setLit (mode != 2);
    below->key ("!which", 2).setLit (mode == 2);
    setOpen (! rendered::isOn (state, pid::link));
}

} // namespace lacquer

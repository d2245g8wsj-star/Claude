#pragma once

#include "PluginProcessor.h"
#include "gui/Layout.h"
#include "indiewave/rendered/Channels.h"

namespace lacquer
{

/** One strip for both channels; the second comes out below it when they are
    not linked. In white, or in black. */
class LacquerEditor final : public indiewave::rendered::Editor
{
public:
    explicit LacquerEditor (LacquerProcessor&);

private:
    void refresh() override;

    void showFinish (int);

    LacquerProcessor& processor;
    int finish;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LacquerEditor)
};

} // namespace lacquer

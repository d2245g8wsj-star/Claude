#pragma once

#include "PluginProcessor.h"
#include "gui/Layout.h"
#include "indiewave/rendered/Channels.h"

namespace tide
{

/** Both channels side by side: left or mid, right or side. */
class TideEditor final : public indiewave::rendered::Editor
{
public:
    explicit TideEditor (TideProcessor&);

private:
    void refresh() override;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TideEditor)
};

} // namespace tide

#pragma once

#include "PluginProcessor.h"
#include "gui/Layout.h"
#include "indiewave/rendered/Channels.h"

namespace swell
{

/** One strip for both channels; the second comes out below it in dual mono
    and mid/side. */
class SwellEditor final : public indiewave::rendered::Editor
{
public:
    explicit SwellEditor (SwellProcessor&);

private:
    void refresh() override;

    SwellProcessor& processor;
    std::array<indiewave::rendered::Peak, 2> peaks;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SwellEditor)
};

} // namespace swell

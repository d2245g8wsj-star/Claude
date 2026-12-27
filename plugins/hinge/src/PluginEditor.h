#pragma once

#include "PluginProcessor.h"
#include "gui/Layout.h"
#include "indiewave/rendered/Channels.h"

namespace hinge
{

/** One strip for both channels; the second comes out below it when they are
    not linked. */
class HingeEditor final : public indiewave::rendered::Editor
{
public:
    explicit HingeEditor (HingeProcessor&);

private:
    void refresh() override;

    HingeProcessor& processor;
    std::array<indiewave::rendered::Peak, 2> peaks;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HingeEditor)
};

} // namespace hinge

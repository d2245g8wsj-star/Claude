#pragma once

#include "PluginProcessor.h"
#include "gui/Layout.h"
#include "indiewave/rendered/Channels.h"

namespace beacon
{

/** One unit for both channels; the second channel's controls come out below it
    in mid/side and when dual mono is split. */
class BeaconEditor final : public indiewave::rendered::Editor
{
public:
    explicit BeaconEditor (BeaconProcessor&);

private:
    void refresh() override;

    BeaconProcessor& processor;
    indiewave::rendered::SecondSet second;
    std::vector<std::unique_ptr<indiewave::rendered::Follow>> links;

    /** The meters' last readings: reduction, drive, input, output. */
    std::array<std::array<MeterSource::Held, 4>, 2> held {};
    std::array<indiewave::rendered::Reading, 2> shown;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BeaconEditor)
};

} // namespace beacon

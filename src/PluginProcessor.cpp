#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace crest
{

namespace
{
    const juce::Identifier soundProperty { "sound" };

    juce::String dbString (float value, int)
    {
        if (value <= -23.95f)
            return "-inf";

        return juce::String (value, value > -10.0f && value < 10.0f ? 2 : 1) + " dB";
    }

    juce::String percentString (float value, int)
    {
        return juce::String (juce::roundToInt (value)) + " %";
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout CrestProcessor::createParameterLayout()
{
    using Layout  = juce::AudioProcessorValueTreeState::ParameterLayout;
    using FloatP  = juce::AudioParameterFloat;
    using ChoiceP = juce::AudioParameterChoice;
    using BoolP   = juce::AudioParameterBool;
    using Attr    = juce::AudioParameterFloatAttributes;

    Layout layout;

    {
        // Thirty dB of drive on one turn left the part that matters - the first
        // few dB past the ceiling - as a sliver of the travel. Narrower, and
        // skewed so that region gets the middle of the knob.
        juce::NormalisableRange<float> driveRange (-12.0f, 18.0f, 0.01f);
        driveRange.setSkewForCentre (3.0f);

        layout.add (std::make_unique<FloatP> (juce::ParameterID { pid::input, 1 }, "Input",
                                              driveRange, 0.0f,
                                              Attr().withLabel ("dB").withStringFromValueFunction (dbString)));
    }

    layout.add (std::make_unique<FloatP> (juce::ParameterID { pid::ceiling, 1 }, "Ceiling",
                                          juce::NormalisableRange<float> (-24.0f, 0.0f, 0.01f), -0.30f,
                                          Attr().withLabel ("dBFS").withStringFromValueFunction (dbString)));

    juce::StringArray modeNames;
    for (int i = 0; i < numModes; ++i)
        modeNames.add (modeName (static_cast<Mode> (i)));

    layout.add (std::make_unique<ChoiceP> (juce::ParameterID { pid::mode, 1 }, "Character", modeNames, 0));

    layout.add (std::make_unique<FloatP> (juce::ParameterID { pid::knee, 1 }, "Knee",
                                          juce::NormalisableRange<float> (0.0f, 24.0f, 0.1f), 6.0f,
                                          Attr().withLabel ("dB").withStringFromValueFunction (
                                              [] (float value, int) -> juce::String
                                              {
                                                  if (value < 0.05f)
                                                      return "HARD";

                                                  return juce::String (value, 1) + " dB";
                                              })));

    layout.add (std::make_unique<FloatP> (juce::ParameterID { pid::adapt, 1 }, "Adapt",
                                          juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 25.0f,
                                          Attr().withLabel ("%").withStringFromValueFunction (percentString)));

    layout.add (std::make_unique<FloatP> (juce::ParameterID { pid::bias, 1 }, "Bias",
                                          juce::NormalisableRange<float> (-100.0f, 100.0f, 0.1f), 0.0f,
                                          Attr().withLabel ("%").withStringFromValueFunction (percentString)));

    layout.add (std::make_unique<FloatP> (juce::ParameterID { pid::colour, 1 }, "Colour",
                                          juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 35.0f,
                                          Attr().withLabel ("%").withStringFromValueFunction (percentString)));

    {
        // Skewed so the useful range - roughly 40 to 250 Hz, where the body of a
        // kick or a bass note lives - occupies the middle of the travel instead
        // of the first eighth of it.
        juce::NormalisableRange<float> sidechainRange (15.0f, 800.0f, 1.0f);
        sidechainRange.setSkewForCentre (140.0f);

        layout.add (std::make_unique<FloatP> (juce::ParameterID { pid::sidechain, 1 }, "SC LPF",
                                              sidechainRange, 15.0f,
                                              Attr().withLabel ("Hz")
                                                    .withStringFromValueFunction (
                                                        [] (float value, int) -> juce::String
                                                        {
                                                            if (value < sidechainOffBelowHz)
                                                                return "OFF";

                                                            return juce::String (juce::roundToInt (value)) + " Hz";
                                                        })));
    }

    layout.add (std::make_unique<FloatP> (juce::ParameterID { pid::harmonics, 1 }, "Harmonics",
                                          juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 25.0f,
                                          Attr().withLabel ("%").withStringFromValueFunction (percentString)));

    layout.add (std::make_unique<FloatP> (juce::ParameterID { pid::series, 1 }, "Even / Odd",
                                          juce::NormalisableRange<float> (-100.0f, 100.0f, 1.0f), 0.0f,
                                          Attr().withStringFromValueFunction (
                                              [] (float value, int) -> juce::String
                                              {
                                                  if (value < -95.0f) return "EVEN";
                                                  if (value >  95.0f) return "ODD";
                                                  if (std::abs (value) < 5.0f) return "BOTH";

                                                  return (value < 0.0f ? "EVEN " : "ODD ")
                                                       + juce::String (juce::roundToInt (std::abs (value)));
                                              })));

    layout.add (std::make_unique<FloatP> (juce::ParameterID { pid::mix, 1 }, "Mix",
                                          juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f,
                                          Attr().withLabel ("%").withStringFromValueFunction (percentString)));

    layout.add (std::make_unique<FloatP> (juce::ParameterID { pid::output, 1 }, "Output",
                                          juce::NormalisableRange<float> (-24.0f, 12.0f, 0.01f), 0.0f,
                                          Attr().withLabel ("dB").withStringFromValueFunction (dbString)));

    layout.add (std::make_unique<ChoiceP> (juce::ParameterID { pid::os, 1 }, "Oversampling",
                                           juce::StringArray { "OFF", "2x", "4x", "8x", "16x" }, 2));

    layout.add (std::make_unique<ChoiceP> (juce::ParameterID { pid::word, 1 }, "Word",
                                           juce::StringArray { "OFF", "24", "20", "16" }, 0));

    layout.add (std::make_unique<ChoiceP> (juce::ParameterID { pid::dither, 1 }, "Dither",
                                           juce::StringArray { "OFF", "TPDF", "SHAPED" }, 1));

    layout.add (std::make_unique<BoolP> (juce::ParameterID { pid::autoGain, 1 }, "Auto Gain", false));
    layout.add (std::make_unique<BoolP> (juce::ParameterID { pid::tpSafe,   1 }, "TP Safe",   true));
    layout.add (std::make_unique<BoolP> (juce::ParameterID { pid::delta,    1 }, "Delta",     false));
    layout.add (std::make_unique<BoolP> (juce::ParameterID { pid::link,     1 }, "Link",      true));
    layout.add (std::make_unique<BoolP> (juce::ParameterID { pid::bypass,   1 }, "Bypass",    false));

    return layout;
}

CrestProcessor::CrestProcessor()
    : juce::AudioProcessor (BusesProperties()
                                .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                                .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "CREST", createParameterLayout())
{
    inputParam      = findParameter<juce::AudioParameterFloat>  (pid::input);
    ceilingParam    = findParameter<juce::AudioParameterFloat>  (pid::ceiling);
    modeParam       = findParameter<juce::AudioParameterChoice> (pid::mode);
    kneeParam       = findParameter<juce::AudioParameterFloat>  (pid::knee);
    adaptParam      = findParameter<juce::AudioParameterFloat>  (pid::adapt);
    biasParam       = findParameter<juce::AudioParameterFloat>  (pid::bias);
    colourParam     = findParameter<juce::AudioParameterFloat>  (pid::colour);
    harmonicsParam  = findParameter<juce::AudioParameterFloat>  (pid::harmonics);
    seriesParam     = findParameter<juce::AudioParameterFloat>  (pid::series);
    sidechainParam  = findParameter<juce::AudioParameterFloat>  (pid::sidechain);
    mixParam        = findParameter<juce::AudioParameterFloat>  (pid::mix);
    outputParam     = findParameter<juce::AudioParameterFloat>  (pid::output);
    osParam         = findParameter<juce::AudioParameterChoice> (pid::os);
    wordParam       = findParameter<juce::AudioParameterChoice> (pid::word);
    ditherParam     = findParameter<juce::AudioParameterChoice> (pid::dither);
    autoGainParam   = findParameter<juce::AudioParameterBool>   (pid::autoGain);
    tpSafeParam     = findParameter<juce::AudioParameterBool>   (pid::tpSafe);
    deltaParam      = findParameter<juce::AudioParameterBool>   (pid::delta);
    linkParam       = findParameter<juce::AudioParameterBool>   (pid::link);
    bypassParameter = findParameter<juce::AudioParameterBool>   (pid::bypass);
}

bool CrestProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();

    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;

    return layouts.getMainInputChannelSet() == out;
}

void CrestProcessor::prepareToPlay (double sampleRate, int maximumExpectedSamplesPerBlock)
{
    preparedSampleRate = sampleRate;
    preparedBlockSize  = juce::jmax (1, maximumExpectedSamplesPerBlock);

    const auto numChannels = static_cast<size_t> (juce::jmax (1, getTotalNumOutputChannels()));

    for (size_t stage = 0; stage < oversamplers.size(); ++stage)
    {
        oversamplers[stage] = std::make_unique<juce::dsp::Oversampling<float>> (
            numChannels, stage,
            juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple,
            true,    // maximum quality
            true);   // integer latency, so the dry path can be delayed exactly

        oversamplers[stage]->initProcessing (static_cast<size_t> (preparedBlockSize));
        oversamplers[stage]->reset();

        oversamplingGain[stage] = measureRoundTripGain (*oversamplers[stage],
                                                        static_cast<int> (numChannels),
                                                        preparedBlockSize);
    }

    juce::dsp::ProcessSpec spec { sampleRate,
                                  static_cast<juce::uint32> (preparedBlockSize),
                                  static_cast<juce::uint32> (numChannels) };

    dryDelay.prepare (spec);
    dryDelay.setMaximumDelayInSamples (2048);
    dryDelay.reset();

    for (size_t i = 0; i < quantizers.size(); ++i)
        quantizers[i].setSeed (static_cast<uint32_t> (i * 7919u + 13u));

    dryBuffer    .setSize (static_cast<int> (numChannels), preparedBlockSize, false, true, true);

    waveform.prepare (juce::jmax (16, juce::roundToInt (sampleRate * 0.0046)));

    for (auto& t : truePeak) t.reset();

    processedLoudness  .prepare (sampleRate, static_cast<int> (numChannels));

    for (auto* s : { &preGain, &postGain, &makeupGain, &trimGain, &osCorrection })
        s->reset (sampleRate, 0.02);

    mixAmount.reset (sampleRate, 0.02);
    deltaNow .reset (sampleRate, 0.02);
    bypassNow.reset (sampleRate, 0.01);

    for (auto* s : shaping())
        s->reset (sampleRate, 0.02);

    // The host asks for the latency before it sends any audio. The first block
    // looks again, and starts on the settings it finds rather than moving there.
    applySetup (wantedSetup());
    firstBlock = true;

    meters.clear();
}

void CrestProcessor::releaseResources()
{
    for (auto& o : oversamplers)
        if (o != nullptr)
            o->reset();

    dryDelay.reset();
    resetEngine();

    for (auto& q : quantizers) q.reset();

    processedLoudness.reset();
    waveform.reset();

    meters.clear();
}

float CrestProcessor::measureRoundTripGain (juce::dsp::Oversampling<float>& oversampler,
                                            int numChannels, int blockSize)
{
    juce::AudioBuffer<float> buffer (numChannels, blockSize);

    // DC is the cleanest probe: the round trip gain at DC is the sum of the
    // filter coefficients, with no windowing or leakage to argue about.
    const auto passes = juce::jmax (6, 2048 / juce::jmax (1, blockSize) + 4);

    double measured = 1.0;

    for (int pass = 0; pass < passes; ++pass)
    {
        for (int ch = 0; ch < numChannels; ++ch)
            juce::FloatVectorOperations::fill (buffer.getWritePointer (ch), 1.0f, blockSize);

        juce::dsp::AudioBlock<float> block (buffer);

        oversampler.processSamplesUp (block);
        oversampler.processSamplesDown (block);

        if (pass == passes - 1)
        {
            double sum = 0.0;

            // Average the tail of the last block, past any remaining ramp.
            const auto from = blockSize / 2;

            for (int n = from; n < blockSize; ++n)
                sum += (double) buffer.getSample (0, n);

            measured = sum / (double) (blockSize - from);
        }
    }

    oversampler.reset();

    // Anything wildly off means the probe did not settle; leave the level alone
    // rather than "correcting" it by a factor of two.
    return (measured > 0.5 && measured < 2.0) ? (float) (1.0 / measured) : 1.0f;
}

CrestProcessor::Setup CrestProcessor::wantedSetup() const
{
    return { juce::jlimit (0, maxOversamplingStages, osParam->getIndex()),
             tpSafeParam->get(),
             earlierSound.load() };
}

void CrestProcessor::setUsesEarlierSound (bool shouldUse)
{
    if (earlierSound.exchange (shouldUse) != shouldUse)
        updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
}

void CrestProcessor::applySetup (const Setup& next)
{
    setup = next;

    auto& oversampler = *oversamplers[static_cast<size_t> (setup.oversampling)];
    oversampler.reset();

    // The shaping lives in the oversampled domain, so its corner frequencies
    // have to follow the rate it actually runs at.
    const auto osRate = preparedSampleRate * static_cast<double> (1 << setup.oversampling);

    for (auto& c : colour)       c.prepare (osRate);
    for (auto& l : lowSplit)     l.prepare (osRate);
    for (auto& e : clipEnvelope) e.prepare (osRate);
    for (auto& h : harmonics)    h.prepare (osRate);
    for (auto& d : dcBlockers)   d.prepare (setup.earlierSound ? preparedSampleRate : osRate);

    peakGuard.reset();

    const auto latency = oversampler.getLatencyInSamples()
                       + (setup.peakGuard && ! setup.earlierSound ? (float) PeakGuard::latency : 0.0f);

    dryDelay.setDelay (latency);
    setLatencySamples (juce::roundToInt (latency));

    const auto correction = oversamplingGain[static_cast<size_t> (setup.oversampling)];
    osCorrection.setCurrentAndTargetValue (correction);
    appliedOversamplingGain.store (correction, std::memory_order_relaxed);

    warmUp = getLatencySamples() + 16;
}

void CrestProcessor::resetEngine()
{
    for (auto& o : oversamplers)
        if (o != nullptr)
            o->reset();

    for (auto& c : colour)       c.reset();
    for (auto& l : lowSplit)     l.reset();
    for (auto& e : clipEnvelope) e.reset();
    for (auto& h : harmonics)    h.reset();
    for (auto& d : dcBlockers)   d.reset();

    peakGuard.reset();
}

void CrestProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const auto numSamples = buffer.getNumSamples();
    const auto totalIn    = getTotalNumInputChannels();
    const auto totalOut   = getTotalNumOutputChannels();

    for (int ch = totalIn; ch < totalOut; ++ch)
        buffer.clear (ch, 0, numSamples);

    const auto numChannels = juce::jlimit (0, 2, juce::jmin (totalIn, totalOut));

    if (numChannels == 0 || numSamples == 0)
        return;

    const auto wanted = wantedSetup();

    updateTargets (numChannels);

    if (firstBlock)
    {
        // Nothing has sounded yet, so there is nothing to move from.
        if (! (wanted == setup))
            applySetup (wanted);

        snapSmoothers();
        bypassNow.setCurrentAndTargetValue (bypassParameter->get() ? 1.0f : 0.0f);
        fade       = 1.0f;
        warmUp     = 0;
        firstBlock = false;
    }

    // ------------------------------------------------------------- input meter
    for (int ch = 0; ch < numChannels; ++ch)
        meters.inputPeak[ch].push (buffer.getMagnitude (ch, 0, numSamples));

    // The block is taken in pieces where something changes within it: a setup
    // is switched while the output is faded down, and the output stays down (or
    // on the bypassed side) until the filters have filled up again.
    const auto fadeSamples = juce::jmax (1, juce::roundToInt (preparedSampleRate * 0.005));

    for (int start = 0; start < numSamples;)
    {
        const auto switching = ! (wanted == setup);

        if (switching && fade <= 0.0f)
        {
            applySetup (wanted);
            continue;
        }

        if (bypassParameter->get())
        {
            bypassNow.setTargetValue (1.0f);
        }
        else if (engineIdle)
        {
            resetEngine();
            snapSmoothers();
            engineIdle = false;
            warmUp     = getLatencySamples() + 16;
        }
        else if (warmUp == 0)
        {
            bypassNow.setTargetValue (0.0f);
        }

        auto count = juce::jmin (numSamples - start, preparedBlockSize);

        if (switching)        count = juce::jmin (count, juce::jmax (1, (int) std::ceil (fade * (float) fadeSamples)));
        else if (warmUp > 0)  count = juce::jmin (count, warmUp);

        juce::AudioBuffer<float> segment (buffer.getArrayOfWritePointers(), buffer.getNumChannels(), start, count);

        // Coming out of bypass the output is on the dry side while the filters
        // fill, so only a switch of setup needs the silence.
        const auto hold = switching || (warmUp > 0 && fade < 1.0f);
        processSegment (segment, numChannels, hold ? 0.0f : 1.0f);

        if (! switching)
            warmUp = juce::jmax (0, warmUp - count);

        start += count;
    }

    processedLoudness.process (buffer.getArrayOfReadPointers(), numChannels, numSamples);
    publishLoudness();

    pushOutputPeaks (buffer, numChannels);
}

void CrestProcessor::updateTargets (int numChannels)
{
    const auto ceilingLin = juce::Decibels::decibelsToGain (ceilingParam->get());
    const auto inputLin   = juce::Decibels::decibelsToGain (inputParam->get());

    // Folding the ceiling into the gain staging keeps the shaper itself in a
    // fixed 0...1 domain: everything below 1.0 passes untouched, and 1.0 is the
    // ceiling by construction.
    preGain   .setTargetValue (juce::jmax (1.0e-6f, inputLin / ceilingLin));
    postGain  .setTargetValue (juce::jmax (1.0e-6f, ceilingLin));
    makeupGain.setTargetValue (autoGainParam->get() ? juce::jmax (1.0e-6f, 1.0f / inputLin) : 1.0f);
    trimGain  .setTargetValue (juce::Decibels::decibelsToGain (outputParam->get()));
    mixAmount .setTargetValue (mixParam->get() * 0.01f);
    deltaNow  .setTargetValue (deltaParam->get() ? 1.0f : 0.0f);

    kneeNow     .setTargetValue (kneeParam->get());          // dB below the ceiling
    adaptNow    .setTargetValue (adaptParam->get() * 0.01f);
    biasNow     .setTargetValue (biasParam->get() * 0.01f);
    colourNow   .setTargetValue (colourParam->get() * 0.01f);
    harmonicsNow.setTargetValue (harmonicsParam->get() * 0.01f);
    seriesNow   .setTargetValue (seriesParam->get() * 0.01f);
    linkNow     .setTargetValue (linkParam->get() && numChannels == 2 ? 1.0f : 0.0f);

    // One change of character at a time: a second one waits for the first.
    if (const auto next = static_cast<Mode> (modeParam->getIndex()); next != mode && ! modeNow.isSmoothing())
    {
        previousMode = mode;
        mode         = next;
        modeNow.setCurrentAndTargetValue (0.0f);
        modeNow.setTargetValue (1.0f);
    }

    // The sidechain runs on the clipper's difference signal, so it is only ever
    // fed something non-zero while the clipper is actually working.
    const auto sidechainHz = sidechainParam->get();
    const auto sidechainOn = sidechainHz >= sidechainOffBelowHz;

    if (sidechainOn)
        for (auto& l : lowSplit)
        {
            if (! sidechainActive)
                l.reset();

            l.setCutoff (sidechainHz);
        }

    sidechainNow.setTargetValue (sidechainOn ? 1.0f : 0.0f);
    sidechainActive = sidechainOn || sidechainNow.getCurrentValue() > 0.0f;
    sidechainRunning.store (sidechainOn, std::memory_order_relaxed);

    // Only the asymmetric paths can produce an offset. With bias and colour at
    // zero the shaper is an odd function, so the high pass would cost phase
    // rotation in return for removing DC that does not exist.
    // Compared against a threshold rather than exactly zero: a bias of a
    // hundredth of a percent produces an offset far below the noise floor of
    // any word length this plugin can output, which is not worth a high pass
    // and the phase rotation that comes with it.
    // Harmonics are deliberately absent from this test: the stage removes the
    // offset from its own output, so the main path never needs a high pass on
    // its account and keeps its phase response untouched.
    const auto needsDcBlocker = std::abs (biasParam->get()) > 0.01f || colourParam->get() > 0.01f;

    if (needsDcBlocker && ! dcBlockerActive)
        for (auto& d : dcBlockers)
            d.reset();

    // Once it has run it goes on until the offset it was holding has died away,
    // because letting go of it at once is a step in the output.
    if (needsDcBlocker)
        dcTail = juce::roundToInt (preparedSampleRate * 0.5);

    dcBlockerActive = needsDcBlocker || dcTail > 0;
    dcBlockerRunning.store (dcBlockerActive, std::memory_order_relaxed);
}

void CrestProcessor::snapSmoothers()
{
    for (auto* s : { &preGain, &postGain, &makeupGain, &trimGain })
        s->setCurrentAndTargetValue (s->getTargetValue());

    for (auto* s : { &mixAmount, &deltaNow })
        s->setCurrentAndTargetValue (s->getTargetValue());

    mode = previousMode = static_cast<Mode> (modeParam->getIndex());
    modeNow.setCurrentAndTargetValue (1.0f);

    for (auto* s : shaping())
        s->setCurrentAndTargetValue (s->getTargetValue());
}

/** Brings everything the shaping controls set to where they are now. */
void CrestProcessor::updateShapers()
{
    const auto bias = biasNow.getCurrentValue();

    for (auto& s : shapers)
    {
        s.setTransition (previousMode, modeNow.getCurrentValue());
        s.setParameters (mode, kneeNow.getCurrentValue(), bias);
    }

    // The envelope is driven against the *unadapted* threshold, so the
    // adaptation cannot feed back into its own trigger.
    triggerLevel = juce::jmin (shapers[0].thresholdPos, shapers[0].thresholdNeg);

    for (auto& c : colour)
        c.setAmount (colourNow.getCurrentValue());

    for (auto& h : harmonics)
        h.setParameters (harmonicsNow.getCurrentValue(), seriesNow.getCurrentValue());
}

void CrestProcessor::processSegment (juce::AudioBuffer<float>& buffer, int numChannels, float fadeTarget)
{
    const auto numSamples = buffer.getNumSamples();
    const auto fadeStep   = (float) (1.0 / (preparedSampleRate * 0.005));

    const auto nextFade = [this, fadeTarget, fadeStep]
    {
        fade = fadeTarget > fade ? juce::jmin (fadeTarget, fade + fadeStep)
                                 : juce::jmax (fadeTarget, fade - fadeStep);
        return fade * fade * (3.0f - 2.0f * fade);     // no corners at either end
    };

    // ------------------------------------------------------------------ bypass
    // Still runs through the delay line, so switching bypass does not shift the
    // signal in time relative to the rest of the session.
    if (bypassParameter->get() && bypassNow.getCurrentValue() >= 1.0f)
    {
        for (int n = 0; n < numSamples; ++n)
        {
            const auto f = nextFade();

            for (int ch = 0; ch < numChannels; ++ch)
            {
                auto* data = buffer.getWritePointer (ch);
                dryDelay.pushSample (ch, data[n]);
                data[n] = dryDelay.popSample (ch) * f;
            }
        }

        meters.reduction.push (0.0f);
        engineIdle = true;
        return;
    }

    const auto earlier  = setup.earlierSound;
    const auto guarding = setup.peakGuard;

    for (auto& q : quantizers)
        q.setParameters (static_cast<WordLength> (wordParam->getIndex()),
                         static_cast<DitherType> (ditherParam->getIndex()), setup.earlierSound);

    updateShapers();

    displayThresholdPos.store (shapers[0].thresholdPos, std::memory_order_relaxed);
    displayThresholdNeg.store (shapers[0].thresholdNeg, std::memory_order_relaxed);

    // --------------------------------------------------------------- dry copy
    dryBuffer.setSize (numChannels, numSamples, false, false, true);

    for (int ch = 0; ch < numChannels; ++ch)
        dryBuffer.copyFrom (ch, 0, buffer, ch, 0, numSamples);

    // --------------------------------------------------- input trim + ceiling
    for (int n = 0; n < numSamples; ++n)
    {
        const auto g = preGain.getNextValue();

        for (int ch = 0; ch < numChannels; ++ch)
            buffer.getWritePointer (ch)[n] *= g;
    }

    // What the shaper is about to see, kept for the scrolling display. Taken
    // here rather than after it so the two envelopes the display draws are the
    // same signal before and after, in the same units.
    waveformInput.setSize (1, numSamples, false, false, true);

    {
        auto* destination = waveformInput.getWritePointer (0);

        for (int n = 0; n < numSamples; ++n)
        {
            auto sum = 0.0f;

            for (int ch = 0; ch < numChannels; ++ch)
                sum += buffer.getReadPointer (ch)[n];

            destination[n] = sum / (float) numChannels;
        }
    }

    // ------------------------------------------------------- clip, oversampled
    juce::dsp::AudioBlock<float> block (buffer.getArrayOfWritePointers(),
                                        static_cast<size_t> (numChannels),
                                        static_cast<size_t> (numSamples));

    auto& oversampler = *oversamplers[static_cast<size_t> (setup.oversampling)];
    auto  osBlock     = oversampler.processSamplesUp (block);

    const auto factor = 1 << setup.oversampling;
    const auto count  = static_cast<size_t> (numChannels);

    std::array<float*, 2> samples { osBlock.getChannelPointer (0),
                                    numChannels == 2 ? osBlock.getChannelPointer (1) : nullptr };

    float frameDrive     = 0.0f;
    float frameReduction = 0.0f;
    std::array<bool, 2> lit { false, false };

    for (int n = 0; n < numSamples; ++n)
    {
        // Every control glides, a step at a time at the host's rate.
        auto moving = false;

        for (auto* s : shaping())
            moving = moving || s->isSmoothing();

        if (moving)
        {
            for (auto* s : shaping())
                s->getNextValue();

            updateShapers();
        }

        const auto link       = linkNow.getCurrentValue();
        const auto baseKnee   = kneeNow.getCurrentValue();
        const auto adaptation = adaptNow.getCurrentValue();
        const auto sidechain  = sidechainNow.getCurrentValue();
        const auto bias       = biasNow.getCurrentValue();

        for (int k = n * factor; k < (n + 1) * factor; ++k)
        {
            std::array<float, 2> raw {}, x {}, gain { 1.0f, 1.0f };

            for (size_t ch = 0; ch < count; ++ch)
                raw[ch] = colour[ch].process (samples[ch][k]);

            // Linked, the pair is judged as one. The envelopes read it before
            // the harmonics are added, so the stage they scale cannot feed back
            // into its own trigger.
            const auto loudest = juce::jmax (std::abs (raw[0]), std::abs (raw[1]));

            for (size_t ch = 0; ch < count; ++ch)
            {
                const auto density = ClipEnvelope::shape (clipEnvelope[ch].process (
                    (link > 0.5f ? loudest : std::abs (raw[ch])) > triggerLevel));

                x[ch] = harmonics[ch].process (raw[ch], density);

                // Knee is the corner for sustained material, which is where a
                // corner can actually be heard. Adapt pulls transients back
                // towards a square one, because a few samples taken squarely
                // off a peak are inaudible and keep the punch that a rounded
                // corner would smear.
                if (adaptation > 1.0e-4f)
                    shapers[ch].setParameters (mode, baseKnee * (1.0f - adaptation * (1.0f - density)), bias);

                // Each side of the wave has its own threshold, so the sign goes
                // in with it. Before 0.13 a linked pair went in without, and
                // bias lost its even harmonics.
                const auto in = earlier && link > 0.5f ? std::abs (x[ch]) : x[ch];

                if (std::abs (in) > 1.0e-9f)
                    gain[ch] = shapers[ch].process (in) / in;
            }

            // The lower of the two gains goes to both, which keeps the stereo
            // image where it was; clipping the two channels independently pulls
            // hard-panned peaks toward the centre.
            const auto shared = juce::jmin (gain[0], gain[1]);

            for (size_t ch = 0; ch < count; ++ch)
            {
                const auto g = gain[ch] + (shared - gain[ch]) * link;

                frameDrive     = juce::jmax (frameDrive, std::abs (x[ch]));
                frameReduction = juce::jmax (frameReduction, 1.0f - g);
                lit[ch]        = lit[ch] || (g < 0.999f && std::abs (x[ch]) > 1.0e-9f);

                auto y = x[ch] * g;

                // Hand back the low frequency part of what was just removed.
                if (sidechainActive)
                    y += sidechain * lowSplit[ch].process (x[ch] - y);

                if (! earlier)
                {
                    if (dcBlockerActive)
                        y = dcBlockers[ch].process (y);

                    // What the sidechain and the high pass lifted over the
                    // ceiling comes off here, where it does not fold back.
                    if (guarding)
                        y = juce::jlimit (-1.0f, 1.0f, y);
                }

                samples[ch][k] = y;
            }
        }
    }

    oversampler.processSamplesDown (block);

    dcTail = juce::jmax (0, dcTail - numSamples);

    {
        const auto density    = ClipEnvelope::shape (clipEnvelope[0].value());
        const auto adaptation = adaptNow.getCurrentValue();

        displayDensity.store (density, std::memory_order_relaxed);
        displayKnee.store (kneeNow.getCurrentValue() * (1.0f - adaptation * (1.0f - density)), std::memory_order_relaxed);
    }

    {
        const auto* source = waveformInput.getReadPointer (0);

        for (int n = 0; n < numSamples; ++n)
        {
            auto sum = 0.0f;

            for (int ch = 0; ch < numChannels; ++ch)
                sum += buffer.getReadPointer (ch)[n];

            waveform.push (source[n], sum / (float) numChannels);
        }
    }

    meters.driveMagnitude.push (frameDrive);
    meters.reduction.push (frameReduction);

    if (lit[0]) meters.clipLightL.store (true, std::memory_order_relaxed);
    if (lit[1]) meters.clipLightR.store (true, std::memory_order_relaxed);

    // ------------------------------------------------------------- output side
    for (int n = 0; n < numSamples; ++n)
    {
        const auto post       = postGain.getNextValue();
        const auto correction = osCorrection.getNextValue();
        const auto makeup     = makeupGain.getNextValue();
        const auto trim       = trimGain.getNextValue();
        const auto mix        = mixAmount.getNextValue();
        const auto delta      = deltaNow.getNextValue();
        const auto bypassed   = bypassNow.getNextValue();
        const auto f          = nextFade();

        std::array<float, 2> wet {};

        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto& w = wet[static_cast<size_t> (ch)];
            w = buffer.getReadPointer (ch)[n];

            if (earlier && dcBlockerActive)
                w = dcBlockers[static_cast<size_t> (ch)].process (w);

            w *= correction;

            if (earlier && guarding)
                w = juce::jlimit (-1.0f, 1.0f, w);
        }

        // The filter on the way down rings past the ceiling. This takes that
        // back, between the samples as well as on them. It sits after the gain
        // correction so that its limit and the ceiling are the same number.
        if (guarding && ! earlier)
            peakGuard.process (wet.data(), numChannels, linkNow.getTargetValue() > 0.5f);

        for (int ch = 0; ch < numChannels; ++ch)
        {
            const auto w = wet[static_cast<size_t> (ch)] * post * makeup;

            dryDelay.pushSample (ch, dryBuffer.getSample (ch, n));
            const auto dry = dryDelay.popSample (ch);

            auto out = dry + (w - dry) * mix;

            if (delta > 0.0f)
                out += ((w - dry) - out) * delta;

            out = quantizers[static_cast<size_t> (ch)].process (out * trim * f);

            buffer.getWritePointer (ch)[n] = bypassed > 0.0f ? out + (dry * f - out) * bypassed : out;
        }
    }
}

void CrestProcessor::pushOutputPeaks (const juce::AudioBuffer<float>& buffer, int numChannels)
{
    for (int ch = 0; ch < numChannels; ++ch)
    {
        meters.outputPeak[ch].push (buffer.getMagnitude (ch, 0, buffer.getNumSamples()));
        meters.outputTruePeak.push (truePeak[static_cast<size_t> (ch)].process (buffer.getReadPointer (ch), buffer.getNumSamples()));
    }
}

void CrestProcessor::publishLoudness()
{
    // The readouts follow what is actually leaving the plugin.
    const auto& source = processedLoudness;

    displayMomentary .store (source.momentary(),  std::memory_order_relaxed);
    displayShortTerm .store (source.shortTerm(),  std::memory_order_relaxed);
    displayIntegrated.store (source.integrated(), std::memory_order_relaxed);
}

juce::AudioProcessorEditor* CrestProcessor::createEditor()
{
    return new CrestEditor (*this);
}

void CrestProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto state = apvts.copyState(); state.isValid())
    {
        state.setProperty (soundProperty, usesEarlierSound() ? 1 : 2, nullptr);

        juce::MemoryOutputStream stream (destData, false);
        state.writeToStream (stream);
    }
}

void CrestProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto tree = juce::ValueTree::readFromData (data, static_cast<size_t> (sizeInBytes));

    if (! tree.isValid() || ! tree.hasType (apvts.state.getType()))
        return;

    // 1 is the sound up to 0.12, 2 that of 0.13. Before 0.13 nothing was
    // written, so a state without a number is one of those.
    const auto earlier = (int) tree.getProperty (soundProperty, 1) < 2;

    apvts.replaceState (tree);
    earlierSession = earlier;
    earlierSound   = earlier;
}

} // namespace crest

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new crest::CrestProcessor();
}

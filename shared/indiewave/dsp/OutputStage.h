#pragma once

#include "Tube.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace indiewave::dsp
{

/** A Carnhill style audio transformer. Beacon has four, one at each channel's
    input, always in circuit, and one at each output in RED mode; Anchor and
    Lantern have the output ones.

    A transformer saturates on flux, and flux is the integral of the voltage
    across the winding, so for the same level a low note pushes the core much
    harder than a high one. The flux is followed with a one pole low pass
    whose corner sits below the audio band (at low frequencies it tracks the
    signal, above the corner it falls an octave at a time), and only the part
    of it the core cannot carry is taken off the output. Quiet or high
    material passes untouched; loud bass comes out with a rounded, mostly odd
    series, which is the sound of iron.

    Under that sits hysteresis: the core's magnetisation lags the field and
    only follows it once the change is large enough to move the domains.
    That is followed with play operators on the flux, memories that stay put
    until the flux moves more than their width away from them; a small share
    of each difference is taken off the output. Three widths a factor of four
    apart stand in for the spread of domain sizes in a real core, so the
    effect sets in gradually from low levels up rather than at one level: a
    quiet bass note through iron gets a little odd distortion and phase lag,
    a larger share at moderate levels, and then the core starts to
    saturate.

    The rest is linear: the coupling capacitor's high pass at the bottom and
    the leakage inductance resonating with the winding capacitance at the top.
*/
class Transformer
{
public:
    struct Voicing
    {
        float coreSoftness;      ///< 1 / the flux the core carries before bending
        float couplingHz;
        float resonanceHz;
        float resonanceQ;
        float hysteresisWidth;   ///< flux change before the widest domains follow
        float hysteresisAmount;  ///< share of the lag taken off the output, at that width
    };

    /** The input side runs at line level with plenty of core; the overall
        response of the unit is 12 Hz to 150 kHz at -3 dB. */
    static constexpr Voicing input  { 0.45f, 8.0f, 150000.0f, 0.70f, 0.03f, 0.004f };

    /** Anchor's and Lantern's output before 0.4: without the hysteresis. */
    static constexpr Voicing earlierOutput { 0.80f, 5.0f, 48000.0f, 0.85f, 0.05f, 0.0f };

    /** The output side is driven by the tube stage and is meant to be heard. */
    static constexpr Voicing output { 0.80f, 5.0f, 48000.0f, 0.85f, 0.05f, 0.008f };

    static constexpr float fluxCornerHz = 25.0f;

    explicit Transformer (Voicing v) noexcept : voicing (v) {}

    /** Takes effect at once; only the hysteresis may differ, as the filters
        are designed in prepare(). */
    void setHysteresis (float amount) noexcept { voicing.hysteresisAmount = amount; }

    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        constexpr double pi = 3.14159265358979323846;

        const auto fluxG = std::tan (pi * fluxCornerHz / sampleRate);
        fluxCoeff = fluxG / (1.0 + fluxG);

        const auto cg = std::tan (pi * voicing.couplingHz / sampleRate);
        couplingCoeff = cg / (1.0 + cg);

        // The resonance would sit past Nyquist at low inner rates; it is only
        // there to shape the top octave, so keep it in band.
        const auto hz = std::min ((double) voicing.resonanceHz, 0.42 * sampleRate);
        g = std::tan (pi * hz / sampleRate);
        r = 1.0 / (2.0 * voicing.resonanceQ);
        norm = 1.0 / (1.0 + 2.0 * r * g + g * g);

        reset();
    }

    void reset() noexcept
    {
        flux = coupling = h1 = h2 = 0.0;
        magnetisation.fill (0.0f);
    }

    float process (float x) noexcept
    {
        // The filters are in double: at four times the rate corners this low
        // move a float's state by less than it can resolve.
        const auto w = (x - flux) * fluxCoeff;
        const auto f = (float) (w + flux);
        flux += 2.0 * w;

        // Flux the core cannot carry, in output units.
        const auto k = voicing.coreSoftness;
        const auto lost = f - std::tanh (f * k) / k;

        // Each part of the magnetisation follows the flux only once it is
        // far enough away. Each lags by at most its own width, so at low
        // levels only the narrow ones contribute and the effect fades out
        // with level; the sum is scaled so that, with all of them lagging
        // fully, it is the size the voicing sets.
        constexpr float widthRatio = 0.25f;
        constexpr float fullLag    = 1.0f + widthRatio + widthRatio * widthRatio;

        auto lag = 0.0f;
        auto width = voicing.hysteresisWidth;

        for (auto& m : magnetisation)
        {
            m = std::clamp (m, f - width, f + width);
            lag += f - m;
            width *= widthRatio;
        }

        auto y = (double) (x - lost - voicing.hysteresisAmount * lag / fullLag);

        // Coupling capacitor.
        const auto v = (y - coupling) * couplingCoeff;
        const auto low = v + coupling;
        coupling = low + v;
        y -= low;

        // Leakage resonance, a gentle low pass with a little lift before it.
        const auto hp = (y - (2.0 * r + g) * h1 - h2) * norm;
        const auto bp = g * hp + h1;
        const auto lp = g * bp + h2;
        h1 = g * hp + bp;
        h2 = g * bp + lp;

        return (float) lp;
    }

private:
    Voicing voicing;

    double sampleRate { 192000.0 };
    double fluxCoeff { 0.0 }, couplingCoeff { 0.0 };
    double g { 0.0 }, r { 0.5 }, norm { 1.0 };
    double flux { 0.0 }, coupling { 0.0 }, h1 { 0.0 }, h2 { 0.0 };
    std::array<float, 3> magnetisation {};
};

/** The two output paths of the unit. RED: a tube line amplifier into a
    transformer, ending in a passive attenuator (the IRON PAD). GREEN: an
    electronically balanced stage that adds nothing. They are crossfaded
    rather than switched, so changing path does not click.

    The make-up gain sits in front of this stage, so it is what drives the
    iron; the pad comes after the transformer and only takes level away. Turn
    both up together and the core works harder at the same output level. */
class OutputStage
{
public:
    static constexpr float maxPadDb = 15.0f;

    /** @param percent  distortion of the output tube at the operating level.
                        Mostly 2nd harmonic, rising with level towards the
                        +26 dBu ceiling. */
    explicit OutputStage (float percent = 0.1f) noexcept : tubeThdPercent (percent) {}

    /** The sound of the units that had this stage before it was refined. */
    void setEarlier (bool shouldBeEarlier) noexcept
    {
        const auto curve = shouldBeEarlier ? tube::Curve::earlierTanh : tube::Curve::triode;
        tube.setCurve (curve);
        tubeDrive = tube::ThdCalibration::get (curve).driveFor (tubeThdPercent);
        iron.setHysteresis ((shouldBeEarlier ? Transformer::earlierOutput : Transformer::output).hysteresisAmount);
    }

    void prepare (double sampleRate) noexcept
    {
        tube.prepare (sampleRate);
        iron.prepare (sampleRate);

        smoothing = 1.0f - std::exp (-1.0f / (0.02f * (float) sampleRate));
        reset();
    }

    void reset() noexcept
    {
        tube.reset();
        iron.reset();
    }

    void setTargets (bool ironPath, float padDb) noexcept
    {
        targetIron = ironPath ? 1.0f : 0.0f;
        targetPad  = std::pow (10.0f, -std::clamp (padDb, 0.0f, maxPadDb) / 20.0f);
    }

    void snapToTargets() noexcept
    {
        ironAmount = targetIron;
        pad = targetPad;
    }

    float process (float x) noexcept
    {
        ironAmount += smoothing * (targetIron - ironAmount);
        pad        += smoothing * (targetPad  - pad);

        if (std::abs (targetIron - ironAmount) < 1.0e-5f) ironAmount = targetIron;
        if (std::abs (targetPad  - pad)        < 1.0e-6f) pad        = targetPad;

        if (ironAmount <= 0.0f)
        {
            // Keep the iron's state moving so switching back is seamless.
            iron.process (x);
            return x;
        }

        const auto coloured = pad * iron.process (tube.process (x, tubeDrive));
        return x + ironAmount * (coloured - x);
    }

private:
    tube::Stage tube;
    Transformer iron { Transformer::output };

    float tubeThdPercent;
    float tubeDrive { tube::ThdCalibration::get().driveFor (tubeThdPercent) };
    float smoothing { 0.001f };
    float targetIron { 1.0f }, ironAmount { 1.0f };
    float targetPad { 1.0f }, pad { 1.0f };
};

} // namespace indiewave::dsp

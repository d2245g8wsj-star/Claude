#pragma once

#include <array>
#include <cmath>
#include <algorithm>

namespace crest
{

/** What TP SAFE does: holds the signal under 1.0 between the samples as well as
    on them, without distorting it into the band it is meant to protect.

    The filter that takes a clipped signal back to the host's rate rings past
    the ceiling. Cutting that ringing off sample by sample is clipping at the
    host's rate, which folds back everything the oversampling was there to
    avoid, and it still leaves the peaks between the samples alone. So this
    works in two steps:

      1. Three times over: find what sticks out at eight times the rate, limit
         that to the audio band, and subtract it. Being band limited, the
         correction cannot fold back.
      2. The few hundredths of a dB left over are taken off by a gain that
         moves smoothly and is ahead of the peak, read at eight times the rate.

    A signal that stays under the ceiling passes through delayed and otherwise
    bit for bit the same.
*/
class PeakGuard
{
    static constexpr int half = 16, taps = 2 * half, rate = 8;

    /** Windowed sinc between two samples, at every eighth of the way. */
    struct Tables
    {
        std::array<std::array<float, taps>, 8> between {};
        std::array<float, 2 * half * rate + 1> band {};

        Tables()
        {
            constexpr auto pi = 3.14159265358979323846;
            const auto bessel = [] (double x) { double sum = 1.0, term = 1.0; for (int k = 1; k < 30; ++k) { term *= x / (2.0 * k); sum += term * term; } return sum; };
            const auto kaiser = [&] (double t, double beta) { return bessel (beta * std::sqrt (std::max (0.0, 1.0 - t * t))) / bessel (beta); };
            const auto sinc   = [] (double t) { return std::abs (t) < 1.0e-9 ? 1.0 : std::sin (pi * t) / (pi * t); };

            for (int phase = 0; phase < 8; ++phase)
            {
                auto sum = 0.0;

                for (int k = 0; k < taps; ++k)
                {
                    const auto t = (double) (k - half + 1) - phase / 8.0;
                    const auto v = sinc (t) * kaiser (t / half, 4.0);
                    between[(size_t) phase][(size_t) k] = (float) v;
                    sum += v;
                }

                for (auto& v : between[(size_t) phase])
                    v = (float) (v / sum);
            }

            auto sum = 0.0;

            for (int k = 0; k < (int) band.size(); ++k)
            {
                const auto t = (double) (k - half * rate) / rate;
                const auto v = sinc (cutoff * t) * kaiser (t / half, 5.0);
                band[(size_t) k] = (float) v;
                sum += v;
            }

            for (auto& v : band)
                v = (float) (v / sum);
        }

        static constexpr double cutoff = 0.92;   // of the host's Nyquist
    };

    static const Tables& tables() { static const Tables t; return t; }

    /** A delay line that can always be read in one piece. */
    template <int size>
    struct Line
    {
        std::array<float, 2 * (size_t) size> data {};
        int position { 0 };

        void push (float x) noexcept
        {
            data[(size_t) position] = data[(size_t) (position + size)] = x;
            position = position + 1 == size ? 0 : position + 1;
        }

        const float* oldest() const noexcept { return data.data() + position; }
        void reset() noexcept { data.fill (0.0f); position = 0; }
    };

    static float dot (const float* a, const float* b, int count) noexcept
    {
        std::array<float, 8> lane {};
        int k = 0;

        for (; k + 8 <= count; k += 8)
            for (int i = 0; i < 8; ++i)
                lane[(size_t) i] += a[k + i] * b[k + i];

        auto sum = 0.0f;
        for (; k < count; ++k) sum += a[k] * b[k];
        for (const auto v : lane) sum += v;
        return sum;
    }

    static float excess (float x) noexcept { return x > 1.0f ? x - 1.0f : x < -1.0f ? x + 1.0f : 0.0f; }

    struct Pass
    {
        static constexpr int span = 2 * half * rate + 1 + rate - 1;

        Line<taps + half> input;
        Line<span> over;
        int quiet { span };          // points since anything stuck out

        static constexpr int latency = 2 * half;

        float process (float x) noexcept
        {
            const auto& t = tables();
            input.push (x);
            const auto* recent = input.oldest() + half;       // the newest `taps`

            for (int phase = 0; phase < rate; ++phase)
            {
                const auto e = excess (phase == 0 ? recent[half - 1]
                                                  : dot (t.between[(size_t) (phase)].data(), recent, taps));
                over.push (e);
                quiet = std::abs (e) > 0.0f ? 0 : std::min (quiet + 1, span);
            }

            // recent[half - 1] is `half` samples old, and the correction for a
            // sample needs `half` more on either side of it.
            const auto y = recent[-1];

            return quiet >= span ? y : y - strength * dot (t.band.data(), over.oldest(), (int) t.band.size());
        }

        void reset() noexcept { input.reset(); over.reset(); quiet = span; }
    };

    // More than the overshoot itself: the band limit takes the top off a narrow
    // correction, so subtracting it once leaves part of the peak standing.
    static constexpr float strength = 2.0f;
    static constexpr int   passes = 3, ahead = 32;

public:
    static constexpr int latency = passes * Pass::latency + half + ahead - 1;

    PeakGuard()
    {
        auto sum = 0.0f;
        for (int k = 0; k < ahead; ++k) sum += window[(size_t) k] = 1.0f - std::cos (6.2831853f * ((float) k + 0.5f) / ahead);
        for (auto& w : window) w /= sum;
        reset();
    }

    void reset() noexcept
    {
        for (auto& channel : chain) for (auto& p : channel) p.reset();
        for (auto& d : delay) d.reset();
        last.fill (0.0f);
        for (int ch = 0; ch < 2; ++ch) { floor[(size_t) ch].fill (1.0f); need[(size_t) ch].fill (1.0f); }
        write = 0;
        idle.fill (3 * ahead);
    }

    /** @param linked  one gain for both channels, so the image stays put */
    void process (float* frame, int channels, bool linked) noexcept
    {
        const auto& t = tables();
        std::array<float, 2> gain { 1.0f, 1.0f };

        for (int ch = 0; ch < channels; ++ch)
        {
            const auto c = (size_t) ch;
            auto x = frame[ch];

            for (auto& p : chain[c])
                x = p.process (x);

            delay[c].push (x);

            // The sample `half` back, and the interval that follows it.
            const auto* recent = delay[c].oldest() + ahead + half - taps;
            auto peak = std::abs (recent[half - 1]);

            for (int phase = 1; phase < 8; ++phase)
                peak = std::max (peak, std::abs (dot (t.between[(size_t) phase].data(), recent, taps)));

            const auto both = std::max (peak, last[c]);
            last[c] = peak;
            gain[c] = both > 1.0f ? 1.0f / both : 1.0f;
        }

        if (linked && channels == 2)
            gain[0] = gain[1] = std::min (gain[0], gain[1]);

        for (int ch = 0; ch < channels; ++ch)
        {
            const auto c = (size_t) ch;
            const auto y = delay[c].oldest()[0];

            idle[c] = gain[c] < 1.0f ? 0 : std::min (idle[c] + 1, 3 * ahead);
            need[c][(size_t) write] = gain[c];

            auto lowest = 1.0f;
            if (idle[c] < ahead)
                for (const auto g : need[c]) lowest = std::min (lowest, g);

            floor[c][(size_t) write] = lowest;

            if (idle[c] >= 2 * ahead) { frame[ch] = y; continue; }

            auto smooth = 0.0f;
            for (int k = 0; k < ahead; ++k)
                smooth += window[(size_t) k] * (1.0f - floor[c][(size_t) ((write + 1 + k) % ahead)]);

            frame[ch] = y * (1.0f - smooth);
        }

        write = (write + 1) % ahead;
    }

private:
    std::array<std::array<Pass, passes>, 2> chain;
    std::array<Line<ahead + half>, 2> delay;
    std::array<float, 2> last {};
    std::array<std::array<float, ahead>, 2> need {}, floor {};
    std::array<float, ahead> window {};
    std::array<int, 2> idle {};
    int write { 0 };
};

} // namespace crest

#pragma once

#include <algorithm>
#include <array>
#include <cmath>

namespace crest
{

/** The peak between the samples, as BS.1770 reads it: the signal at four times
    the rate, through a windowed sinc, and the largest magnitude found there. */
class TruePeak
{
public:
    TruePeak()
    {
        constexpr auto pi = 3.14159265358979323846;

        for (int phase = 1; phase < factor; ++phase)
        {
            auto sum = 0.0;
            std::array<double, taps> row {};

            for (int k = 0; k < taps; ++k)
            {
                const auto t = (double) (k - taps / 2 + 1) - (double) phase / factor;
                const auto window = 0.5 + 0.5 * std::cos (pi * t / (taps / 2 + 0.5));
                row[(size_t) k] = std::sin (pi * t) / (pi * t) * window;
                sum += row[(size_t) k];
            }

            for (int k = 0; k < taps; ++k)
                table[(size_t) (phase - 1)][(size_t) k] = (float) (row[(size_t) k] / sum);
        }
    }

    void reset() noexcept { history.fill (0.0f); position = 0; }

    float process (const float* samples, int count) noexcept
    {
        auto peak = 0.0f;

        for (int n = 0; n < count; ++n)
        {
            // Written twice, so that a window of it is always in one piece.
            history[(size_t) position] = history[(size_t) (position + taps)] = samples[n];
            position = (position + 1) % taps;
            const auto* window = history.data() + position;

            peak = std::max (peak, std::abs (samples[n]));

            for (const auto& row : table)
            {
                auto sum = 0.0f;

                for (int k = 0; k < taps; ++k)
                    sum += row[(size_t) k] * window[k];

                peak = std::max (peak, std::abs (sum));
            }
        }

        return peak;
    }

private:
    static constexpr int factor = 4, taps = 24;

    std::array<std::array<float, taps>, factor - 1> table {};
    std::array<float, 2 * taps> history {};
    int position { 0 };
};

} // namespace crest

#pragma once

// Written by art/layout.py, which also lays out the rendered plate. Do not edit.

#include <array>

namespace crest::layout
{

struct Knob { const char* id; float x, y, radius, sweep; };   // sweep: degrees either side of the top
struct Key  { int row; float x, y, w, h; };                    // row 0 oversampling, 1 word, 2 dither, 3 the switches
struct Mark { float db, position; };
struct Box  { float x, y, w, h; };

inline constexpr int width = 1640, height = 640;

inline constexpr std::array<Knob, 12> knobs {{
    { "input", 176.00f, 408.00f, 50.00f, 135.00f },
    { "mode", 395.00f, 362.00f, 28.00f, 60.00f },
    { "knee", 306.00f, 465.00f, 23.00f, 135.00f },
    { "adapt", 395.00f, 465.00f, 23.00f, 135.00f },
    { "bias", 484.00f, 465.00f, 23.00f, 135.00f },
    { "colour", 1030.00f, 362.00f, 23.00f, 135.00f },
    { "harmonics", 1124.00f, 362.00f, 23.00f, 135.00f },
    { "series", 1225.00f, 362.00f, 23.00f, 135.00f },
    { "sclpf", 1078.00f, 465.00f, 23.00f, 135.00f },
    { "mix", 1176.00f, 465.00f, 23.00f, 135.00f },
    { "ceiling", 1360.00f, 408.00f, 46.00f, 135.00f },
    { "output", 1490.00f, 408.00f, 46.00f, 135.00f }
}};

inline constexpr std::array<Key, 17> keys {{
    { 0, 80.00f, 570.00f, 48.00f, 32.00f },
    { 0, 132.00f, 570.00f, 48.00f, 32.00f },
    { 0, 184.00f, 570.00f, 48.00f, 32.00f },
    { 0, 236.00f, 570.00f, 48.00f, 32.00f },
    { 0, 288.00f, 570.00f, 48.00f, 32.00f },
    { 1, 430.00f, 570.00f, 48.00f, 32.00f },
    { 1, 482.00f, 570.00f, 48.00f, 32.00f },
    { 1, 534.00f, 570.00f, 48.00f, 32.00f },
    { 1, 586.00f, 570.00f, 48.00f, 32.00f },
    { 2, 728.00f, 570.00f, 64.00f, 32.00f },
    { 2, 796.00f, 570.00f, 64.00f, 32.00f },
    { 2, 864.00f, 570.00f, 64.00f, 32.00f },
    { 3, 1028.00f, 570.00f, 98.00f, 32.00f },
    { 3, 1136.50f, 570.00f, 98.00f, 32.00f },
    { 3, 1245.00f, 570.00f, 98.00f, 32.00f },
    { 3, 1353.50f, 570.00f, 98.00f, 32.00f },
    { 3, 1462.00f, 570.00f, 98.00f, 32.00f }
}};

// The meter: where a level sits along the rows, 0 to 1.
inline constexpr std::array<Mark, 9> scale {{ { -60.00f, 0.00f }, { -40.00f, 0.09f }, { -30.00f, 0.17f }, { -20.00f, 0.30f }, { -12.00f, 0.46f }, { -6.00f, 0.64f }, { -3.00f, 0.78f }, { -1.00f, 0.92f }, { 0.00f, 1.00f } }};
inline constexpr int segments = 88;
inline constexpr float meterLeft = 372.00f, meterRight = 1252.00f, clipRange = 12.00f;
inline constexpr std::array<Box, 5> rows {{   // in left, in right, out left, out right, clip
    { 372.00f, 70.00f, 880.00f, 9.00f },
    { 372.00f, 84.00f, 880.00f, 9.00f },
    { 372.00f, 136.00f, 880.00f, 26.00f },
    { 372.00f, 167.00f, 880.00f, 26.00f },
    { 372.00f, 214.00f, 880.00f, 11.00f }
}};

inline constexpr Box meter { 290.00f, 44.00f, 1270.00f, 218.00f }, screen { 548.00f, 290.00f, 416.00f, 242.00f };
inline constexpr Box glass { 558.00f, 301.00f, 396.00f, 221.00f };
inline constexpr Box waveform { 562.00f, 324.00f, 232.00f, 194.00f }, waveformAlone { 562.00f, 324.00f, 388.00f, 194.00f };
inline constexpr Box transfer { 812.00f, 352.00f, 138.00f, 138.00f }, transferAlone { 659.00f, 324.00f, 194.00f, 194.00f };
inline constexpr Box lamp { 162.00f, 224.00f, 28.00f, 28.00f };

} // namespace crest::layout

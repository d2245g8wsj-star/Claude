#pragma once

#include "indiewave/rendered/Layout.h"

/** Written by art/range/emit.py from designs.py; do not edit. */
namespace tide::layout
{

inline const indiewave::rendered::Unit& first()
{
    static const indiewave::rendered::Unit unit {
        1640, 440,
        { 0xffffdfae, 0xffffa63d, 0xffd0a873, 0xffff5a36, false },
        {
            { "a_lo_freq", 364.0f, 126.0f, 24.0f, 100.0f },
            { "a_lo_gain", 364.0f, 300.0f, 38.0f, 135.0f },
            { "a_mid_freq", 504.0f, 126.0f, 24.0f, 100.0f },
            { "a_mid_gain", 504.0f, 300.0f, 38.0f, 135.0f },
            { "a_hi_freq", 644.0f, 126.0f, 24.0f, 100.0f },
            { "a_hi_gain", 644.0f, 300.0f, 38.0f, 135.0f },
            { "a_hpf_freq", 784.0f, 126.0f, 24.0f, 100.0f },
            { "a_level", 784.0f, 300.0f, 38.0f, 135.0f },
            { "b_lo_freq", 1066.0f, 126.0f, 24.0f, 100.0f },
            { "b_lo_gain", 1066.0f, 300.0f, 38.0f, 135.0f },
            { "b_mid_freq", 1206.0f, 126.0f, 24.0f, 100.0f },
            { "b_mid_gain", 1206.0f, 300.0f, 38.0f, 135.0f },
            { "b_hi_freq", 1346.0f, 126.0f, 24.0f, 100.0f },
            { "b_hi_gain", 1346.0f, 300.0f, 38.0f, 135.0f },
            { "b_hpf_freq", 1486.0f, 126.0f, 24.0f, 100.0f },
            { "b_level", 1486.0f, 300.0f, 38.0f, 135.0f },
        },
        {
            { "a_lo_shelf", -1, -1, { 337.0f, 194.0f, 54.0f, 25.0f } },
            { "a_hi_shelf", -1, -1, { 617.0f, 194.0f, 54.0f, 25.0f } },
            { "a_hpf_in", -1, -1, { 738.0f, 194.0f, 44.0f, 25.0f } },
            { "a_hpf_x5", -1, -1, { 788.0f, 194.0f, 44.0f, 25.0f } },
            { "b_lo_shelf", -1, -1, { 1039.0f, 194.0f, 54.0f, 25.0f } },
            { "b_hi_shelf", -1, -1, { 1319.0f, 194.0f, 54.0f, 25.0f } },
            { "b_hpf_in", -1, -1, { 1440.0f, 194.0f, 44.0f, 25.0f } },
            { "b_hpf_x5", -1, -1, { 1490.0f, 194.0f, 44.0f, 25.0f } },
            { "eq_in", -1, -1, { 882.0f, 56.0f, 86.0f, 32.0f } },
            { "mid_side", -1, -1, { 882.0f, 98.0f, 86.0f, 32.0f } },
            { "link", -1, -1, { 882.0f, 140.0f, 86.0f, 32.0f } },
            { "bypass", -1, -1, { 882.0f, 354.0f, 86.0f, 32.0f } },
            { "cue", 0, 1, { 882.0f, 256.0f, 86.0f, 32.0f } },
            { "cue", 2, 1, { 882.0f, 298.0f, 86.0f, 32.0f } },
        },
        {},
        {
            { "!power", 176.0f, 226.0f, 7.4f },
        },
        {},
        {},
        {},
        {}
    };
    return unit;
}

} // namespace tide::layout

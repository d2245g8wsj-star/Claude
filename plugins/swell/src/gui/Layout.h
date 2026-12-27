#pragma once

#include "indiewave/rendered/Layout.h"

/** Written by art/range/emit.py from designs.py; do not edit. */
namespace swell::layout
{

inline const indiewave::rendered::Unit& first()
{
    static const indiewave::rendered::Unit unit {
        1640, 340,
        { 0xffe6f2ff, 0xff8cc6ff, 0xff7f9fc4, 0xffff5a36, true },
        {
            { "a_input", 346.0f, 150.0f, 30.0f, 135.0f },
            { "a_lo_gain", 490.0f, 158.0f, 42.0f, 135.0f },
            { "a_lo_freq", 591.0f, 148.0f, 26.0f, 135.0f },
            { "a_mid_gain", 746.0f, 158.0f, 42.0f, 135.0f },
            { "a_mid_freq", 847.0f, 148.0f, 26.0f, 135.0f },
            { "a_hi_gain", 1002.0f, 158.0f, 42.0f, 135.0f },
            { "a_hi_freq", 1103.0f, 148.0f, 26.0f, 135.0f },
            { "a_output", 1226.0f, 150.0f, 30.0f, 135.0f },
        },
        {
            { "mode", 1, -1, { 1290.0f, 226.0f, 86.0f, 28.0f } },
            { "mode", 0, -1, { 1382.0f, 226.0f, 86.0f, 28.0f } },
            { "mode", 2, -1, { 1474.0f, 226.0f, 86.0f, 28.0f } },
            { "a_lo_in", -1, -1, { 561.0f, 246.0f, 60.0f, 28.0f } },
            { "a_mid_in", -1, -1, { 817.0f, 246.0f, 60.0f, 28.0f } },
            { "a_hi_in", -1, -1, { 1073.0f, 246.0f, 60.0f, 28.0f } },
            { "a_in", -1, -1, { 1290.0f, 262.0f, 132.0f, 28.0f } },
            { "bypass", -1, -1, { 1428.0f, 262.0f, 132.0f, 28.0f } },
        },
        {},
        {
            { "!power", 176.0f, 222.0f, 7.4f },
        },
        {
            { "a_lo", { 540.0f, 61.0f, 93.0f, 10.0f }, 12, false, false },
            { "a_mid", { 796.0f, 61.0f, 93.0f, 10.0f }, 12, false, false },
            { "a_hi", { 1052.0f, 61.0f, 93.0f, 10.0f }, 12, false, false },
            { "out1", { 1324.0f, 62.0f, 220.0f, 20.0f }, 34, false, false },
            { "out2", { 1324.0f, 90.0f, 220.0f, 20.0f }, 34, false, false },
        },
        {
            { "name1", 1308.0f, 72.0f, 11.0f, 'c', 0xffe6f2ff },
            { "name2", 1308.0f, 100.0f, 11.0f, 'c', 0xffe6f2ff },
            { "peak", 1544.0f, 168.0f, 27.0f, 'r', 0xffe6f2ff },
        },
        {},
        {}
    };
    return unit;
}

inline const indiewave::rendered::Unit& second()
{
    static const indiewave::rendered::Unit unit {
        1640, 300,
        { 0xffe6f2ff, 0xff8cc6ff, 0xff7f9fc4, 0xffff5a36, true },
        {
            { "b_input", 346.0f, 136.0f, 30.0f, 135.0f },
            { "b_lo_gain", 490.0f, 144.0f, 42.0f, 135.0f },
            { "b_lo_freq", 591.0f, 134.0f, 26.0f, 135.0f },
            { "b_mid_gain", 746.0f, 144.0f, 42.0f, 135.0f },
            { "b_mid_freq", 847.0f, 134.0f, 26.0f, 135.0f },
            { "b_hi_gain", 1002.0f, 144.0f, 42.0f, 135.0f },
            { "b_hi_freq", 1103.0f, 134.0f, 26.0f, 135.0f },
            { "b_output", 1226.0f, 136.0f, 30.0f, 135.0f },
        },
        {
            { "!which", 1, -1, { 96.0f, 104.0f, 160.0f, 40.0f } },
            { "!which", 2, -1, { 96.0f, 156.0f, 160.0f, 40.0f } },
            { "b_lo_in", -1, -1, { 561.0f, 232.0f, 60.0f, 28.0f } },
            { "b_mid_in", -1, -1, { 817.0f, 232.0f, 60.0f, 28.0f } },
            { "b_hi_in", -1, -1, { 1073.0f, 232.0f, 60.0f, 28.0f } },
            { "b_in", -1, -1, { 1290.0f, 248.0f, 132.0f, 28.0f } },
        },
        {},
        {},
        {
            { "b_lo", { 540.0f, 47.0f, 93.0f, 10.0f }, 12, false, false },
            { "b_mid", { 796.0f, 47.0f, 93.0f, 10.0f }, 12, false, false },
            { "b_hi", { 1052.0f, 47.0f, 93.0f, 10.0f }, 12, false, false },
        },
        {},
        {},
        {}
    };
    return unit;
}

} // namespace swell::layout

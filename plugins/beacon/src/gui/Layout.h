#pragma once

#include "indiewave/rendered/Layout.h"

/** Written by art/range/emit.py from designs.py; do not edit. */
namespace beacon::layout
{

inline const indiewave::rendered::Unit& first()
{
    static const indiewave::rendered::Unit unit {
        1640, 640,
        { 0xffffdfae, 0xffffa63d, 0xffd0a873, 0xffff5a36, false },
        {
            { "input", 338.0f, 160.0f, 46.0f, 135.0f },
            { "threshold", 482.0f, 160.0f, 46.0f, 135.0f },
            { "mix", 1176.0f, 160.0f, 46.0f, 135.0f },
            { "attack", 177.5f, 432.0f, 30.0f, 135.0f },
            { "release", 372.5f, 432.0f, 30.0f, 135.0f },
            { "thd", 569.0f, 432.0f, 30.0f, 135.0f },
            { "tube", 731.0f, 432.0f, 30.0f, 135.0f },
            { "output", 911.0f, 432.0f, 30.0f, 135.0f },
            { "iron_pad", 1073.0f, 432.0f, 30.0f, 135.0f },
            { "sc_hpf", 1269.0f, 432.0f, 30.0f, 135.0f },
            { "sc_bell", 1463.0f, 432.0f, 30.0f, 135.0f },
        },
        {
            { "mode", 1, -1, { 1290.0f, 72.0f, 63.0f, 32.0f } },
            { "mode", 0, -1, { 1359.0f, 72.0f, 63.0f, 32.0f } },
            { "mode", 2, -1, { 1428.0f, 72.0f, 63.0f, 32.0f } },
            { "!open", -1, -1, { 1497.0f, 72.0f, 63.0f, 32.0f } },
            { "iron", -1, -1, { 1290.0f, 144.0f, 132.0f, 38.0f } },
            { "bypass", -1, -1, { 1428.0f, 144.0f, 132.0f, 38.0f } },
            { "limit", -1, -1, { 135.0f, 530.0f, 88.0f, 30.0f } },
            { "feed_forward", -1, -1, { 231.0f, 530.0f, 88.0f, 30.0f } },
            { "dynamic_link", -1, -1, { 327.0f, 530.0f, 88.0f, 30.0f } },
            { "tube_in", -1, -1, { 606.0f, 530.0f, 88.0f, 30.0f } },
            { "iron_link", -1, -1, { 948.0f, 530.0f, 88.0f, 30.0f } },
            { "sc_hpf_in", -1, -1, { 1226.0f, 530.0f, 88.0f, 30.0f } },
            { "sc_bell_in", -1, -1, { 1322.0f, 530.0f, 88.0f, 30.0f } },
            { "sc_listen", -1, -1, { 1418.0f, 530.0f, 88.0f, 30.0f } },
        },
        {},
        {
            { "!power", 176.0f, 226.0f, 7.4f },
            { "!heat", 794.0f, 364.0f, 4.2f },
        },
        {
            { "in", { 580.0f, 60.0f, 18.0f, 212.0f }, 26, true, false },
            { "out", { 1054.0f, 60.0f, 18.0f, 212.0f }, 26, true, false },
        },
        {
            { "reduction", 1544.0f, 278.0f, 48.0f, 'r', 0xffffa63d },
            { "max", 1306.0f, 290.0f, 10.0f, 'l', 0xffd0a873 },
        },
        {
            { "gr", 826.0f, 326.56f, 57.12f, 212.68f, 46.0f, { 628.0f, 60.0f, 396.0f, 238.0f }, 298.0f, 59.5f,
              { { 0.0f, 20.0f }, { 0.22f, 10.0f }, { 0.48f, 6.0f }, { 0.7f, 3.0f }, { 0.86f, 1.0f }, { 1.0f, 0.0f } } },
        },
        {}
    };
    return unit;
}

inline const indiewave::rendered::Unit& second()
{
    static const indiewave::rendered::Unit unit {
        1640, 294,
        { 0xffffdfae, 0xffffa63d, 0xffd0a873, 0xffff5a36, false },
        {
            { "side_input", 461.33f, 114.0f, 30.0f, 135.0f },
            { "side_threshold", 568.0f, 114.0f, 30.0f, 135.0f },
            { "side_mix", 674.67f, 114.0f, 30.0f, 135.0f },
            { "side_attack", 805.5f, 114.0f, 30.0f, 135.0f },
            { "side_release", 928.5f, 114.0f, 30.0f, 135.0f },
            { "side_thd", 1056.67f, 114.0f, 30.0f, 135.0f },
            { "side_tube", 1158.0f, 114.0f, 30.0f, 135.0f },
            { "side_output", 1259.33f, 114.0f, 30.0f, 135.0f },
            { "side_sc_hpf", 1384.5f, 114.0f, 30.0f, 135.0f },
            { "side_sc_bell", 1501.5f, 114.0f, 30.0f, 135.0f },
        },
        {
            { "!which", 1, -1, { 80.0f, 214.0f, 151.0f, 36.0f } },
            { "!which", 2, -1, { 239.0f, 214.0f, 151.0f, 36.0f } },
            { "side_limit", -1, -1, { 757.0f, 212.0f, 68.0f, 30.0f } },
            { "side_feed_forward", -1, -1, { 833.0f, 212.0f, 68.0f, 30.0f } },
            { "side_dynamic_link", -1, -1, { 909.0f, 212.0f, 68.0f, 30.0f } },
            { "side_tube_in", -1, -1, { 1114.0f, 212.0f, 88.0f, 30.0f } },
            { "side_sc_hpf_in", -1, -1, { 1339.0f, 212.0f, 64.0f, 30.0f } },
            { "side_sc_bell_in", -1, -1, { 1411.0f, 212.0f, 64.0f, 30.0f } },
            { "side_sc_listen", -1, -1, { 1483.0f, 212.0f, 64.0f, 30.0f } },
        },
        {},
        {
            { "!heat", 1292.0f, 46.0f, 4.2f },
        },
        {
            { "in2", { 134.0f, 46.0f, 240.0f, 14.0f }, 39, false, false },
            { "gr2", { 134.0f, 80.0f, 240.0f, 20.0f }, 40, false, false },
            { "out2", { 134.0f, 120.0f, 240.0f, 14.0f }, 39, false, false },
        },
        {
            { "reduction2", 374.0f, 169.0f, 20.0f, 'r', 0xffffa63d },
        },
        {},
        {}
    };
    return unit;
}

} // namespace beacon::layout

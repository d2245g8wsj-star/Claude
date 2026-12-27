#pragma once

#include "indiewave/rendered/Layout.h"

/** Written by art/range/emit.py from designs.py; do not edit. */
namespace anchor::layout
{

inline const indiewave::rendered::Unit& first()
{
    static const indiewave::rendered::Unit unit {
        1640, 640,
        { 0xffeaf4ff, 0xffa9d4ff, 0xff87a3ba, 0xffff5a36, false },
        {
            { "threshold", 338.0f, 160.0f, 46.0f, 135.0f },
            { "ratio", 482.0f, 160.0f, 46.0f, 60.0f },
            { "mix", 1176.0f, 160.0f, 46.0f, 135.0f },
            { "attack", 177.5f, 432.0f, 30.0f, 135.0f },
            { "release", 372.5f, 432.0f, 30.0f, 135.0f },
            { "thd", 594.0f, 432.0f, 30.0f, 135.0f },
            { "make_up", 827.0f, 432.0f, 30.0f, 135.0f },
            { "make_up_iron", 827.0f, 432.0f, 30.0f, 135.0f },
            { "iron_pad", 1045.0f, 432.0f, 30.0f, 135.0f },
            { "sc_filter", 1366.0f, 432.0f, 30.0f, 135.0f },
        },
        {
            { "mode", 1, -1, { 1290.0f, 72.0f, 63.0f, 32.0f } },
            { "mode", 0, -1, { 1359.0f, 72.0f, 63.0f, 32.0f } },
            { "mode", 2, -1, { 1428.0f, 72.0f, 63.0f, 32.0f } },
            { "!open", -1, -1, { 1497.0f, 72.0f, 63.0f, 32.0f } },
            { "iron", -1, -1, { 1290.0f, 144.0f, 132.0f, 38.0f } },
            { "bypass", -1, -1, { 1428.0f, 144.0f, 132.0f, 38.0f } },
            { "feedback", -1, -1, { 227.0f, 530.0f, 96.0f, 30.0f } },
            { "iron_link", -1, -1, { 844.0f, 530.0f, 88.0f, 30.0f } },
            { "mute", -1, -1, { 940.0f, 530.0f, 88.0f, 30.0f } },
            { "sc_listen", -1, -1, { 1266.0f, 530.0f, 96.0f, 30.0f } },
            { "sc_external", -1, -1, { 1370.0f, 530.0f, 96.0f, 30.0f } },
        },
        {},
        {
            { "!power", 176.0f, 226.0f, 7.4f },
            { "!heat", 682.0f, 364.0f, 4.2f },
        },
        {
            { "in", { 580.0f, 60.0f, 18.0f, 212.0f }, 26, true, false },
            { "out", { 1054.0f, 60.0f, 18.0f, 212.0f }, 26, true, false },
        },
        {
            { "reduction", 1544.0f, 278.0f, 48.0f, 'r', 0xffa9d4ff },
            { "max", 1306.0f, 290.0f, 10.0f, 'l', 0xff87a3ba },
        },
        {
            { "gr", 826.0f, 326.56f, 57.12f, 212.68f, 46.0f, { 628.0f, 60.0f, 396.0f, 238.0f }, 298.0f, 59.5f,
              { { 0.0f, 20.0f }, { 0.25f, 16.0f }, { 0.46f, 12.0f }, { 0.66f, 8.0f }, { 0.84f, 4.0f }, { 1.0f, 0.0f } } },
        },
        {}
    };
    return unit;
}

inline const indiewave::rendered::Unit& second()
{
    static const indiewave::rendered::Unit unit {
        1640, 294,
        { 0xffeaf4ff, 0xffa9d4ff, 0xff87a3ba, 0xffff5a36, false },
        {
            { "side_threshold", 465.0f, 114.0f, 30.0f, 135.0f },
            { "side_ratio", 579.0f, 114.0f, 30.0f, 60.0f },
            { "side_mix", 693.0f, 114.0f, 30.0f, 135.0f },
            { "side_attack", 837.0f, 114.0f, 30.0f, 135.0f },
            { "side_release", 979.0f, 114.0f, 30.0f, 135.0f },
            { "side_thd", 1132.0f, 114.0f, 30.0f, 135.0f },
            { "side_make_up", 1264.0f, 114.0f, 30.0f, 135.0f },
            { "side_make_up_iron", 1264.0f, 114.0f, 30.0f, 135.0f },
            { "side_sc_filter", 1453.0f, 114.0f, 30.0f, 135.0f },
        },
        {
            { "!which", 1, -1, { 80.0f, 214.0f, 151.0f, 36.0f } },
            { "!which", 2, -1, { 239.0f, 214.0f, 151.0f, 36.0f } },
            { "side_feedback", -1, -1, { 860.0f, 212.0f, 96.0f, 30.0f } },
            { "side_mute", -1, -1, { 1154.0f, 212.0f, 88.0f, 30.0f } },
            { "side_sc_listen", -1, -1, { 1405.0f, 212.0f, 96.0f, 30.0f } },
        },
        {},
        {
            { "!heat", 1312.0f, 46.0f, 4.2f },
        },
        {
            { "in2", { 134.0f, 46.0f, 240.0f, 14.0f }, 39, false, false },
            { "gr2", { 134.0f, 80.0f, 240.0f, 20.0f }, 40, false, false },
            { "out2", { 134.0f, 120.0f, 240.0f, 14.0f }, 39, false, false },
        },
        {
            { "reduction2", 374.0f, 169.0f, 20.0f, 'r', 0xffa9d4ff },
        },
        {},
        {}
    };
    return unit;
}

} // namespace anchor::layout

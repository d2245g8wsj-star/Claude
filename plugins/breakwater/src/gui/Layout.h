#pragma once

#include "indiewave/rendered/Layout.h"

/** Written by art/range/emit.py from designs.py; do not edit. */
namespace breakwater::layout
{

inline const indiewave::rendered::Unit& first()
{
    static const indiewave::rendered::Unit unit {
        1640, 780,
        { 0xffd4f3ec, 0xff46d6bd, 0xff6fa79f, 0xffff6a3c, false },
        {
            { "gain", 205.0f, 590.0f, 46.0f, 135.0f },
            { "ceiling", 405.0f, 590.0f, 46.0f, 135.0f },
            { "transients", 660.0f, 588.0f, 34.0f, 135.0f },
            { "low_punch", 820.0f, 588.0f, 34.0f, 135.0f },
            { "detail", 980.0f, 588.0f, 34.0f, 135.0f },
            { "target", 1335.0f, 598.0f, 40.0f, 125.0f },
        },
        {
            { "engine", 0, -1, { 80.0f, 444.0f, 94.0f, 32.0f } },
            { "engine", 1, -1, { 178.0f, 444.0f, 94.0f, 32.0f } },
            { "style", 0, -1, { 290.0f, 444.0f, 155.25f, 32.0f } },
            { "style", 1, -1, { 449.25f, 444.0f, 155.25f, 32.0f } },
            { "style", 2, -1, { 608.5f, 444.0f, 155.25f, 32.0f } },
            { "style", 3, -1, { 767.75f, 444.0f, 155.25f, 32.0f } },
            { "style", 4, -1, { 927.0f, 444.0f, 155.25f, 32.0f } },
            { "style", 5, -1, { 1086.25f, 444.0f, 155.25f, 32.0f } },
            { "style", 6, -1, { 1245.5f, 444.0f, 155.25f, 32.0f } },
            { "style", 7, -1, { 1404.75f, 444.0f, 155.25f, 32.0f } },
            { "true_peak", -1, -1, { 80.0f, 716.0f, 150.0f, 32.0f } },
            { "match", -1, -1, { 238.0f, 716.0f, 150.0f, 32.0f } },
            { "delta", -1, -1, { 396.0f, 716.0f, 150.0f, 32.0f } },
            { "!open", -1, -1, { 1260.0f, 716.0f, 146.0f, 32.0f } },
            { "bypass", -1, -1, { 1414.0f, 716.0f, 146.0f, 32.0f } },
        },
        {},
        {
            { "!power", 176.0f, 226.0f, 7.4f },
        },
        {
            { "inL", { 1182.0f, 84.0f, 13.0f, 276.0f }, 46, true, false },
            { "inR", { 1198.0f, 84.0f, 13.0f, 276.0f }, 46, true, false },
            { "reduction", { 1237.0f, 84.0f, 18.0f, 276.0f }, 46, true, true },
            { "outL", { 1275.0f, 84.0f, 13.0f, 276.0f }, 46, true, false },
            { "outR", { 1291.0f, 84.0f, 13.0f, 276.0f }, 46, true, false },
        },
        {
            { "caption", 334.0f, 64.0f, 9.0f, 'l', 0xffd4f3ec },
            { "reduction now", 1128.0f, 64.0f, 9.0f, 'r', 0xffff6a3c },
            { "in max", 1196.0f, 68.0f, 11.0f, 'c', 0xffd4f3ec },
            { "reduction max", 1246.0f, 68.0f, 11.0f, 'c', 0xffff6a3c },
            { "out max", 1289.0f, 68.0f, 11.0f, 'c', 0xffd4f3ec },
            { "INTEGRATED", 1544.0f, 102.0f, 44.0f, 'r', 0xffd4f3ec },
            { "SHORT TERM", 1510.0f, 160.0f, 18.0f, 'r', 0xff46d6bd },
            { "MOMENTARY", 1510.0f, 189.4f, 18.0f, 'r', 0xff46d6bd },
            { "RANGE", 1510.0f, 218.8f, 18.0f, 'r', 0xff46d6bd },
            { "TRUE PEAK", 1510.0f, 248.2f, 18.0f, 'r', 0xffd4f3ec },
            { "REDUCTION", 1510.0f, 277.6f, 18.0f, 'r', 0xffff6a3c },
            { "TO TARGET", 1510.0f, 307.0f, 18.0f, 'r', 0xffff6a3c },
            { "VU", 1510.0f, 336.4f, 18.0f, 'r', 0xffd4f3ec },
            { "MATCH", 1510.0f, 365.8f, 18.0f, 'r', 0xffd4f3ec },
        },
        {},
        {
            { "scope", { 334.0f, 84.0f, 794.0f, 298.0f } },
            { "loudness", { 1330.0f, 50.0f, 222.0f, 350.0f } },
        }
    };
    return unit;
}

inline const indiewave::rendered::Unit& second()
{
    static const indiewave::rendered::Unit unit {
        1640, 432,
        { 0xffd4f3ec, 0xff46d6bd, 0xff6fa79f, 0xffff6a3c, false },
        {
            { "lookahead", 150.0f, 112.0f, 30.0f, 135.0f },
            { "attack", 280.0f, 112.0f, 30.0f, 135.0f },
            { "release", 410.0f, 112.0f, 30.0f, 135.0f },
            { "link_transients", 670.0f, 112.0f, 30.0f, 135.0f },
            { "link_release", 800.0f, 112.0f, 30.0f, 135.0f },
            { "window", 540.0f, 112.0f, 30.0f, 125.0f },
            { "balance", 1105.0f, 112.0f, 30.0f, 135.0f },
            { "clip", 1245.0f, 112.0f, 30.0f, 135.0f },
            { "comp_threshold", 290.0f, 312.0f, 30.0f, 135.0f },
            { "comp_ratio", 407.0f, 312.0f, 30.0f, 135.0f },
            { "comp_attack", 524.0f, 312.0f, 30.0f, 135.0f },
            { "comp_release", 641.0f, 312.0f, 30.0f, 135.0f },
            { "comp_highpass", 758.0f, 312.0f, 30.0f, 135.0f },
        },
        {
            { "adaptive_link", -1, -1, { 880.0f, 96.0f, 112.0f, 32.0f } },
            { "dc_filter", -1, -1, { 1340.0f, 76.0f, 196.0f, 32.0f } },
            { "sidechain", -1, -1, { 1340.0f, 118.0f, 196.0f, 32.0f } },
            { "comp_on", -1, -1, { 100.0f, 272.0f, 118.0f, 32.0f } },
            { "comp_mode", 0, -1, { 100.0f, 346.0f, 56.0f, 32.0f } },
            { "comp_mode", 1, -1, { 162.0f, 346.0f, 56.0f, 32.0f } },
            { "oversampling", 0, -1, { 1048.0f, 282.0f, 77.0f, 30.0f } },
            { "oversampling", 1, -1, { 1131.0f, 282.0f, 77.0f, 30.0f } },
            { "oversampling", 2, -1, { 1214.0f, 282.0f, 77.0f, 30.0f } },
            { "oversampling", 3, -1, { 1297.0f, 282.0f, 77.0f, 30.0f } },
            { "oversampling", 4, -1, { 1380.0f, 282.0f, 77.0f, 30.0f } },
            { "oversampling", 5, -1, { 1463.0f, 282.0f, 77.0f, 30.0f } },
            { "word_length", 0, -1, { 1048.0f, 358.0f, 58.0f, 30.0f } },
            { "word_length", 1, -1, { 1111.0f, 358.0f, 58.0f, 30.0f } },
            { "word_length", 2, -1, { 1174.0f, 358.0f, 58.0f, 30.0f } },
            { "word_length", 3, -1, { 1237.0f, 358.0f, 58.0f, 30.0f } },
            { "dither", 0, -1, { 1321.0f, 358.0f, 69.6f, 30.0f } },
            { "dither", 1, -1, { 1395.6f, 358.0f, 69.6f, 30.0f } },
            { "dither", 2, -1, { 1470.2f, 358.0f, 69.6f, 30.0f } },
        },
        {},
        {},
        {
            { "comp", { 836.0f, 360.0f, 144.0f, 12.0f }, 24, false, false },
        },
        {
            { "comp reduction", 980.0f, 324.0f, 34.0f, 'r', 0xffff6a3c },
        },
        {},
        {}
    };
    return unit;
}

} // namespace breakwater::layout

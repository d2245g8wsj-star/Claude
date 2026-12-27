#pragma once

#include "indiewave/rendered/Layout.h"

/** Written by art/range/emit.py from designs.py; do not edit. */
namespace lantern::layout
{

inline const indiewave::rendered::Unit& first()
{
    static const indiewave::rendered::Unit unit {
        1640, 800,
        { 0xffffdfae, 0xffffa63d, 0xffd0a873, 0xffff5a36, false },
        {
            { "lf_gain", 180.0f, 396.0f, 42.0f, 135.0f },
            { "lf_freq", 342.0f, 368.0f, 30.0f, 140.0f },
            { "lf_q", 342.0f, 476.0f, 21.0f, 135.0f },
            { "lmf_gain", 553.4f, 396.0f, 42.0f, 135.0f },
            { "lmf_freq", 715.4f, 368.0f, 30.0f, 140.0f },
            { "lmf_q", 715.4f, 476.0f, 21.0f, 135.0f },
            { "hmf_gain", 926.8f, 396.0f, 42.0f, 135.0f },
            { "hmf_freq", 1088.8f, 368.0f, 30.0f, 140.0f },
            { "hmf_q", 1088.8f, 476.0f, 21.0f, 135.0f },
            { "hf_gain", 1300.2f, 396.0f, 42.0f, 135.0f },
            { "hf_freq", 1462.2f, 368.0f, 30.0f, 140.0f },
            { "hf_q", 1462.2f, 476.0f, 21.0f, 135.0f },
            { "hpf", 178.0f, 640.0f, 30.0f, 135.0f },
            { "lpf", 438.0f, 640.0f, 30.0f, 135.0f },
            { "thd", 758.0f, 640.0f, 30.0f, 135.0f },
            { "output", 1096.0f, 640.0f, 30.0f, 135.0f },
            { "output_iron", 1096.0f, 640.0f, 30.0f, 135.0f },
            { "iron_pad", 1396.0f, 640.0f, 30.0f, 135.0f },
        },
        {
            { "mode", 1, -1, { 1290.0f, 72.0f, 63.0f, 32.0f } },
            { "mode", 0, -1, { 1359.0f, 72.0f, 63.0f, 32.0f } },
            { "mode", 2, -1, { 1428.0f, 72.0f, 63.0f, 32.0f } },
            { "!open", -1, -1, { 1497.0f, 72.0f, 63.0f, 32.0f } },
            { "iron", -1, -1, { 1290.0f, 134.0f, 132.0f, 38.0f } },
            { "bypass", -1, -1, { 1428.0f, 134.0f, 132.0f, 38.0f } },
            { "range", -1, -1, { 1290.0f, 216.0f, 86.0f, 32.0f } },
            { "q_mode", -1, -1, { 1382.0f, 216.0f, 86.0f, 32.0f } },
            { "mute", -1, -1, { 1474.0f, 216.0f, 86.0f, 32.0f } },
            { "lf_in", -1, -1, { 96.0f, 494.0f, 54.0f, 30.0f } },
            { "lf_shelf", -1, -1, { 155.0f, 494.0f, 54.0f, 30.0f } },
            { "listen", 1, 0, { 214.0f, 494.0f, 54.0f, 30.0f } },
            { "lmf_in", -1, -1, { 469.4f, 494.0f, 54.0f, 30.0f } },
            { "lmf_shelf", -1, -1, { 528.4f, 494.0f, 54.0f, 30.0f } },
            { "listen", 2, 0, { 587.4f, 494.0f, 54.0f, 30.0f } },
            { "hmf_in", -1, -1, { 842.8f, 494.0f, 54.0f, 30.0f } },
            { "hmf_shelf", -1, -1, { 901.8f, 494.0f, 54.0f, 30.0f } },
            { "listen", 3, 0, { 960.8f, 494.0f, 54.0f, 30.0f } },
            { "hf_in", -1, -1, { 1216.2f, 494.0f, 54.0f, 30.0f } },
            { "hf_shelf", -1, -1, { 1275.2f, 494.0f, 54.0f, 30.0f } },
            { "listen", 4, 0, { 1334.2f, 494.0f, 54.0f, 30.0f } },
            { "hpf_in", -1, -1, { 256.0f, 608.0f, 58.0f, 28.0f } },
            { "hpf_24", -1, -1, { 256.0f, 644.0f, 58.0f, 28.0f } },
            { "lpf_in", -1, -1, { 516.0f, 608.0f, 58.0f, 28.0f } },
            { "lpf_24", -1, -1, { 516.0f, 644.0f, 58.0f, 28.0f } },
            { "iron_link", -1, -1, { 1208.0f, 626.0f, 76.0f, 28.0f } },
        },
        {},
        {
            { "!power", 176.0f, 226.0f, 7.4f },
            { "!heat", 860.0f, 576.0f, 4.2f },
        },
        {
            { "out", { 1204.0f, 62.0f, 18.0f, 174.0f }, 26, true, false },
        },
        {},
        {},
        {
            { "curve", { 330.0f, 62.0f, 846.0f, 174.0f } },
        }
    };
    return unit;
}

inline const indiewave::rendered::Unit& second()
{
    static const indiewave::rendered::Unit unit {
        1640, 300,
        { 0xffffdfae, 0xffffa63d, 0xffd0a873, 0xffff5a36, false },
        {
            { "side_lf_gain", 154.0f, 126.0f, 36.0f, 135.0f },
            { "side_lf_freq", 272.0f, 96.0f, 25.0f, 140.0f },
            { "side_lf_q", 288.0f, 208.0f, 18.0f, 135.0f },
            { "side_lmf_gain", 426.0f, 126.0f, 36.0f, 135.0f },
            { "side_lmf_freq", 544.0f, 96.0f, 25.0f, 140.0f },
            { "side_lmf_q", 560.0f, 208.0f, 18.0f, 135.0f },
            { "side_hmf_gain", 698.0f, 126.0f, 36.0f, 135.0f },
            { "side_hmf_freq", 816.0f, 96.0f, 25.0f, 140.0f },
            { "side_hmf_q", 832.0f, 208.0f, 18.0f, 135.0f },
            { "side_hf_gain", 970.0f, 126.0f, 36.0f, 135.0f },
            { "side_hf_freq", 1088.0f, 96.0f, 25.0f, 140.0f },
            { "side_hf_q", 1104.0f, 208.0f, 18.0f, 135.0f },
            { "side_hpf", 1217.0f, 78.0f, 24.0f, 135.0f },
            { "side_lpf", 1315.0f, 78.0f, 24.0f, 135.0f },
            { "side_thd", 1413.0f, 78.0f, 24.0f, 135.0f },
            { "side_output", 1511.0f, 78.0f, 24.0f, 135.0f },
            { "side_output_iron", 1511.0f, 78.0f, 24.0f, 135.0f },
        },
        {
            { "side_lf_in", -1, -1, { 94.0f, 226.0f, 46.0f, 28.0f } },
            { "side_lf_shelf", -1, -1, { 145.0f, 226.0f, 46.0f, 28.0f } },
            { "side_listen", 1, 0, { 196.0f, 226.0f, 46.0f, 28.0f } },
            { "side_lmf_in", -1, -1, { 366.0f, 226.0f, 46.0f, 28.0f } },
            { "side_lmf_shelf", -1, -1, { 417.0f, 226.0f, 46.0f, 28.0f } },
            { "side_listen", 2, 0, { 468.0f, 226.0f, 46.0f, 28.0f } },
            { "side_hmf_in", -1, -1, { 638.0f, 226.0f, 46.0f, 28.0f } },
            { "side_hmf_shelf", -1, -1, { 689.0f, 226.0f, 46.0f, 28.0f } },
            { "side_listen", 3, 0, { 740.0f, 226.0f, 46.0f, 28.0f } },
            { "side_hf_in", -1, -1, { 910.0f, 226.0f, 46.0f, 28.0f } },
            { "side_hf_shelf", -1, -1, { 961.0f, 226.0f, 46.0f, 28.0f } },
            { "side_listen", 4, 0, { 1012.0f, 226.0f, 46.0f, 28.0f } },
            { "side_hpf_in", -1, -1, { 1175.0f, 158.0f, 40.0f, 28.0f } },
            { "side_hpf_24", -1, -1, { 1219.0f, 158.0f, 40.0f, 28.0f } },
            { "side_lpf_in", -1, -1, { 1273.0f, 158.0f, 40.0f, 28.0f } },
            { "side_lpf_24", -1, -1, { 1317.0f, 158.0f, 40.0f, 28.0f } },
            { "side_range", -1, -1, { 1182.0f, 214.0f, 58.0f, 36.0f } },
            { "side_q_mode", -1, -1, { 1245.0f, 214.0f, 58.0f, 36.0f } },
            { "side_mute", -1, -1, { 1308.0f, 214.0f, 58.0f, 36.0f } },
            { "!which", 1, -1, { 1386.0f, 214.0f, 78.0f, 36.0f } },
            { "!which", 2, -1, { 1469.0f, 214.0f, 78.0f, 36.0f } },
        },
        {},
        {
            { "!heat2", 1447.0f, 46.0f, 4.2f },
        },
        {
            { "out2", { 1398.0f, 158.0f, 138.0f, 12.0f }, 26, false, false },
        },
        {},
        {},
        {}
    };
    return unit;
}

} // namespace lantern::layout

#pragma once

#include "indiewave/rendered/Layout.h"

/** Written by art/range/emit.py from designs.py; do not edit. */
namespace lacquer::layout
{

inline const indiewave::rendered::Unit& first()
{
    static const indiewave::rendered::Unit unit {
        1640, 540,
        { 0xffffdfae, 0xffffa63d, 0xffd0a873, 0xffff5a36, false },
        {
            { "c1_lb_freq", 346.0f, 148.0f, 29.0f, 135.0f },
            { "c1_lb_amount", 346.0f, 312.0f, 45.0f, 135.0f },
            { "c1_lc_freq", 502.0f, 148.0f, 29.0f, 135.0f },
            { "c1_lc_amount", 502.0f, 312.0f, 45.0f, 135.0f },
            { "c1_mb_freq", 658.0f, 148.0f, 29.0f, 135.0f },
            { "c1_mb_amount", 658.0f, 312.0f, 45.0f, 135.0f },
            { "c1_mc_freq", 814.0f, 148.0f, 29.0f, 135.0f },
            { "c1_mc_amount", 814.0f, 312.0f, 45.0f, 135.0f },
            { "c1_tb_freq", 970.0f, 148.0f, 29.0f, 135.0f },
            { "c1_tb_amount", 970.0f, 312.0f, 45.0f, 135.0f },
            { "c1_tc_freq", 1230.0f, 148.0f, 29.0f, 135.0f },
            { "c1_tc_amount", 1230.0f, 312.0f, 45.0f, 135.0f },
            { "c1_tb_q", 1100.0f, 232.0f, 21.0f, 135.0f },
            { "output", 1432.0f, 352.0f, 30.0f, 135.0f },
        },
        {
            { "!mode", 0, -1, { 284.0f, 456.0f, 96.0f, 32.0f } },
            { "!mode", 1, -1, { 386.0f, 456.0f, 96.0f, 32.0f } },
            { "!mode", 2, -1, { 488.0f, 456.0f, 96.0f, 32.0f } },
            { "!finish", 1, -1, { 658.0f, 456.0f, 96.0f, 32.0f } },
            { "!finish", 0, -1, { 760.0f, 456.0f, 96.0f, 32.0f } },
            { "link", -1, -1, { 1220.0f, 456.0f, 110.0f, 32.0f } },
            { "bypass", -1, -1, { 1336.0f, 456.0f, 110.0f, 32.0f } },
        },
        {
            { "c1_shift", 1376.0f, 128.0f },
            { "c1_buffer", 1488.0f, 128.0f },
            { "c1_transformer", 1376.0f, 246.0f },
            { "c1_eq_in", 1488.0f, 246.0f },
        },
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

inline const indiewave::rendered::Unit& second()
{
    static const indiewave::rendered::Unit unit {
        1640, 430,
        { 0xffffdfae, 0xffffa63d, 0xffd0a873, 0xffff5a36, false },
        {
            { "c2_lb_freq", 346.0f, 148.0f, 29.0f, 135.0f },
            { "c2_lb_amount", 346.0f, 312.0f, 45.0f, 135.0f },
            { "c2_lc_freq", 502.0f, 148.0f, 29.0f, 135.0f },
            { "c2_lc_amount", 502.0f, 312.0f, 45.0f, 135.0f },
            { "c2_mb_freq", 658.0f, 148.0f, 29.0f, 135.0f },
            { "c2_mb_amount", 658.0f, 312.0f, 45.0f, 135.0f },
            { "c2_mc_freq", 814.0f, 148.0f, 29.0f, 135.0f },
            { "c2_mc_amount", 814.0f, 312.0f, 45.0f, 135.0f },
            { "c2_tb_freq", 970.0f, 148.0f, 29.0f, 135.0f },
            { "c2_tb_amount", 970.0f, 312.0f, 45.0f, 135.0f },
            { "c2_tc_freq", 1230.0f, 148.0f, 29.0f, 135.0f },
            { "c2_tc_amount", 1230.0f, 312.0f, 45.0f, 135.0f },
            { "c2_tb_q", 1100.0f, 232.0f, 21.0f, 135.0f },
        },
        {
            { "!which", 1, -1, { 80.0f, 178.0f, 164.0f, 40.0f } },
            { "!which", 2, -1, { 80.0f, 230.0f, 164.0f, 40.0f } },
        },
        {
            { "c2_shift", 1376.0f, 128.0f },
            { "c2_buffer", 1488.0f, 128.0f },
            { "c2_transformer", 1376.0f, 246.0f },
            { "c2_eq_in", 1488.0f, 246.0f },
        },
        {},
        {},
        {},
        {},
        {}
    };
    return unit;
}

} // namespace lacquer::layout

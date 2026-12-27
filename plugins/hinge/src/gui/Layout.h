#pragma once

#include "indiewave/rendered/Layout.h"

/** Written by art/range/emit.py from designs.py; do not edit. */
namespace hinge::layout
{

inline const indiewave::rendered::Unit& first()
{
    static const indiewave::rendered::Unit unit {
        1640, 340,
        { 0xffffdfae, 0xffffa63d, 0xffd0a873, 0xffff5a36, false },
        {
            { "a_lo_cut", 340.0f, 168.0f, 24.0f, 125.0f },
            { "a_lo_shelf", 454.0f, 168.0f, 24.0f, 125.0f },
            { "a_lo_level", 578.0f, 164.0f, 41.0f, 135.0f },
            { "a_hi_shelf", 839.0f, 168.0f, 24.0f, 125.0f },
            { "a_hi_cut", 962.0f, 168.0f, 24.0f, 125.0f },
            { "a_hi_level", 722.0f, 164.0f, 41.0f, 135.0f },
            { "a_dyn_threshold", 1071.0f, 168.0f, 20.0f, 135.0f },
            { "a_lo_dyn", 1153.0f, 168.0f, 20.0f, 135.0f },
            { "a_hi_dyn", 1235.0f, 168.0f, 20.0f, 135.0f },
            { "a_output", 1340.0f, 118.0f, 28.0f, 135.0f },
        },
        {
            { "!mode", 0, -1, { 1290.0f, 226.0f, 86.0f, 28.0f } },
            { "!mode", 1, -1, { 1382.0f, 226.0f, 86.0f, 28.0f } },
            { "!mode", 2, -1, { 1474.0f, 226.0f, 86.0f, 28.0f } },
            { "a_engage", -1, -1, { 1290.0f, 262.0f, 86.0f, 28.0f } },
            { "link", -1, -1, { 1382.0f, 262.0f, 86.0f, 28.0f } },
            { "bypass", -1, -1, { 1474.0f, 262.0f, 86.0f, 28.0f } },
        },
        {},
        {
            { "!power", 176.0f, 222.0f, 7.4f },
        },
        {
            { "a_lo", { 1184.0f, 58.0f, 72.0f, 7.0f }, 10, false, false },
            { "a_hi", { 1184.0f, 69.0f, 72.0f, 7.0f }, 10, false, false },
            { "out1", { 1434.0f, 60.0f, 112.0f, 17.0f }, 18, false, false },
            { "out2", { 1434.0f, 84.0f, 112.0f, 17.0f }, 18, false, false },
        },
        {
            { "name1", 1420.0f, 68.5f, 10.0f, 'c', 0xffffdfae },
            { "name2", 1420.0f, 92.5f, 10.0f, 'c', 0xffffdfae },
            { "peak", 1546.0f, 172.0f, 30.0f, 'r', 0xffffdfae },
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
        { 0xffffdfae, 0xffffa63d, 0xffd0a873, 0xffff5a36, false },
        {
            { "b_lo_cut", 340.0f, 154.0f, 24.0f, 125.0f },
            { "b_lo_shelf", 454.0f, 154.0f, 24.0f, 125.0f },
            { "b_lo_level", 578.0f, 150.0f, 41.0f, 135.0f },
            { "b_hi_shelf", 839.0f, 154.0f, 24.0f, 125.0f },
            { "b_hi_cut", 962.0f, 154.0f, 24.0f, 125.0f },
            { "b_hi_level", 722.0f, 150.0f, 41.0f, 135.0f },
            { "b_dyn_threshold", 1071.0f, 154.0f, 20.0f, 135.0f },
            { "b_lo_dyn", 1153.0f, 154.0f, 20.0f, 135.0f },
            { "b_hi_dyn", 1235.0f, 154.0f, 20.0f, 135.0f },
            { "b_output", 1340.0f, 104.0f, 28.0f, 135.0f },
        },
        {
            { "!which", 1, -1, { 96.0f, 104.0f, 160.0f, 40.0f } },
            { "!which", 2, -1, { 96.0f, 156.0f, 160.0f, 40.0f } },
            { "b_engage", -1, -1, { 1290.0f, 248.0f, 86.0f, 28.0f } },
        },
        {},
        {},
        {
            { "b_lo", { 1184.0f, 44.0f, 72.0f, 7.0f }, 10, false, false },
            { "b_hi", { 1184.0f, 55.0f, 72.0f, 7.0f }, 10, false, false },
        },
        {},
        {},
        {}
    };
    return unit;
}

} // namespace hinge::layout

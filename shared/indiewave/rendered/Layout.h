#pragma once

#include <cstdint>
#include <vector>

/** What art/range/emit.py writes down of a rendered panel: the places of
    everything that moves or lights up, in the editor's units (y down). */
namespace indiewave::rendered
{

struct Box    { float x, y, w, h; };
struct Knob   { const char* id; float x, y, radius, sweep; };               ///< sweep: degrees either side of the top
struct Key    { const char* id; int choice, rest; Box box; };               ///< choice -1 is a switch; rest: where a lit key goes back to
struct Toggle { const char* id; float x, y; };
struct Lamp   { const char* id; float x, y, radius; };
struct Row    { const char* id; Box box; int count; bool vertical, reverse; };
struct Figure { const char* id; float x, y, size; char align; std::uint32_t colour; };
struct Mark   { float position, value; };
struct Needle { const char* id; float cx, cy, from, to, span; Box face; float coverY, coverRadius; std::vector<Mark> marks; };
struct Place  { const char* id; Box box; };

struct Theme
{
    std::uint32_t warm, amber, dim, red;
    bool darkPointers;
};

/** One rack unit. An id that starts with "!" is not a parameter: the plugin's
    editor gives that key or lamp its meaning. */
struct Unit
{
    int width, height;
    Theme theme;
    std::vector<Knob>   knobs;
    std::vector<Key>    keys;
    std::vector<Toggle> toggles;
    std::vector<Lamp>   lamps;
    std::vector<Row>    rows;
    std::vector<Figure> figures;
    std::vector<Needle> needles;
    std::vector<Place>  places;
};

} // namespace indiewave::rendered

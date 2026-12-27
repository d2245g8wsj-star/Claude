#include "Panel.h"
#include "IndieWaveFigures.h"

namespace indiewave::rendered
{

namespace
{
    const juce::Colour screen { 0xff14110e };

    juce::Rectangle<float> rectangle (const Box& b) { return { b.x, b.y, b.w, b.h }; }
    juce::Rectangle<int> whole (juce::Rectangle<float> r) { return r.getSmallestIntegerContainer(); }

    /** The mean of the source under every pixel, which keeps the fine printing
        clean at any size. */
    juce::Image shrink (const juce::Image& source, int width, int height)
    {
        struct Span { int first; std::vector<float> weights; };

        const auto spans = [] (int from, int to)
        {
            std::vector<Span> out ((size_t) to);
            const auto ratio = (double) from / to;

            for (int i = 0; i < to; ++i)
            {
                const auto a = i * ratio, b = juce::jmin ((double) from, a + ratio);
                auto& span = out[(size_t) i];
                span.first = (int) a;

                for (int k = span.first; k < from && k < b; ++k)
                    span.weights.push_back ((float) ((juce::jmin (b, k + 1.0) - juce::jmax (a, (double) k)) / (b - a)));
            }
            return out;
        };

        const auto xs = spans (source.getWidth(), width), ys = spans (source.getHeight(), height);
        juce::Image result (juce::Image::RGB, width, height, false);
        const juce::Image::BitmapData in (source, juce::Image::BitmapData::readOnly);
        juce::Image::BitmapData out (result, juce::Image::BitmapData::writeOnly);
        std::vector<float> line ((size_t) source.getWidth() * 3);

        for (int y = 0; y < height; ++y)
        {
            std::fill (line.begin(), line.end(), 0.0f);
            const auto& rows = ys[(size_t) y];

            for (size_t r = 0; r < rows.weights.size(); ++r)
            {
                const auto* pixel = in.getLinePointer (rows.first + (int) r);

                for (size_t x = 0; x < (size_t) source.getWidth(); ++x, pixel += in.pixelStride)
                    for (size_t c = 0; c < 3; ++c)
                        line[x * 3 + c] += rows.weights[r] * (float) pixel[c];
            }

            auto* pixel = out.getLinePointer (y);

            for (int x = 0; x < width; ++x, pixel += out.pixelStride)
            {
                const auto& columns = xs[(size_t) x];
                float sum[3] {};

                for (size_t k = 0; k < columns.weights.size(); ++k)
                    for (size_t c = 0; c < 3; ++c)
                        sum[c] += columns.weights[k] * line[((size_t) columns.first + k) * 3 + c];

                for (size_t c = 0; c < 3; ++c)
                    pixel[c] = (juce::uint8) juce::jlimit (0, 255, juce::roundToInt (sum[c]));

                // A Mac makes every picture with an alpha channel, also one
                // asked for without. Left alone it is clear: nothing shows.
                if (out.pixelFormat == juce::Image::ARGB)
                    pixel[juce::PixelARGB::indexA] = 255;
            }
        }

        return result;
    }

    template <typename Control>
    Control& find (std::vector<std::unique_ptr<Control>>& controls, juce::StringRef id)
    {
        for (auto& c : controls)
            if (id == juce::StringRef (c->place.id))
                return *c;

        jassertfalse;
        return *controls.front();
    }
}

juce::Font figureFont (float size)
{
    static const auto font = juce::Font (juce::FontOptions (juce::Typeface::createSystemTypefaceFor (IndieWaveFigures::figures_ttf,
                                                                                                    IndieWaveFigures::figures_ttfSize)));
    return font.withPointHeight (size);
}

void drawFigure (juce::Graphics& g, const juce::String& text, float x, float y, float size, juce::Colour colour,
                 juce::Justification justification)
{
    g.setFont (figureFont (size));
    g.setColour (colour);
    g.drawSingleLineText (text, juce::roundToInt (x), juce::roundToInt (y + 0.343f * size), justification);   // half the height of a figure
}

juce::String figure (float value, float floorDb, int decimals)
{
    const juce::String minus (juce::CharPointer_UTF8 ("\xe2\x88\x92"));

    if (value <= floorDb)
        return minus + juce::String (juce::CharPointer_UTF8 ("\xe2\x88\x9e"));

    const auto text = juce::String (std::abs (value), decimals);
    return value < 0.0f && text.containsAnyOf ("123456789") ? minus + text : text;
}

float positionOn (const std::vector<Mark>& scale, float value)
{
    const auto rising = scale.back().value > scale.front().value;
    const auto before = [rising] (float a, float b) { return rising ? a <= b : a >= b; };

    if (before (value, scale.front().value))
        return scale.front().position;

    for (size_t i = 1; i < scale.size(); ++i)
        if (before (value, scale[i].value))
            return juce::jmap (value, scale[i - 1].value, scale[i].value, scale[i - 1].position, scale[i].position);

    return scale.back().position;
}

// ---------------------------------------------------------------------------

void Plates::load()
{
    source[0] = juce::ImageFileFormat::loadFrom (pictures.off, (size_t) pictures.offSize);
    source[1] = juce::ImageFileFormat::loadFrom (pictures.lit, (size_t) pictures.litSize);
    jassert (source[0].isValid() && source[1].isValid());

    // A Mac decodes to its own format; the order of the colours differs per
    // format there, and scaling them needs both sides to agree.
    for (auto& image : source)
        image = image.convertedToFormat (juce::Image::RGB);
}

void Plates::setPictures (Pictures p)
{
    if (p.off == pictures.off)
        return;

    pictures = p;
    for (int i = 0; i < 2; ++i)
        source[i] = scaled[i] = {};
    previous = 0;
}

void Plates::draw (juce::Graphics& g, bool lit, juce::Rectangle<int> area, float opacity)
{
    wanted = juce::roundToInt (g.getInternalContext().getPhysicalPixelScaleFactor() * (float) unit.width);

    if (source[0].isNull())
        load();

    // The first time there is nothing to show yet, so it is made at once.
    if (previous == 0)
    {
        previous = wanted;
        settle();
    }

    const auto& image = scaled[lit ? 1 : 0].getWidth() == wanted ? scaled[lit ? 1 : 0] : source[lit ? 1 : 0];

    const juce::Graphics::ScopedSaveState saved (g);
    g.reduceClipRegion (area);
    g.setOpacity (opacity);
    g.drawImageTransformed (image, juce::AffineTransform::scale ((float) unit.width  / (float) image.getWidth(),
                                                                 (float) unit.height / (float) image.getHeight()));
}

bool Plates::settle()
{
    const auto steady = wanted == previous;
    previous = wanted;

    if (! steady || wanted <= 0 || source[0].isNull() || scaled[0].getWidth() == wanted)
        return false;

    // At or above the size they were rendered at, they are used as they are.
    for (int i = 0; i < 2; ++i)
        scaled[i] = wanted < source[i].getWidth()
                      ? shrink (source[i], wanted, juce::roundToInt ((double) wanted * unit.height / unit.width))
                      : source[i];

    return scaled[0].getWidth() == wanted;
}

// ---------------------------------------------------------------------------

KnobControl::KnobControl (juce::AudioProcessorValueTreeState& state, const Knob& k, bool darkPointer)
    : juce::Slider (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox),
      place (k),
      dark (darkPointer),
      attachment (state, k.id, *this)
{
    const auto sweep = juce::degreesToRadians (k.sweep);
    setRotaryParameters (juce::MathConstants<float>::twoPi - sweep, juce::MathConstants<float>::twoPi + sweep, true);
    setPopupDisplayEnabled (true, true, nullptr, 1200);
    setMouseDragSensitivity (k.sweep < 100.0f ? 110 : 200);
    setScrollWheelEnabled (true);

    if (auto* parameter = state.getParameter (k.id))
    {
        setDoubleClickReturnValue (true, parameter->convertFrom0to1 (parameter->getDefaultValue()));
        setTooltip (parameter->getName (64));
    }

    setBounds (juce::Rectangle<float> (2.0f * k.radius + 4.0f, 2.0f * k.radius + 4.0f).withCentre ({ k.x, k.y }).toNearestInt());
}

bool KnobControl::hitTest (int x, int y)
{
    return getLocalBounds().toFloat().getCentre().getDistanceFrom ({ (float) x, (float) y }) < place.radius + 2.0f;
}

void KnobControl::paint (juce::Graphics& g)
{
    const auto centre = juce::Point<float> (place.x, place.y) - getPosition().toFloat();
    const auto r = place.radius;
    const auto params = getRotaryParameters();
    const auto angle = params.startAngleRadians + (float) valueToProportionOfLength (getValue())
                                                    * (params.endAngleRadians - params.startAngleRadians);

    if (isEnabled() && isMouseOverOrDragging())
    {
        g.setColour (juce::Colours::white.withAlpha (0.045f));
        g.fillEllipse (juce::Rectangle<float> (1.6f * r, 1.6f * r).withCentre (centre));
    }

    // The knob is part of the plate; turning it moves the inlay in its top and
    // the one down its side, with the cut edge between them.
    const auto width = r > 38.0f ? 3.8f : r > 22.0f ? 2.7f : 2.4f;
    const auto alpha = isEnabled() ? 1.0f : 0.35f;
    const juce::Graphics::ScopedSaveState saved (g);
    g.addTransform (juce::AffineTransform::rotation (angle).translated (centre));

    const juce::Rectangle<float> top (-0.5f * width, -0.80f * r, width, 0.50f * r);
    g.setColour (juce::Colours::black.withAlpha ((dark ? 0.25f : 0.55f) * alpha));
    g.fillRect (top.expanded (0.6f, 0.6f));
    g.setColour (juce::Colour (dark ? 0xff16171a : 0xfff1ede4).withAlpha (alpha));
    g.fillRect (top);
    g.setColour (juce::Colour (0xffb9b4aa).withAlpha (alpha));
    g.fillRect (-0.5f * width, -0.965f * r, width, 0.10f * r);
}

// ---------------------------------------------------------------------------

KeyControl::KeyControl (Plates& p, juce::RangedAudioParameter* parameter, const juce::String& name, int c, int whenLit,
                        juce::Rectangle<float> f, juce::Rectangle<int> lit)
    : juce::Button (parameter != nullptr ? parameter->getName (64) : name),
      id (name),
      choice (c),
      plates (p),
      rest (whenLit),
      face (f)
{
    setBounds (lit);

    if (parameter == nullptr)
        return;

    attachment = std::make_unique<juce::ParameterAttachment> (*parameter, [this] (float value)
    {
        setLit (choice < 0 ? value >= 0.5f : juce::roundToInt (value) == choice);
    });

    setTooltip (parameter->getName (64) + (choice < 0 ? juce::String() : ": " + parameter->getAllValueStrings()[choice]));
    attachment->sendInitialUpdate();
}

void KeyControl::clicked()
{
    if (attachment == nullptr)
        return;

    const auto on = getToggleState();

    if (choice < 0)
        attachment->setValueAsCompleteGesture (on ? 0.0f : 1.0f);
    else if (! on || rest >= 0)
        attachment->setValueAsCompleteGesture ((float) (on ? rest : choice));
}

bool KeyControl::hitTest (int x, int y)
{
    return litShape.isEmpty() || (face - getPosition().toFloat()).contains ((float) x, (float) y);
}

void KeyControl::paintButton (juce::Graphics& g, bool highlighted, bool down)
{
    if (getToggleState())
    {
        const juce::Graphics::ScopedSaveState saved (g);
        g.setOrigin (-getPosition());

        if (! litShape.isEmpty())
            g.reduceClipRegion (litShape);

        plates.draw (g, true, getBounds(), isEnabled() ? 1.0f : 0.4f);
    }

    const auto cap = face - getPosition().toFloat();

    if (! isEnabled())
    {
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillRoundedRectangle (cap, 4.0f);
    }
    else if (highlighted || down)
    {
        g.setColour (down ? juce::Colours::black.withAlpha (0.22f) : juce::Colours::white.withAlpha (0.07f));
        g.fillRoundedRectangle (cap, 4.0f);
    }
}

// ---------------------------------------------------------------------------

RowControl::RowControl (Plates& p, const Row& r) : place (r), plates (p)
{
    setInterceptsMouseClicks (false, false);
    setBounds (whole (rectangle (r.box).expanded (3.0f)));
}

void RowControl::push (float position, float fall, bool keep)
{
    level = juce::jlimit (0.0f, 1.0f, juce::jmax (position, level - fall));

    if (! keep)
    {
        hold = 0.0f;
    }
    else if (level >= hold && level > 0.0f)
    {
        hold = level;
        ticks = 45;
    }
    else if (--ticks <= 0)
    {
        hold = juce::jmax (0.0f, level, hold - 0.012f);
    }

    // Nothing is drawn again while nothing moves.
    const auto l = juce::roundToInt (level * 2000.0f), h = juce::roundToInt (hold * 2000.0f);

    if (l != shownLevel || h != shownHold)
    {
        shownLevel = l;
        shownHold = h;
        repaint();
    }
}

void RowControl::paint (juce::Graphics& g)
{
    g.setOrigin (-getPosition());

    const auto n = place.count;
    const auto& b = place.box;
    const auto pitch = (place.vertical ? b.h : b.w) / (float) n;

    const auto light = [&] (int first, int count, float opacity)
    {
        // From the left, or from the bottom; `reverse` from the other end.
        const auto start = place.vertical != place.reverse ? n - first - count : first;
        const auto from = pitch * (float) start, to = pitch * (float) (start + count);
        const auto area = place.vertical
            ? juce::Rectangle<int>::leftTopRightBottom (juce::roundToInt (b.x - 2.0f), juce::roundToInt (b.y + from),
                                                        juce::roundToInt (b.x + b.w + 2.0f), juce::roundToInt (b.y + to))
            : juce::Rectangle<int>::leftTopRightBottom (juce::roundToInt (b.x + from), juce::roundToInt (b.y - 2.0f),
                                                        juce::roundToInt (b.x + to), juce::roundToInt (b.y + b.h + 2.0f));
        plates.draw (g, true, area, opacity);
    };

    const auto length = level * (float) n;
    const auto full = juce::jmin (n, (int) length);

    if (full > 0)
        light (0, full, 1.0f);

    // The last segment is as bright as the level reaches into it, so the bar
    // moves without steps.
    if (full < n && length - (float) full > 0.04f)
        light (full, 1, length - (float) full);

    const auto held = juce::jmin (n - 1, juce::roundToInt (std::ceil (hold * (float) n)) - 1);

    if (held > full)
        light (held, 1, 1.0f);
}

// ---------------------------------------------------------------------------

NeedleControl::NeedleControl (const Needle& n) : place (n), position (positionOn (n.marks, 0.0f))
{
    setInterceptsMouseClicks (false, false);
    setBounds (whole (rectangle (n.face)));
}

void NeedleControl::push (float value)
{
    // Moving coil ballistics: about 300 ms to settle at 30 frames.
    const auto target = positionOn (place.marks, value);
    const auto next = std::abs (target - position) < 0.0005f ? target : position + (target - position) * 0.3f;

    if (! juce::exactlyEqual (next, position))
    {
        position = next;
        repaint();
    }
}

void NeedleControl::paint (juce::Graphics& g)
{
    g.setOrigin (-getPosition());
    g.reduceClipRegion (whole (rectangle (place.face)));

    const auto angle = juce::degreesToRadians (place.span * (2.0f * position - 1.0f));
    const juce::Point<float> way (std::sin (angle), -std::cos (angle)), pivot (place.cx, place.cy);

    // It comes out from under the cover, a disc round (cx, coverY).
    const auto below = place.cy - place.coverY;
    const auto along = below * std::cos (angle);
    const auto start = along + std::sqrt (juce::jmax (0.0f, place.coverRadius * place.coverRadius - below * below + along * along)) + 0.5f;

    const auto needle = [&] (juce::Point<float> shift, float grow)
    {
        const juce::Point<float> side (-way.y, way.x);
        const auto a = pivot + way * start + shift, b = pivot + way * place.to + shift;
        const auto wide = 1.0f + grow, narrow = 0.5f + grow;
        juce::Path p;
        p.addQuadrilateral (a.x - side.x * wide, a.y - side.y * wide, a.x + side.x * wide, a.y + side.y * wide,
                            b.x + side.x * narrow, b.y + side.y * narrow, b.x - side.x * narrow, b.y - side.y * narrow);
        return p;
    };

    // Its shadow on the paper, soft and a little down to the right.
    for (int i = 3; i >= 0; --i)
    {
        g.setColour (juce::Colours::black.withAlpha (0.055f));
        g.fillPath (needle ({ 3.0f, 4.0f }, 0.7f * (float) i));
    }

    g.setColour (juce::Colour (0xff0c0b0b));
    g.fillPath (needle ({}, 0.0f));
}

// ---------------------------------------------------------------------------

Figures::Figures (const Unit& u)
{
    setInterceptsMouseClicks (false, false);
    setBounds (0, 0, u.width, u.height);

    for (const auto& f : u.figures)
        texts.push_back ({ f, {}, juce::Colour (f.colour), {} });
}

void Figures::write (juce::StringRef id, const juce::String& text, juce::Colour colour)
{
    for (auto& t : texts)
    {
        if (id != juce::StringRef (t.place.id))
            continue;

        if (colour.isTransparent())
            colour = juce::Colour (t.place.colour);

        if (t.text == text && t.colour == colour)
            return;

        const auto& f = t.place;
        const auto width = juce::GlyphArrangement::getStringWidth (figureFont (f.size), text) + 6.0f;
        const auto left = f.align == 'r' ? f.x - width + 3.0f : f.align == 'l' ? f.x - 3.0f : f.x - 0.5f * width;
        const auto area = whole ({ left, f.y - 0.6f * f.size - 1.0f, width, 1.2f * f.size + 2.0f });

        repaint (t.area.isEmpty() ? area : area.getUnion (t.area));
        t.text = text;
        t.colour = colour;
        t.area = area;
        return;
    }

    jassertfalse;
}

void Figures::paint (juce::Graphics& g)
{
    for (const auto& t : texts)
        if (t.text.isNotEmpty() && g.getClipBounds().intersects (t.area))
            drawFigure (g, t.text, t.place.x, t.place.y, t.place.size, t.colour,
                        t.place.align == 'r' ? juce::Justification::right
                                             : t.place.align == 'l' ? juce::Justification::left
                                                                    : juce::Justification::horizontallyCentred);
}

// ---------------------------------------------------------------------------

Face::Face (juce::AudioProcessorValueTreeState& state, const Unit& u, Pictures pictures)
    : unit (u), figures (u), plates (u, pictures), lamps (u.lamps.size(), 0.0f)
{
    setOpaque (true);
    setSize (u.width, u.height);

    for (const auto& r : u.rows)
        addAndMakeVisible (*rows.emplace_back (std::make_unique<RowControl> (plates, r)));

    for (const auto& n : u.needles)
        addAndMakeVisible (*needles.emplace_back (std::make_unique<NeedleControl> (n)));

    addAndMakeVisible (figures);

    for (const auto& k : u.knobs)
    {
        jassert (state.getParameter (k.id) != nullptr);
        addAndMakeVisible (*knobs.emplace_back (std::make_unique<KnobControl> (state, k, u.theme.darkPointers)));
    }

    // Keys after knobs, so a key beside a knob takes the click.
    const auto addKey = [&] (const char* id, int choice, int rest, juce::Rectangle<float> face, juce::Rectangle<int> lit)
    {
        auto* parameter = *id == '!' ? nullptr : state.getParameter (id);
        jassert (*id == '!' || parameter != nullptr);
        addAndMakeVisible (*keys.emplace_back (std::make_unique<KeyControl> (plates, parameter, id, choice, rest, face, lit)));
    };

    for (const auto& k : u.keys)
        addKey (k.id, k.choice, k.rest, rectangle (k.box), rectangle (k.box).expanded (2.0f, 5.0f).toNearestInt());

    // A toggle's lever stands up in the lit picture; with it goes its shadow,
    // which ends to the right of the lever below. Behind the knobs, as the
    // shadow may reach one.
    for (const auto& t : u.toggles)
    {
        const auto x = juce::roundToInt (t.x), y = juce::roundToInt (t.y);
        juce::RectangleList<int> shape;
        shape.add (x - 30, y - 56, 66, 118);
        shape.add (x + 36, y - 28, 38, 118);
        addKey (t.id, -1, -1, { t.x - 24.0f, t.y - 34.0f, 48.0f, 68.0f }, shape.getBounds());
        keys.back()->setLitShape (std::move (shape));
        keys.back()->toBack();
    }
}

void Face::setPictures (Pictures p)
{
    plates.setPictures (p);
    repaint();
}

KnobControl&   Face::knob (juce::StringRef id)   { return find (knobs, id); }
RowControl&    Face::row (juce::StringRef id)    { return find (rows, id); }
NeedleControl& Face::needle (juce::StringRef id) { return find (needles, id); }

KeyControl& Face::key (juce::StringRef id, int choice)
{
    for (auto& k : keys)
        if (id == juce::StringRef (k->id) && k->choice == choice)
            return *k;

    jassertfalse;
    return *keys.front();
}

juce::Rectangle<float> Face::place (juce::StringRef id) const
{
    for (const auto& p : unit.places)
        if (id == juce::StringRef (p.id))
            return rectangle (p.box);

    jassertfalse;
    return {};
}

static juce::Rectangle<int> glowOf (const Lamp& l)
{
    return juce::Rectangle<float> (6.0f * l.radius, 6.0f * l.radius).withCentre ({ l.x, l.y }).toNearestInt();
}

void Face::light (juce::StringRef id, float brightness)
{
    brightness = juce::jlimit (0.0f, 1.0f, brightness);

    for (size_t i = 0; i < lamps.size(); ++i)
        if (id == juce::StringRef (unit.lamps[i].id)
             && (std::abs (lamps[i] - brightness) > 0.01f || (brightness <= 0.0f && lamps[i] > 0.0f)))
        {
            lamps[i] = brightness;
            repaint (glowOf (unit.lamps[i]));
        }
}

void Face::dim (std::initializer_list<const char*> ids, bool shouldBeDim)
{
    for (juce::StringRef id : ids)
    {
        for (auto& k : knobs)
            if (id == juce::StringRef (k->place.id))
                k->setEnabled (! shouldBeDim);

        for (auto& k : keys)
            if (id == juce::StringRef (k->id))
                k->setEnabled (! shouldBeDim);
    }
}

void Face::paint (juce::Graphics& g)
{
    plates.draw (g, false, getLocalBounds());

    for (size_t i = 0; i < lamps.size(); ++i)
        if (lamps[i] > 0.0f && g.getClipBounds().intersects (glowOf (unit.lamps[i])))
            plates.draw (g, true, glowOf (unit.lamps[i]), lamps[i]);
}

// ---------------------------------------------------------------------------

SoundKey::SoundKey (SoundVersion& s, const Unit& unit, const juce::String& what)
    : juce::Button ("Sound"), sound (s), theme (unit.theme), repaired (what)
{
    setBounds (unit.width - 240, unit.height - 32, 160, 22);
    refresh();
}

void SoundKey::refresh (bool matters)
{
    const auto earlier = sound.usesEarlier();
    const auto label = earlier ? juce::String ("UPDATE SOUND") : juce::String ("UNDO UPDATE");

    setVisible (matters && sound.isFromEarlierVersion());

    if (label != getButtonText())
    {
        setButtonText (label);
        setTooltip (earlier ? "This session keeps the sound it was made with. Click for " + repaired
                            : juce::String ("Click for the sound this session was made with"));
    }
}

void SoundKey::clicked()
{
    sound.setUsesEarlier (! sound.usesEarlier());
    refresh();
}

void SoundKey::paintButton (juce::Graphics& g, bool highlighted, bool)
{
    drawFigure (g, getButtonText(), (float) getWidth(), 0.5f * (float) getHeight(), 11.0f,
                juce::Colour (highlighted ? theme.warm : theme.amber), juce::Justification::right);
}

// ---------------------------------------------------------------------------

Editor::Style::Style (const Theme& t) : text (t.warm), edge (juce::Colour (t.dim).withAlpha (0.6f))
{
    setColour (juce::TooltipWindow::backgroundColourId,   screen);
    setColour (juce::TooltipWindow::textColourId,         text);
    setColour (juce::TooltipWindow::outlineColourId,      edge);
    setColour (juce::BubbleComponent::backgroundColourId, screen);
    setColour (juce::BubbleComponent::outlineColourId,    edge);
}

void Editor::Style::drawTooltip (juce::Graphics& g, const juce::String& tip, int width, int height)
{
    const juce::Rectangle<float> bounds (0.0f, 0.0f, (float) width, (float) height);

    g.fillAll (screen);
    g.setColour (edge);
    g.drawRect (bounds, 1.0f);

    g.setColour (text);
    g.setFont (juce::Font (juce::FontOptions (13.0f)));
    g.drawFittedText (tip, bounds.reduced (9.0f, 4.0f).toNearestInt(), juce::Justification::centredLeft, 3);
}

Editor::Editor (juce::AudioProcessor& p, juce::AudioProcessorValueTreeState& s,
                const Unit& first, Pictures pictures, const Unit* second, Pictures secondPictures)
    : juce::AudioProcessorEditor (p), state (s), face (s, first, pictures), style (first.theme)
{
    setLookAndFeel (&style);
    setOpaque (true);
    addAndMakeVisible (face);

    if (second != nullptr)
    {
        jassert (second->width == first.width);
        below = std::make_unique<Face> (s, *second, secondPictures);
        addChildComponent (*below);
    }
}

Editor::~Editor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void Editor::begin (bool opened, int defaultWidth)
{
    const auto unitWidth = face.unit.width;
    unfolded = opened && below != nullptr;
    if (below != nullptr)
        below->setVisible (unfolded);

    chosen = juce::jlimit (unitWidth / 2, unitWidth * 3 / 2, defaultWidth);
    setResizable (true, true);
    applyWidth();
    applying = false;
    refresh();
    startTimerHz (30);
}

int Editor::heightInUnits() const { return face.unit.height + (unfolded ? below->unit.height : 0); }

void Editor::applyWidth()
{
    const auto unitWidth = face.unit.width, height = heightInUnits();
    auto width = chosen;

    // Opened, the window must still fit the screen; the width asked for comes
    // back when it closes.
    if (auto* display = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
        width = juce::jmax (unitWidth / 2, juce::jmin (width, juce::roundToInt (0.88 * display->userArea.getHeight() * unitWidth / height)));

    const juce::ScopedValueSetter<bool> guard (applying, true);

    if (auto* limits = getConstrainer())
    {
        limits->setFixedAspectRatio ((double) unitWidth / height);
        limits->setSizeLimits (unitWidth / 2, height / 2, unitWidth * 3 / 2, height * 3 / 2);
    }

    setSize (width, juce::roundToInt ((double) width * height / unitWidth));
    resized();
}

void Editor::setOpen (bool shouldBeOpen)
{
    if (below == nullptr || shouldBeOpen == unfolded)
        return;

    unfolded = shouldBeOpen;
    below->setVisible (unfolded);
    applyWidth();
}

void Editor::widthChosen (int width) { state.state.setProperty ("editorWidth", width, nullptr); }

void Editor::paint (juce::Graphics& g) { g.fillAll (screen); }

void Editor::resized()
{
    const auto scale = juce::AffineTransform::scale ((float) getWidth()  / (float) face.unit.width,
                                                     (float) getHeight() / (float) heightInUnits());
    face.setTransform (scale);

    if (below != nullptr)
    {
        below->setTopLeftPosition (0, face.unit.height);
        below->setTransform (scale);
    }

    if (! applying)
    {
        chosen = getWidth();
        widthChosen (chosen);
    }
}

void Editor::timerCallback()
{
    refresh();
    face.settle();

    if (unfolded)
        below->settle();
}

} // namespace indiewave::rendered

#include "PluginEditor.h"
#include "CrestPanelData.h"

namespace crest
{

namespace
{
    const juce::Colour screen { 0xff14110e };

    juce::Rectangle<float> rectangle (const layout::Box& b) { return { b.x, b.y, b.w, b.h }; }

    /** Where a level sits along a meter row. */
    float positionOf (float db)
    {
        const auto& scale = layout::scale;

        if (db <= scale.front().db) return 0.0f;

        for (size_t i = 1; i < scale.size(); ++i)
            if (db <= scale[i].db)
                return juce::jmap (db, scale[i - 1].db, scale[i].db, scale[i - 1].position, scale[i].position);

        return 1.0f;
    }

    juce::String figure (float value, float floorDb)
    {
        if (value <= floorDb)
            return juce::String (juce::CharPointer_UTF8 ("\xe2\x88\x92\xe2\x88\x9e"));   // minus infinity

        const auto text = juce::String (std::abs (value), 1);
        return value < 0.0f && text != "0.0" ? juce::String (juce::CharPointer_UTF8 ("\xe2\x88\x92")) + text : text;
    }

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
}

// ---------------------------------------------------------------------------

CrestEditor::Plates::Plates()
{
    source[0] = juce::ImageCache::getFromMemory (CrestPanelData::plate_off_jpg, CrestPanelData::plate_off_jpgSize);
    source[1] = juce::ImageCache::getFromMemory (CrestPanelData::plate_lit_jpg, CrestPanelData::plate_lit_jpgSize);
    jassert (source[0].isValid() && source[1].isValid());

    // A Mac decodes to its own format; the order of the colours differs per
    // format there, and scaling them needs both sides to agree.
    for (auto& image : source)
        image = image.convertedToFormat (juce::Image::RGB);
}

void CrestEditor::Plates::draw (juce::Graphics& g, bool lit, juce::Rectangle<int> area, float opacity)
{
    wanted = juce::roundToInt (g.getInternalContext().getPhysicalPixelScaleFactor() * (float) designWidth);

    // The first time there is nothing to show yet, so it is made at once.
    if (previous == 0)
    {
        previous = wanted;
        settle();
    }

    const auto& image = scaled[lit ? 1 : 0].getWidth() == wanted ? scaled[lit ? 1 : 0] : source[lit ? 1 : 0];

    const juce::Graphics::ScopedSaveState state (g);
    g.reduceClipRegion (area);
    g.setOpacity (opacity);
    g.drawImageTransformed (image, juce::AffineTransform::scale ((float) designWidth  / (float) image.getWidth(),
                                                                 (float) designHeight / (float) image.getHeight()));
}

bool CrestEditor::Plates::settle()
{
    const auto steady = wanted == previous;
    previous = wanted;

    if (! steady || wanted <= 0 || scaled[0].getWidth() == wanted)
        return false;

    for (int i = 0; i < 2; ++i)
        scaled[i] = wanted < source[i].getWidth()
                      ? shrink (source[i], wanted, juce::roundToInt ((double) wanted * designHeight / designWidth))
                      : source[i];

    // At or above the size they were rendered at, they are used as they are.
    return scaled[0].getWidth() == wanted;
}

// ---------------------------------------------------------------------------

CrestEditor::Knob::Knob (juce::AudioProcessorValueTreeState& state, const layout::Knob& k)
    : juce::Slider (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox),
      place (k),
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

bool CrestEditor::Knob::hitTest (int x, int y)
{
    return getLocalBounds().toFloat().getCentre().getDistanceFrom ({ (float) x, (float) y }) < place.radius + 2.0f;
}

void CrestEditor::Knob::paint (juce::Graphics& g)
{
    const auto centre = juce::Point<float> (place.x, place.y) - getPosition().toFloat();
    const auto r = place.radius;
    const auto params = getRotaryParameters();
    const auto angle = params.startAngleRadians + (float) valueToProportionOfLength (getValue())
                                                    * (params.endAngleRadians - params.startAngleRadians);

    if (isMouseOverOrDragging())
    {
        g.setColour (juce::Colours::white.withAlpha (0.045f));
        g.fillEllipse (juce::Rectangle<float> (1.6f * r, 1.6f * r).withCentre (centre));
    }

    // The knob is part of the plate; turning it moves the inlay in its top and
    // the one down its side, with the gold edge between them.
    const auto width = r > 40.0f ? 3.8f : 2.7f;
    g.addTransform (juce::AffineTransform::rotation (angle).translated (centre));

    const juce::Rectangle<float> top (-0.5f * width, -0.80f * r, width, 0.50f * r);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillRect (top.expanded (0.6f, 0.6f));
    g.setColour (juce::Colour (0xfff1ede4));
    g.fillRect (top);
    g.setColour (juce::Colour (0xffb9b4aa));
    g.fillRect (-0.5f * width, -0.965f * r, width, 0.10f * r);
}

// ---------------------------------------------------------------------------

CrestEditor::Key::Key (Plates& p, juce::RangedAudioParameter& parameter, const layout::Key& k, int c)
    : juce::Button (parameter.getName (64)),
      plates (p),
      place (k),
      choice (c),
      attachment (parameter, [this] (float value)
      {
          setToggleState (choice < 0 ? value >= 0.5f : juce::roundToInt (value) == choice, juce::dontSendNotification);
      })
{
    setTooltip (parameter.getName (64) + (choice < 0 ? juce::String() : ": " + parameter.getAllValueStrings()[choice]));
    setBounds (juce::Rectangle<float> (k.x, k.y, k.w, k.h).expanded (2.0f, 5.0f).toNearestInt());
    attachment.sendInitialUpdate();
}

void CrestEditor::Key::clicked()
{
    attachment.setValueAsCompleteGesture (choice < 0 ? (getToggleState() ? 0.0f : 1.0f) : (float) choice);
}

void CrestEditor::Key::paintButton (juce::Graphics& g, bool highlighted, bool down)
{
    if (getToggleState())
    {
        const juce::Graphics::ScopedSaveState state (g);
        g.setOrigin (-getPosition());
        plates.draw (g, true, getBounds());
    }

    if (highlighted || down)
    {
        g.setColour (down ? juce::Colours::black.withAlpha (0.22f) : juce::Colours::white.withAlpha (0.07f));
        g.fillRoundedRectangle (juce::Rectangle<float> (place.x, place.y, place.w, place.h) - getPosition().toFloat(), 4.0f);
    }
}

// ---------------------------------------------------------------------------

CrestEditor::SoundKey::SoundKey (CrestProcessor& p)
    : juce::Button ("Sound"),
      processor (p),
      font (juce::FontOptions (juce::Typeface::createSystemTypefaceFor (CrestPanelData::figures_ttf,
                                                                        CrestPanelData::figures_ttfSize)))
{
    font = font.withPointHeight (10.0f);

    // Over the version, which it replaces.
    setBounds (1452, 220, 96, 20);
    refresh();
}

void CrestEditor::SoundKey::clicked()
{
    processor.setUsesEarlierSound (! processor.usesEarlierSound());
    refresh();
}

void CrestEditor::SoundKey::refresh()
{
    const auto earlier = processor.usesEarlierSound();
    const auto label = earlier ? juce::String ("UPDATE SOUND") : juce::String ("UNDO UPDATE");

    setVisible (processor.isFromEarlierVersion());

    if (label != getButtonText())
    {
        setButtonText (label);
        setTooltip (earlier ? "This session keeps the sound it was made with. Click for the repaired sound of 0.13"
                            : "Click for the sound this session was made with");
    }
}

void CrestEditor::SoundKey::paintButton (juce::Graphics& g, bool highlighted, bool)
{
    g.setFont (font);
    g.setColour (highlighted ? panel::warm : panel::amber);
    g.drawSingleLineText (getButtonText(), getWidth() - 4, 13, juce::Justification::right);
}

// ---------------------------------------------------------------------------

CrestEditor::Meter::Meter (CrestProcessor& p, Plates& pl)
    : processor (p),
      plates (pl),
      figures (juce::FontOptions (juce::Typeface::createSystemTypefaceFor (CrestPanelData::figures_ttf,
                                                                           CrestPanelData::figures_ttfSize)))
{
    setInterceptsMouseClicks (false, false);
    setBounds (rectangle (layout::meter).toNearestInt());

    version = juce::String ("v") + JucePlugin_VersionString;
    if (JucePlugin_VersionCode < 0x10000)
        version << " BETA";
}

void CrestEditor::Meter::Row::push (float position, float fall)
{
    level = juce::jmax (position, level - fall, 0.0f);

    // The peak stays for a second and a half, then falls.
    if (position >= hold && position > 0.0f)
    {
        hold = position;
        ticks = 45;
    }
    else if (--ticks <= 0)
    {
        hold = juce::jmax (0.0f, level, hold - 0.012f);
    }
}

void CrestEditor::Meter::refresh()
{
    auto& m = processor.meters;
    const auto toDb = [] (float gain) { return juce::Decibels::gainToDecibels (gain, -100.0f); };

    // The bars rise at once and fall 24 dB a second.
    float now[] { toDb (m.inputPeak[0].take()),  toDb (m.inputPeak[1].take()),
                  toDb (m.outputPeak[0].take()), toDb (m.outputPeak[1].take()) };

    if (processor.getTotalNumInputChannels() < 2)
    {
        now[1] = now[0];
        now[3] = now[2];
    }

    for (size_t i = 0; i < 4; ++i)
    {
        db[i] = juce::jmax (now[i], db[i] - 0.8f, -100.0f);
        rows[i].push (positionOf (db[i]), 1.0f);
    }

    const auto truePeak = toDb (m.outputTruePeak.take());

    if (truePeak >= peak)
    {
        peak = truePeak;
        peakTicks = 45;
    }
    else if (--peakTicks <= 0)
    {
        peak = juce::jmax (-100.0f, truePeak, peak - 0.6f);
    }

    const auto removed = juce::jlimit (0.0f, 0.999f, m.reduction.take());
    clip = juce::jmax (-toDb (1.0f - removed), clip - 0.1f, 0.0f);
    rows[4].push (juce::jmin (1.0f, clip < 0.05f ? 0.0f : clip / layout::clipRange), 1.0f);

    // The mark under OUT: where the ceiling lands after the output gain.
    const auto value = [this] (const char* id) { return processor.apvts.getRawParameterValue (id)->load(); };
    ceiling = positionOf (value (pid::ceiling) + value (pid::output) - (value (pid::autoGain) >= 0.5f ? value (pid::input) : 0.0f));

    texts = { figure (peak, -60.0f), clip < 0.02f ? juce::String ("0.0") : juce::String (clip, 1),
              figure (processor.displayMomentary .load(), -99.0f),
              figure (processor.displayShortTerm .load(), -99.0f),
              figure (processor.displayIntegrated.load(), -99.0f) };
    latency = juce::String (processor.getSampleRate() / 1000.0, 1) + " kHz    LATENCY " + juce::String (processor.getLatencySamples());

    // Nothing is drawn again while nothing moves.
    juce::String showing = texts.joinIntoString ("|") + latency + (processor.isFromEarlierVersion() ? "e" : "") + juce::String (ceiling, 4);
    for (const auto& row : rows)
        showing << "|" << juce::roundToInt (row.level * 2000.0f) << "|" << juce::roundToInt (row.hold * 2000.0f);

    if (showing != shown)
    {
        shown = showing;
        repaint();
    }
}

void CrestEditor::Meter::paint (juce::Graphics& g)
{
    g.setOrigin (-getPosition());

    constexpr auto n = layout::segments;
    constexpr auto pitch = (layout::meterRight - layout::meterLeft) / (float) n;

    for (size_t i = 0; i < rows.size(); ++i)
    {
        const auto& box = layout::rows[i];
        const auto fromRight = i == 4;
        const auto y = juce::roundToInt (box.y - 2.0f), h = juce::roundToInt (box.h + 4.0f);

        const auto light = [&] (int first, int count, float opacity)
        {
            const auto left = fromRight ? n - first - count : first;
            const auto x0 = juce::roundToInt (layout::meterLeft + pitch * (float) left);
            const auto x1 = juce::roundToInt (layout::meterLeft + pitch * (float) (left + count));
            plates.draw (g, true, { x0, y, x1 - x0, h }, opacity);
        };

        const auto length = rows[i].level * (float) n;
        const auto whole = juce::jmin (n, (int) length);

        if (whole > 0)
            light (0, whole, 1.0f);

        // The last segment is as bright as the level reaches into it, so the
        // bar moves without steps.
        if (whole < n && length - (float) whole > 0.04f)
            light (whole, 1, length - (float) whole);

        const auto held = juce::jmin (n - 1, juce::roundToInt (std::ceil (rows[i].hold * (float) n)) - 1);

        if (held > whole)
            light (held, 1, 1.0f);
    }

    {
        const auto x = layout::meterLeft + ceiling * (layout::meterRight - layout::meterLeft);
        juce::Path mark;
        mark.addTriangle (x - 5.0f, 200.0f, x + 5.0f, 200.0f, x, 195.0f);
        g.setColour (juce::Colours::white);
        g.fillPath (mark);
    }

    // The figures, in the places the plate leaves for them. The size given is
    // that of the em, as in the printed text around them.
    const auto write = [&] (const juce::String& text, float x, float middle, float size, juce::Colour colour, bool right = true)
    {
        const auto font = figures.withPointHeight (size);
        g.setFont (font);
        g.setColour (colour);
        const auto baseline = middle + 0.343f * size;       // half the height of a figure
        g.drawSingleLineText (text, juce::roundToInt (x), juce::roundToInt (baseline),
                              right ? juce::Justification::right : juce::Justification::left);
    };

    if (texts.size() == 5)
    {
        write (texts[0], 1412.0f, 105.0f, 46.0f, panel::warm);
        write (texts[1], 1544.0f, 105.0f, 46.0f, panel::red);
        write (texts[2], 1376.0f, 176.0f, 22.0f, panel::amber);
        write (texts[3], 1460.0f, 176.0f, 22.0f, panel::amber);
        write (texts[4], 1544.0f, 176.0f, 22.0f, panel::amber);
        write (latency,  1304.0f, 230.0f, 10.0f, panel::dim, false);
        if (! processor.isFromEarlierVersion())
            write (version, 1544.0f, 230.0f, 10.0f, panel::dim);
    }
}

// ---------------------------------------------------------------------------

CrestEditor::Display::Title::Title (Display& d, const juce::String& name, const juce::Identifier& id, float x)
    : juce::Button (name), setting (id), display (d)
{
    // Around the title on the plate, which it stands in for.
    setBounds (juce::Rectangle<float> (x - 4.0f, layout::glass.y, 100.0f, 15.0f).toNearestInt() - juce::Point<float> (layout::glass.x, layout::glass.y).toInt());
}

void CrestEditor::Display::Title::clicked()
{
    display.processor.apvts.state.setProperty (setting, ! display.shows (*this), nullptr);
    display.processor.updateHostDisplay (juce::AudioProcessor::ChangeDetails().withNonParameterStateChanged (true));
    display.refresh();
}

void CrestEditor::Display::Title::paintButton (juce::Graphics& g, bool highlighted, bool)
{
    const auto shown = display.shows (*this);
    const auto colour = shown ? panel::warm : panel::dim.withAlpha (highlighted ? 0.9f : 0.5f);

    // With both views there the plate has the titles.
    if (! (display.waveformShown && display.transferShown))
    {
        g.setFont (display.font);
        g.setColour (colour);
        g.drawSingleLineText (getButtonText(), 4, 10);
    }

    const auto lamp = juce::Rectangle<float> (4.6f, 4.6f).withCentre ({ 80.0f, 7.0f });
    g.setColour (highlighted ? panel::warm : shown ? panel::amber : colour);

    if (shown) g.fillEllipse (lamp);
    else       g.drawEllipse (lamp, 0.9f);
}

CrestEditor::Display::Display (CrestProcessor& p)
    : processor (p),
      font (juce::FontOptions (juce::Typeface::createSystemTypefaceFor (CrestPanelData::figures_ttf,
                                                                        CrestPanelData::figures_ttfSize))),
      glass (juce::ImageCache::getFromMemory (CrestPanelData::glass_jpg, CrestPanelData::glass_jpgSize)),
      waveform (p.waveform),
      scope (p.apvts, p.meters, p.displayKnee),
      waveformTitle (*this, "WAVEFORM", "showWaveform", layout::waveform.x),
      transferTitle (*this, "TRANSFER", "showTransfer", layout::transfer.x)
{
    font = font.withPointHeight (9.0f).withExtraKerningFactor (0.1f);

    setInterceptsMouseClicks (false, true);
    setBounds (rectangle (layout::glass).toNearestInt());

    for (auto* c : std::initializer_list<juce::Component*> { &waveform, &scope, &waveformTitle, &transferTitle })
        addAndMakeVisible (c);

    waveformShown = ! shows (waveformTitle);      // so that the first look places everything
    refresh();
}

bool CrestEditor::Display::shows (const Title& title) const
{
    return processor.apvts.state.getProperty (title.setting, true);
}

/** The setting is part of the session, so a session opened now can change it. */
void CrestEditor::Display::refresh()
{
    const auto wave = shows (waveformTitle), curve = shows (transferTitle);

    if (wave == waveformShown && curve == transferShown)
        return;

    waveformShown = wave;
    transferShown = curve;

    const auto place = [this] (const layout::Box& b) { return rectangle (b).toNearestInt() - getPosition(); };
    waveform.setBounds (place (curve ? layout::waveform : layout::waveformAlone));
    scope   .setBounds (place (wave  ? layout::transfer : layout::transferAlone).expanded (3));
    waveform.setVisible (wave);
    scope   .setVisible (curve);

    waveformTitle.setTooltip (wave  ? "Hide the waveform" : "Show the waveform");
    transferTitle.setTooltip (curve ? "Hide the transfer curve" : "Show the transfer curve");
    repaint();
}

void CrestEditor::Display::paint (juce::Graphics& g)
{
    if (waveformShown && transferShown)
        return;

    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImage (glass, getLocalBounds().toFloat());

    const auto grid = [&] (const layout::Box& box, int columns, int rows, float opacity)
    {
        const auto b = rectangle (box) - getPosition().toFloat();
        g.setColour (panel::dim.withAlpha (opacity));

        for (int i = 0; i <= columns; ++i)
            g.fillRect (b.getX() + b.getWidth() * (float) i / (float) columns - 0.3f, b.getY(), 0.6f, b.getHeight());
        for (int i = 0; i <= rows; ++i)
            g.fillRect (b.getX(), b.getY() + b.getHeight() * (float) i / (float) rows - 0.3f, b.getWidth(), 0.6f);
    };

    if (waveformShown) grid (layout::waveformAlone, 12, 4, 0.13f);
    if (transferShown) grid (layout::transferAlone, 4, 4, 0.22f);
}

// ---------------------------------------------------------------------------

CrestEditor::Face::Face (CrestProcessor& p)
    : processor (p),
      meter (p, plates),
      sound (p),
      display (p)
{
    setOpaque (true);
    addAndMakeVisible (meter);

    addAndMakeVisible (display);

    for (const auto& k : layout::knobs)
    {
        jassert (p.apvts.getParameter (k.id) != nullptr);
        controls.push_back (std::make_unique<Knob> (p.apvts, k));
    }

    const char* choices[] { pid::os, pid::word, pid::dither };
    const char* switches[] { pid::autoGain, pid::tpSafe, pid::delta, pid::link, pid::bypass };
    int count[4] {};

    for (const auto& k : layout::keys)
    {
        const auto index = count[k.row]++;
        const auto isSwitch = k.row == 3;
        auto* parameter = p.apvts.getParameter (isSwitch ? switches[index] : choices[k.row]);
        controls.push_back (std::make_unique<Key> (plates, *parameter, k, isSwitch ? -1 : index));
    }

    for (auto& c : controls)
        addAndMakeVisible (*c);

    addChildComponent (sound);
    sound.refresh();
}

void CrestEditor::Face::refresh()
{
    meter.refresh();
    sound.refresh();
    display.refresh();

    if (plates.settle())
        repaint();

    if (const auto power = processor.apvts.getRawParameterValue (pid::bypass)->load() < 0.5f; power != powered)
    {
        powered = power;
        repaint (rectangle (layout::lamp).toNearestInt());
    }
}

void CrestEditor::Face::paint (juce::Graphics& g)
{
    plates.draw (g, false, getLocalBounds());

    if (powered)
        plates.draw (g, true, rectangle (layout::lamp).toNearestInt());
}

// ---------------------------------------------------------------------------

CrestEditor::Style::Style()
{
    setColour (juce::TooltipWindow::backgroundColourId, screen);
    setColour (juce::TooltipWindow::textColourId,       panel::warm);
    setColour (juce::TooltipWindow::outlineColourId,    panel::dim);
    setColour (juce::BubbleComponent::backgroundColourId, screen);
    setColour (juce::BubbleComponent::outlineColourId,    panel::dim.withAlpha (0.6f));
}

void CrestEditor::Style::drawTooltip (juce::Graphics& g, const juce::String& text, int width, int height)
{
    const juce::Rectangle<float> bounds (0.0f, 0.0f, (float) width, (float) height);

    g.fillAll (screen);
    g.setColour (panel::dim.withAlpha (0.6f));
    g.drawRect (bounds, 1.0f);

    g.setColour (panel::warm);
    g.setFont (juce::Font (juce::FontOptions (13.0f)));
    g.drawFittedText (text, bounds.reduced (9.0f, 4.0f).toNearestInt(), juce::Justification::centredLeft, 3);
}

// ---------------------------------------------------------------------------

CrestEditor::CrestEditor (CrestProcessor& p)
    : juce::AudioProcessorEditor (&p), processor (p), face (p)
{
    setLookAndFeel (&lookAndFeel);
    setOpaque (true);
    addAndMakeVisible (face);

    setResizable (true, true);

    if (auto* sizeConstrainer = getConstrainer())
    {
        sizeConstrainer->setFixedAspectRatio ((double) designWidth / (double) designHeight);
        sizeConstrainer->setSizeLimits (designWidth * 50 / 100, designHeight * 50 / 100,
                                        designWidth * 150 / 100, designHeight * 150 / 100);
    }

    // The width the editor was last left at is kept with the session.
    const auto saved = (int) processor.apvts.state.getProperty ("editorWidth", designWidth * 4 / 5);
    const auto width = juce::jlimit (designWidth * 50 / 100, designWidth * 150 / 100, saved);

    setSize (width, juce::roundToInt ((double) width * designHeight / designWidth));

    startTimerHz (30);
}

CrestEditor::~CrestEditor()
{
    setLookAndFeel (nullptr);
}

void CrestEditor::paint (juce::Graphics& g)
{
    g.fillAll (screen);
}

void CrestEditor::resized()
{
    face.setBounds (0, 0, designWidth, designHeight);
    face.setTransform (juce::AffineTransform::scale ((float) getWidth()  / (float) designWidth,
                                                     (float) getHeight() / (float) designHeight));

    processor.apvts.state.setProperty ("editorWidth", getWidth(), nullptr);
}

void CrestEditor::timerCallback()
{
    face.refresh();
}

} // namespace crest

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <iostream>

/**
    Whether the rendered panel really shows. A Mac keeps every picture with an
    alpha channel, so one made here without filling that in draws as nothing
    there and correctly everywhere else. This draws the editor through the
    system's own graphics, at its size, for which the plate is made smaller,
    and larger than the plate, which is then used as it is.
*/
namespace indiewave::panelcheck
{

struct Look { double red { 0 }, green { 0 }, blue { 0 }, covered { 0 }; };

inline Look lookAt (juce::Component& editor, float scale)
{
    const auto picture = editor.createComponentSnapshot (editor.getLocalBounds(), false, scale);
    const juce::Image::BitmapData data (picture, juce::Image::BitmapData::readOnly);
    const juce::Colour empty { 0xff14110e };
    Look look;
    int count = 0;

    for (int y = 0; y < data.height; y += 3)
        for (int x = 0; x < data.width; x += 3, ++count)
        {
            const auto c = data.getPixelColour (x, y);
            look.red   += c.getRed();
            look.green += c.getGreen();
            look.blue  += c.getBlue();

            if (c.getAlpha() > 250 && std::abs (c.getRed() - empty.getRed()) + std::abs (c.getGreen() - empty.getGreen()) + std::abs (c.getBlue() - empty.getBlue()) > 6)
                look.covered += 1.0;
        }

    look.red /= count; look.green /= count; look.blue /= count; look.covered /= count;
    return look;
}

/** The fault this looks for, made on purpose: how much shows of a picture
    whose alpha, if the system gives it one, was left alone. */
inline double coveredWithoutAlpha()
{
    juce::Image picture (juce::Image::RGB, 64, 64, true), target (juce::Image::ARGB, 64, 64, true);
    {
        juce::Image::BitmapData data (picture, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < 64; ++y)
            for (int x = 0; x < 64; ++x)
                for (int c = 0; c < 3; ++c)
                    data.getPixelPointer (x, y)[c] = 200;
    }
    {
        juce::Graphics g (target);
        g.fillAll (juce::Colour (0xff14110e));
        g.drawImageAt (picture, 0, 0);
    }
    return target.getPixelAt (32, 32).getRed() > 150 ? 1.0 : 0.0;
}

template <typename Check>
void run (juce::AudioProcessor& processor, Check&& check)
{
    std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());
    check (editor != nullptr, juce::String ("there is an editor"));

    if (editor == nullptr)
        return;

    const auto own = lookAt (*editor, 1.0f), large = lookAt (*editor, 3600.0f / (float) editor->getWidth());

    for (const auto& [name, look] : { std::pair { "at its size", own }, std::pair { "enlarged", large } })
        std::cout << "  " << name << ": mean colour " << juce::roundToInt (look.red) << " " << juce::roundToInt (look.green) << " " << juce::roundToInt (look.blue)
                  << ", " << juce::roundToInt (100.0 * look.covered) << " % covered" << std::endl;

    std::cout << "  (a picture left without alpha " << (coveredWithoutAlpha() > 0.5 ? "shows" : "does not show") << " on this system)" << std::endl;

    check (own.covered > 0.7,   juce::String ("the panel shows at its own size"));
    check (large.covered > 0.7, juce::String ("the panel shows enlarged"));
    check (std::abs (own.red - large.red) + std::abs (own.green - large.green) + std::abs (own.blue - large.blue) < 9.0,
           juce::String ("in the same colours"));
}

} // namespace indiewave::panelcheck

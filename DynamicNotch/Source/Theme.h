#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace theme
{
    const juce::Colour background { 0xff16181d }, panel { 0xff20242c }, outline { 0xff343a46 },
                       text { 0xffe8eaf0 }, dim { 0xff98a1b3 }, accent { 0xff35c4b5 }, warm { 0xffffb454 };

    /** Les textes accentués passent par ici : JUCE ne devine pas l'UTF-8. */
    inline juce::String fr (const char* s) { return juce::String::fromUTF8 (s); }

    inline juce::Font font (float size, bool bold = false)
    {
        return juce::Font (juce::FontOptions (size, bold ? juce::Font::bold : juce::Font::plain));
    }

    struct Look : juce::LookAndFeel_V4
    {
        Look()
            : LookAndFeel_V4 (ColourScheme { background, panel, panel, outline, text,
                                             accent.darker (0.5f), text, accent, text })
        {
            setColour (juce::Slider::rotarySliderFillColourId, accent);
            setColour (juce::Slider::rotarySliderOutlineColourId, outline);
            setColour (juce::Slider::thumbColourId, text);
            setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
            setColour (juce::Slider::textBoxTextColourId, text);
            setColour (juce::ToggleButton::tickColourId, accent);
            setColour (juce::TextButton::buttonOnColourId, warm.darker (0.6f));
        }
    };
}

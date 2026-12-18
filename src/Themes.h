#pragma once

#include <JuceHeader.h>
#include <array>

struct PumpItTheme
{
    const char* name;
    juce::uint32 bgTop;
    juce::uint32 bgBottom;
    juce::uint32 cardBg;
    juce::uint32 canvasBg;
    juce::uint32 accent;
    juce::uint32 accentDark;
};

inline const std::array<PumpItTheme, 5>& getPumpItThemes()
{
    static const std::array<PumpItTheme, 5> themes = {{
        { "Cyber Cyan",     0xff0f121a, 0xff090b10, 0xff121620, 0xff0e121b, 0xff00f0ff, 0xff0088aa },
        { "Amber Analog",   0xff171411, 0xff0d0b09, 0xff1c1814, 0xff14110e, 0xffff9e2c, 0xffa85b00 },
        { "Ultraviolet",    0xff120e1a, 0xff09070e, 0xff171222, 0xff100c18, 0xffb84dff, 0xff6b1fa8 },
        { "Emerald Studio", 0xff0c1410, 0xff070c09, 0xff101c16, 0xff0b1410, 0xff00e676, 0xff008744 },
        { "Monochrome Pro", 0xff151618, 0xff0b0c0d, 0xff1a1b1e, 0xff121315, 0xffeaecef, 0xff7a828e }
    }};
    return themes;
}

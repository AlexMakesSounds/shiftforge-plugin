#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

// The ShiftForge look, translated from the UI Designer page (UI Designer/shiftforge-design.json).
// Fonts are built into the plugin (Fonts/ folder), so the UI looks the same on every computer.
namespace sfui::theme
{
constexpr float kFontScale      = 0.95f;   // "Text size" in the designer
constexpr float kHeadingKerning = 0.10f;   // letter spacing of box titles and chips
constexpr float kLogoKerning    = 0.10f;
constexpr float kPanelRadius    = 14.0f;   // box corners
constexpr float kLogoSize       = 25.0f;
constexpr float kBylineSize     = kLogoSize * 0.9f / 1.6f;   // "by AMS" after the name, sized like in SLM by AMS

juce::Typeface::Ptr bodyTypeface (bool bold);

juce::Font logoFont (float px, float kerning = kLogoKerning);   // Blanka
juce::Font headingFont (float px);                      // Saira Condensed Bold, letter-spaced
juce::Font bodyFont (float px, bool bold = false);      // IBM Plex Sans

juce::Path svgPath (const char* svg);                   // parses an SVG path string (24 x 24 grid)
// Duotone icon: soft rounded square in the colour, line drawing on top. `box` is the outer square.
void drawIcon (juce::Graphics&, const char* svg, juce::Rectangle<float> box, juce::Colour);
const juce::Image& noiseTile();                         // fine grain laid over the background

// Icon drawings (24 x 24 grid), same as the designer page
namespace icon
{
    constexpr const char* pitch   = "M8 18V6 M5 9l3-3 3 3 M16 6v12 M13 15l3 3 3-3";
    constexpr const char* formant = "M3 14c2 0 2-6 4-6s2 10 4 10 2-12 4-12 2 8 4 8 2-2 2-2";
    constexpr const char* freq    = "M3 12c1.5-4 3-4 4.5 0s3 4 4.5 0 M14 12h7 M18 9l3 3-3 3";
    constexpr const char* delay   = "M5 12a1.6 1.6 0 1 0 0.01 0 M10 7a7 7 0 0 1 0 10 M14 4a11 11 0 0 1 0 16 M18 2a14 14 0 0 1 0 20";
    constexpr const char* filter  = "M3 8h9c3 0 4 2 5 5s2 5 4 5";
    constexpr const char* output  = "M4 9h4l5-4v14l-5-4H4z M16 9a4 4 0 0 1 0 6 M19 6a8 8 0 0 1 0 12";
    constexpr const char* lfo     = "M2 12c2.5-7 5-7 7.5 0s5 7 7.5 0 2.5-5 5-5";
    constexpr const char* env     = "M3 19l4-13 4 6h5l3 7";
    constexpr const char* curve   = "M3 15c2-8 4-8 6-2s3 6 5 0 3-9 7-5 M3 20h18";
    constexpr const char* anvil   = "M3 7h13c0 3 2 4 5 4v1c-3 0-5 1-6 3l1 3H8l1-3c-1-2-3-3-6-4z";
    constexpr const char* hexagon = "M12 1.5l9.1 5.25v10.5L12 22.5l-9.1-5.25V6.75z";
    constexpr const char* lockClosed = "M8.5 11V8a3.5 3.5 0 0 1 7 0v3";
    constexpr const char* lockOpen   = "M12 11V7a3.5 3.5 0 0 1 7 0";
    constexpr const char* undo       = "M9 5L4 10l5 5 M4 10h10a5 5 0 0 1 0 10h-4";
    constexpr const char* redo       = "M15 5l5 5-5 5 M20 10H10a5 5 0 0 0 0 10h4";
}
} // namespace sfui::theme

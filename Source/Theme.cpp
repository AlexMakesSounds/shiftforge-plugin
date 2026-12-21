#include "Theme.h"
#include "BinaryData.h"

namespace sfui::theme
{
namespace
{
juce::Typeface::Ptr load (const void* data, int size)
{
    return juce::Typeface::createSystemTypefaceFor (data, (size_t) size);
}
juce::Typeface::Ptr logoTf()    { static auto t = load (BinaryData::BlankaRegular_otf, BinaryData::BlankaRegular_otfSize); return t; }
juce::Typeface::Ptr headingTf() { static auto t = load (BinaryData::SairaCondensedBold_ttf, BinaryData::SairaCondensedBold_ttfSize); return t; }
juce::Typeface::Ptr plexTf()    { static auto t = load (BinaryData::IBMPlexSansRegular_ttf, BinaryData::IBMPlexSansRegular_ttfSize); return t; }
juce::Typeface::Ptr plexBoldTf(){ static auto t = load (BinaryData::IBMPlexSansBold_ttf, BinaryData::IBMPlexSansBold_ttfSize); return t; }

juce::Font make (juce::Typeface::Ptr tf, float px, float kerning)
{
    juce::Font f { juce::FontOptions { tf } };
    f = f.withPointHeight (px * kFontScale);
    if (kerning != 0.0f) f.setExtraKerningFactor (kerning);
    return f;
}
}

juce::Typeface::Ptr bodyTypeface (bool bold) { return bold ? plexBoldTf() : plexTf(); }

juce::Font logoFont (float px)              { return make (logoTf(), px, kLogoKerning); }
juce::Font headingFont (float px)           { return make (headingTf(), px, kHeadingKerning); }
juce::Font bodyFont (float px, bool bold)   { return make (bodyTypeface (bold), px, 0.0f); }

juce::Path svgPath (const char* svg) { return juce::Drawable::parseSVGPath (svg); }

void drawIcon (juce::Graphics& g, const char* svg, juce::Rectangle<float> box, juce::Colour col)
{
    // the designer draws the icon in a -3..27 view box, with the soft square from -2 to 26
    const float s = box.getWidth() / 30.0f;
    g.setColour (col.withAlpha (0.18f));
    g.fillRoundedRectangle (box.getX() + 1.0f * s, box.getY() + 1.0f * s, 28.0f * s, 28.0f * s, 7.0f * s);
    auto p = svgPath (svg);
    p.applyTransform (juce::AffineTransform::translation (3.0f, 3.0f).scaled (s).translated (box.getX(), box.getY()));
    g.setColour (col);
    g.strokePath (p, juce::PathStrokeType (2.2f * s, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

const juce::Image& noiseTile()
{
    static const juce::Image img = []
    {
        juce::Image im (juce::Image::ARGB, 160, 160, true);
        juce::Random rnd (1234);
        for (int y = 0; y < im.getHeight(); ++y)
            for (int x = 0; x < im.getWidth(); ++x)
                im.setPixelAt (x, y, juce::Colour (128, 128, 128).withAlpha (rnd.nextFloat() * 0.09f));
        return im;
    }();
    return img;
}
} // namespace sfui::theme

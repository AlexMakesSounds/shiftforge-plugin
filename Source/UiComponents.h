#pragma once
#include <array>
#include <functional>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "Dsp.h"
#include "Theme.h"

namespace sfui
{
const juce::Colour kBg     { 0xff0b1520 };
const juce::Colour kPanel  { 0xff12212f };
const juce::Colour kInset  { 0xff07101a };
const juce::Colour kAccent { 0xff4cc9f0 };
const juce::Colour kWarn   { 0xfffff700 };
const juce::Colour kText   { 0xffcfe3f2 };

// One colour per modulation source (LFO 1, LFO 2, LFO 3, envelope, curve): used on the drag chips and on the knob rings.
const juce::Colour kSrcColours[5] = { juce::Colour (0xffff7aa2), juce::Colour (0xffffd166), juce::Colour (0xff80ffdb),
                                      juce::Colour (0xffb8a1ff), juce::Colour (0xff9ef01a) };

//==============================================================================
// Pill-shaped on/off switch. Ignores right-clicks (those open the MIDI-learn menu instead of flipping the button).
// `shownOff` draws it disengaged without touching the parameter (used while the plugin is bypassed).
class LearnToggle : public juce::ToggleButton
{
public:
    bool shownOff = false;
    juce::Colour onColour = kAccent;

    void mouseDown (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) ToggleButton::mouseDown (e); }
    void mouseUp   (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) ToggleButton::mouseUp (e); }

    void paintButton (juce::Graphics& g, bool over, bool) override
    {
        // LED style: dark plate, a small light on the left that glows in the switch colour when on
        const auto r = getLocalBounds().toFloat().reduced (0.5f);
        const bool on = getToggleState() && ! shownOff;
        const float rad = juce::jmin (4.0f, r.getHeight() * 0.5f);
        g.setColour (kInset.brighter (over ? 0.12f : 0.0f));
        g.fillRoundedRectangle (r, rad);
        g.setColour (kText.withAlpha (over ? 0.3f : 0.15f));
        g.drawRoundedRectangle (r, rad, 1.0f);

        const float d = juce::jmax (4.0f, juce::jmin (8.0f, r.getHeight() - 8.0f));
        const auto led = juce::Rectangle<float> (r.getX() + 7.0f, r.getCentreY() - d * 0.5f, d, d);
        if (on)
        {
            g.setColour (onColour.withAlpha (0.18f)); g.fillEllipse (led.expanded (3.5f));
            g.setColour (onColour.withAlpha (0.35f)); g.fillEllipse (led.expanded (1.8f));
            g.setColour (onColour);
        }
        else g.setColour (onColour.darker (2.5f));
        g.fillEllipse (led);

        g.setColour (on ? kText : kText.withAlpha (shownOff ? 0.35f : 0.55f));
        g.setFont (theme::bodyFont (juce::jmin (12.0f, (r.getHeight() - 2.0f) * 0.62f), true));
        g.drawText (getButtonText(), r.withTrimmedLeft (7.0f + d + 6.0f), juce::Justification::centredLeft);
    }
};

// Square header button showing a line icon (24 x 24 SVG path), e.g. undo / redo. Greyed out when disabled.
class IconButton : public juce::Button
{
public:
    IconButton (const juce::String& name, const char* svgPath) : juce::Button (name), svg (svgPath) {}

    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        const auto r = getLocalBounds().toFloat();
        const bool on = isEnabled();
        auto bg = kPanel.brighter (0.12f);
        if (on && down) bg = bg.brighter (0.15f); else if (on && over) bg = bg.brighter (0.07f);
        g.setColour (bg.withMultipliedAlpha (on ? 1.0f : 0.5f));
        g.fillRect (r);
        g.setColour (kText.withAlpha (on ? 0.12f : 0.06f));
        g.drawRect (r.reduced (0.5f), 1.0f);

        const float s = juce::jmin (r.getWidth(), r.getHeight()) * 0.7f / 24.0f;
        auto p = theme::svgPath (svg);
        p.applyTransform (juce::AffineTransform::scale (s).translated (r.getCentreX() - 12.0f * s, r.getCentreY() - 12.0f * s));
        g.setColour (kAccent.withAlpha (on ? (over ? 1.0f : 0.85f) : 0.25f));
        g.strokePath (p, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

private:
    const char* svg;
};

// Little padlock: locked modules are skipped by the randomiser.
class LockButton : public juce::ToggleButton
{
public:
    void paintButton (juce::Graphics& g, bool over, bool) override
    {
        // bold padlock, drawn on a 24 x 24 grid
        const bool locked = getToggleState();
        const auto col = locked ? kWarn : kText.withAlpha (over ? 0.8f : 0.45f);
        const float s = (float) juce::jmin (getWidth(), getHeight()) / 24.0f;
        const auto t = juce::AffineTransform::scale (s).translated ((float) getWidth() * 0.5f - 12.0f * s, (float) getHeight() * 0.5f - 12.0f * s);

        auto shackle = theme::svgPath (locked ? theme::icon::lockClosed : theme::icon::lockOpen);
        shackle.applyTransform (t);
        g.setColour (col);
        g.strokePath (shackle, juce::PathStrokeType (2.4f * s));
        juce::Path body;
        body.addRoundedRectangle (6.5f, 11.0f, 11.0f, 9.0f, 2.5f);
        body.applyTransform (t);
        g.fillPath (body);
        juce::Path hole;
        hole.addEllipse (12.0f - 1.4f, 15.5f - 1.4f, 2.8f, 2.8f);
        hole.applyTransform (t);
        g.setColour (kBg);
        g.fillPath (hole);
    }
};

//==============================================================================
// Header strip: the module's name (drag to re-order) or a modulation source chip (drag onto a knob).
class DragHandle : public juce::Component, public juce::SettableTooltipClient
{
public:
    juce::String text;
    juce::Colour colour = kAccent;
    bool chip = false;                       // chip: colour dot + name in the source's colour
    const char* icon = nullptr;              // small duotone icon before the name
    std::function<void (const juce::MouseEvent&)> onDown, onDrag, onUp;

    DragHandle() { setMouseCursor (juce::MouseCursor::DraggingHandCursor); }

    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();
        const float gx = r.getX() + (chip ? 6.0f : 3.0f), gy = r.getCentreY();
        g.setColour ((chip ? colour : kText).withAlpha (0.65f));
        for (int c = 0; c < 2; ++c)
            for (int i = -1; i <= 1; ++i)
                g.fillEllipse (gx + (float) c * 4.0f - 1.1f, gy + (float) i * 4.0f - 1.1f, 2.2f, 2.2f);

        float x = r.getX() + 17.0f;
        if (chip)
        {
            g.setColour (colour);
            g.fillEllipse (r.getX() + 20.0f, gy - 4.5f, 9.0f, 9.0f);
            x = r.getX() + 35.0f;
        }
        const auto textCol = chip ? colour : kAccent.withAlpha (0.85f);
        if (icon != nullptr)
        {
            const float sz = chip ? 17.0f : 19.0f;
            theme::drawIcon (g, icon, { x, gy - sz * 0.5f, sz, sz }, chip ? colour : textCol);
            x += sz + 6.0f;
        }
        g.setColour (textCol);
        g.setFont (theme::headingFont (12.0f));
        g.drawFittedText (text, juce::Rectangle<float> (x, r.getY(), r.getRight() - x, r.getHeight()).toNearestInt(),
                          juce::Justification::centredLeft, 1, 0.85f);
    }

    void mouseDown (const juce::MouseEvent& e) override { if (onDown) onDown (e); }
    void mouseDrag (const juce::MouseEvent& e) override { if (onDrag) onDrag (e); }
    void mouseUp   (const juce::MouseEvent& e) override { if (onUp) onUp (e); }
};

// A module / section box. Draws its own background; fades when its On switch is off and greys out when the plugin is bypassed.
class Panel : public juce::Component
{
public:
    juce::String title;                           // drawn only when there is no handle
    const char* titleIcon = nullptr;
    bool drawTitle = false;
    int chainIndex = -1;                          // 1-based position badge for chain modules
    bool lifted = false;                          // being dragged
    std::function<bool()> isOn, isGrey;
    std::function<void()> onLayout;
    bool hasSlots = false;
    juce::Rectangle<int> capTarget, capDepth, capPolarity;

    void resized() override { if (onLayout) onLayout(); }

    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();
        const float R = theme::kPanelRadius;
        g.setGradientFill (juce::ColourGradient (kPanel.brighter (0.1f), 0.0f, 0.0f, kPanel.darker (0.12f), 0.0f, r.getHeight(), false));
        g.fillRoundedRectangle (r, R);

        // tinted title strip
        juce::Path strip;
        strip.addRoundedRectangle (0.0f, 0.0f, r.getWidth(), 36.0f, R, R, true, true, false, false);
        g.setColour (kAccent.withAlpha (0.06f)); g.fillPath (strip);
        g.setColour (kAccent.withAlpha (0.15f)); g.fillRect (0.0f, 35.0f, r.getWidth(), 1.0f);

        g.setColour (kAccent.withAlpha (lifted ? 0.9f : 0.4f));
        g.drawRoundedRectangle (r.reduced (lifted ? 1.0f : 0.5f), R, lifted ? 2.0f : 1.0f);

        if (chainIndex > 0)
        {
            // hexagon order badge
            auto hex = theme::svgPath (theme::icon::hexagon);
            hex.applyTransform (juce::AffineTransform::scale (20.0f / 24.0f).translated (8.0f, 8.0f));
            g.setColour (kAccent.withAlpha (0.18f)); g.fillPath (hex);
            g.setColour (kAccent); g.strokePath (hex, juce::PathStrokeType (1.2f));
            g.setFont (theme::headingFont (11.0f));
            g.drawText (juce::String (chainIndex), juce::Rectangle<float> (9.0f, 9.0f, 18.0f, 18.0f), juce::Justification::centred);
        }
        if (drawTitle)
        {
            float x = 12.0f;
            if (titleIcon != nullptr) { theme::drawIcon (g, titleIcon, { x, 7.5f, 19.0f, 19.0f }, kAccent.withAlpha (0.85f)); x += 25.0f; }
            g.setColour (kAccent.withAlpha (0.85f)); g.setFont (theme::headingFont (12.0f));
            g.drawText (title, juce::Rectangle<float> (x, 8.0f, (float) getWidth() - x - 92.0f, 18.0f), juce::Justification::centredLeft);
        }
        if (hasSlots)
        {
            g.setColour (kText.withAlpha (0.5f));
            g.setFont (theme::bodyFont (10.0f));
            g.drawText ("MODULATION TARGET", capTarget,   juce::Justification::centredLeft);
            g.drawText ("DEPTH",             capDepth,    juce::Justification::centred);
            g.drawText ("POLARITY",          capPolarity, juce::Justification::centredLeft);
        }
    }

    void paintOverChildren (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();
        if (isGrey && isGrey())
        {
            g.setColour (juce::Colour (0xff2a2c32).withAlpha (0.8f));
            g.fillRoundedRectangle (r, theme::kPanelRadius);
        }
        else if (isOn && ! isOn())
        {
            g.setColour (kBg.withAlpha (0.55f));
            g.fillRoundedRectangle (r.withTrimmedTop (36.0f), theme::kPanelRadius - 2.0f);
        }
    }
};

//==============================================================================
// Rotary knob that can receive a dropped modulation source and draws that source's range / live position as a ring.
class ModSlider : public juce::Slider, public juce::DragAndDropTarget
{
public:
    int paramIdx = -1;
    bool acceptsMod = false;
    bool dragOver = false;
    std::function<void (juce::Graphics&, juce::Point<float> centre, float radius, float startAngle, float endAngle)> drawMods;
    std::function<void (int src)> onModDropped;

    bool isInterestedInDragSource (const SourceDetails& d) override { return acceptsMod && d.description.toString().startsWith ("sfsrc:"); }
    void itemDragEnter (const SourceDetails&) override { dragOver = true; repaint(); }
    void itemDragExit  (const SourceDetails&) override { dragOver = false; repaint(); }
    void itemDropped (const SourceDetails& d) override
    {
        dragOver = false; repaint();
        if (onModDropped) onModDropped (d.description.toString().fromFirstOccurrenceOf (":", false, false).getIntValue());
    }
};

class SfLook : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s) override
    {
        const auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (1.0f);
        const float radius = std::min (b.getWidth(), b.getHeight()) * 0.5f;
        const auto c = b.getCentre();
        const float alpha = s.isEnabled() ? 1.0f : 0.35f;
        const float arcR = radius - 8.0f, lw = 2.8f;

        // scale tick marks around the ring
        g.setColour (kText.withAlpha (0.3f * alpha));
        for (int i = 0; i < 11; ++i)
        {
            const float a = a0 + (a1 - a0) * (float) i / 10.0f, t0 = arcR + lw * 0.5f + 1.5f, t1 = t0 + 3.5f;
            g.drawLine (c.x + t0 * std::sin (a), c.y - t0 * std::cos (a), c.x + t1 * std::sin (a), c.y - t1 * std::cos (a), 1.3f);
        }

        juce::Path track;
        track.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, a0, a1, true);
        g.setColour (kInset.brighter (0.3f).withAlpha (alpha));
        g.strokePath (track, juce::PathStrokeType (lw, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        const float angle = a0 + pos * (a1 - a0);
        float origin = a0;
        if (s.getMinimum() < 0.0 && s.getMaximum() > 0.0) origin = a0 + (float) s.valueToProportionOfLength (0.0) * (a1 - a0);
        if (std::abs (angle - origin) > 0.01f)
        {
            juce::Path v;
            v.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, std::min (origin, angle), std::max (origin, angle), true);
            g.setColour (s.findColour (juce::Slider::rotarySliderFillColourId).withAlpha (alpha));
            g.strokePath (v, juce::PathStrokeType (lw, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // hardware cap: shadow, shaded outer skirt, flat centre, accent pointer
        const float br = arcR - lw - 2.0f;
        const auto body = kPanel;
        juce::Path cap;
        cap.addEllipse (c.x - br, c.y - br, br * 2.0f, br * 2.0f);
        juce::DropShadow (juce::Colours::black.withAlpha (0.6f * alpha), 5, { 0, 3 }).drawForPath (g, cap);
        g.setGradientFill (juce::ColourGradient (body.brighter (0.25f).withAlpha (alpha), c.x, c.y - br,
                                                 body.darker (0.35f).withAlpha (alpha), c.x, c.y + br, false));
        g.fillPath (cap);
        g.setColour (juce::Colours::black.withAlpha (0.4f * alpha));
        g.strokePath (cap, juce::PathStrokeType (1.0f));
        const float inner = br * 0.72f;
        g.setColour (body.withAlpha (alpha));
        g.fillEllipse (c.x - inner, c.y - inner, inner * 2.0f, inner * 2.0f);
        juce::Path ptr;
        ptr.startNewSubPath (c.x + br * 0.45f * std::sin (angle), c.y - br * 0.45f * std::cos (angle));
        ptr.lineTo (c.x + br * 0.95f * std::sin (angle), c.y - br * 0.95f * std::cos (angle));
        g.setColour (kAccent.withAlpha (alpha));
        g.strokePath (ptr, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        if (auto* ms = dynamic_cast<ModSlider*> (&s))
            if (ms->drawMods) ms->drawMods (g, c, radius - 1.8f, a0, a1);
    }

    // built-in fonts: IBM Plex Sans for everything that does not ask for a specific typeface
    juce::Typeface::Ptr getTypefaceForFont (const juce::Font& f) override
    {
        if (f.getTypefaceName() == juce::Font::getDefaultSansSerifFontName())
            return theme::bodyTypeface (f.isBold() || f.getTypefaceStyle().containsIgnoreCase ("bold"));
        return LookAndFeel_V4::getTypefaceForFont (f);
    }

    juce::Label* createSliderTextBox (juce::Slider& s) override
    {
        auto* l = LookAndFeel_V4::createSliderTextBox (s);
        l->setFont (theme::bodyFont (12.0f));
        return l;
    }

    // square menus with a thin accent outline and a small chevron
    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box) override
    {
        const auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) w, (float) h);
        const float alpha = box.isEnabled() ? 1.0f : 0.4f;
        g.setColour (box.findColour (juce::ComboBox::backgroundColourId).withMultipliedAlpha (alpha));
        g.fillRect (r);
        g.setColour (box.findColour (juce::ComboBox::outlineColourId).withMultipliedAlpha (alpha));
        g.drawRect (r.reduced (0.5f), 1.0f);
        const float aw = (float) h * 0.35f, ax = (float) w - (float) h * 0.3f - aw, cy = (float) h * 0.5f;
        juce::Path arrow;
        arrow.startNewSubPath (ax + aw * 0.1f, cy - 2.0f);
        arrow.lineTo (ax + aw * 0.5f, cy + 2.0f);
        arrow.lineTo (ax + aw * 0.9f, cy - 2.0f);
        g.setColour (box.findColour (juce::ComboBox::arrowColourId).withMultipliedAlpha (alpha));
        g.strokePath (arrow, juce::PathStrokeType (1.6f));
    }
    juce::Font getComboBoxFont (juce::ComboBox& b) override { return theme::bodyFont (juce::jmin (13.0f, (float) b.getHeight() * 0.52f)); }
    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds (1, 1, box.getWidth() - juce::roundToInt ((float) box.getHeight() * 0.9f), box.getHeight() - 2);
        label.setFont (getComboBoxFont (box));
    }

    // square buttons; buttons with the "sfAccent" property get an accent outline and bold text
    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour& bg, bool over, bool down) override
    {
        const auto r = b.getLocalBounds().toFloat();
        g.setColour (down ? bg.brighter (0.15f) : over ? bg.brighter (0.07f) : bg);
        g.fillRect (r);
        const bool accent = (bool) b.getProperties()["sfAccent"];
        g.setColour (accent ? kAccent.withAlpha (0.5f) : kText.withAlpha (0.12f));
        g.drawRect (r.reduced (0.5f), 1.0f);
    }
    juce::Font getTextButtonFont (juce::TextButton& b, int h) override
    {
        const bool accent = (bool) b.getProperties()["sfAccent"];
        auto f = theme::bodyFont (accent ? 12.5f : juce::jmin (13.0f, (float) h * 0.6f), accent);
        if (accent) f.setExtraKerningFactor (0.04f);
        return f;
    }
};

// Parameter-attached button that opens a two-level menu (category > profile) for the 48 "Character" profiles.
class ProfileButton : public juce::TextButton
{
public:
    explicit ProfileButton (juce::RangedAudioParameter& p)
        : param (p), att (p, [this] (float v) { setIndex ((int) std::lround (v)); })
    {
        setColour (juce::TextButton::buttonColourId, kPanel.brighter (0.12f));
        setColour (juce::TextButton::textColourOffId, kText);
        setColour (juce::TextButton::textColourOnId, kText);
        att.sendInitialUpdate();
    }

    int getIndex() const { return index; }

    void mouseDown (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) TextButton::mouseDown (e); }
    void mouseUp   (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) TextButton::mouseUp (e); }

    using juce::Button::clicked;
    void clicked() override
    {
        juce::PopupMenu m;
        for (int c = 0; c < sf::kNumCharCats; ++c)
        {
            juce::PopupMenu sub;
            for (int i = 0; i < sf::kProfPerCat; ++i)
                sub.addItem (1 + c * sf::kProfPerCat + i, sf::kProfiles[c * sf::kProfPerCat + i].name, true, c * sf::kProfPerCat + i == index);
            m.addSubMenu (sf::kCharCatNames[c], sub, true, nullptr, index / sf::kProfPerCat == c);
        }
        juce::Component::SafePointer<ProfileButton> safe (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [safe] (int r)
        {
            if (safe != nullptr && r > 0) safe->att.setValueAsCompleteGesture ((float) (r - 1));
        });
    }

    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override
    {
        const int step = w.deltaY > 0 ? 1 : (w.deltaY < 0 ? -1 : 0);
        if (step != 0) att.setValueAsCompleteGesture ((float) ((index + step + sf::kNumProfiles) % sf::kNumProfiles));
    }

private:
    void setIndex (int i)
    {
        index = juce::jlimit (0, sf::kNumProfiles - 1, i);
        setButtonText (juce::String (sf::kCharCatNames[index / sf::kProfPerCat]) + "  >  " + sf::kProfiles[index].name);
    }

    juce::RangedAudioParameter& param;
    juce::ParameterAttachment att;
    int index = 0;
};

//==============================================================================
// Live modulation display. LFOs with a periodic shape show one cycle with a moving dot; random LFOs and
// the envelope follower show a scrolling history of the last few seconds.
class ModView : public juce::Component
{
public:
    enum class Kind { Lfo, Env };
    struct Source
    {
        std::function<int()> shape;           // LFO only
        std::function<float()> value;
        std::function<float()> phase;         // LFO only
        std::function<juce::String()> caption;
    };

    ModView (Kind k, Source s) : kind (k), src (std::move (s)) {}

    void tick()
    {
        hist[(size_t) histPos] = src.value();
        histPos = (histPos + 1) % kHist;
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setColour (kInset);
        g.fillRoundedRectangle (r, 5.0f);
        const auto area = r.reduced (4.0f, 5.0f);
        const float mid = area.getCentreY(), amp = area.getHeight() * 0.5f;

        g.setColour (juce::Colours::white.withAlpha (0.08f));
        if (kind == Kind::Lfo) g.drawHorizontalLine ((int) mid, area.getX(), area.getRight());
        else                   g.drawHorizontalLine ((int) area.getBottom(), area.getX(), area.getRight());

        const float v = hist[(size_t) ((histPos + kHist - 1) % kHist)];
        const int shape = kind == Kind::Lfo ? src.shape() : 0;

        if (kind == Kind::Lfo && sf::Lfo::isPeriodic (shape))
        {
            juce::Path p;
            for (float x = 0.0f; x <= area.getWidth(); x += 2.0f)
            {
                const float y = mid - sf::Lfo::shapeAt (shape, x / area.getWidth()) * amp;
                if (x == 0.0f) p.startNewSubPath (area.getX(), y); else p.lineTo (area.getX() + x, y);
            }
            g.setColour (kAccent.withAlpha (0.45f));
            g.strokePath (p, juce::PathStrokeType (1.4f));

            const float px = area.getX() + juce::jlimit (0.0f, 1.0f, src.phase()) * area.getWidth();
            g.setColour (kWarn.withAlpha (0.35f));
            g.drawVerticalLine ((int) px, area.getY(), area.getBottom());
            g.setColour (kWarn);
            g.fillEllipse (px - 3.5f, mid - v * amp - 3.5f, 7.0f, 7.0f);
        }
        else
        {
            juce::Path p;
            for (int i = 0; i < kHist; ++i)
            {
                const float x = area.getX() + area.getWidth() * (float) i / (float) (kHist - 1);
                const float val = hist[(size_t) ((histPos + i) % kHist)];
                const float y = kind == Kind::Lfo ? mid - val * amp : area.getBottom() - juce::jlimit (0.0f, 1.0f, val) * area.getHeight();
                if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
            }
            if (kind == Kind::Env)
            {
                juce::Path fill (p);
                fill.lineTo (area.getRight(), area.getBottom());
                fill.lineTo (area.getX(), area.getBottom());
                fill.closeSubPath();
                g.setColour (kAccent.withAlpha (0.18f));
                g.fillPath (fill);
            }
            g.setColour (kAccent);
            g.strokePath (p, juce::PathStrokeType (1.5f));
            g.setColour (kWarn);
            const float y = kind == Kind::Lfo ? mid - v * amp : area.getBottom() - juce::jlimit (0.0f, 1.0f, v) * area.getHeight();
            g.fillEllipse (area.getRight() - 3.5f, y - 3.5f, 7.0f, 7.0f);
        }

        g.setFont (theme::bodyFont (10.5f));
        g.setColour (kText.withAlpha (0.7f));
        g.drawText (kind == Kind::Env ? juce::String (juce::roundToInt (v * 100.0f)) + " %" : juce::String (v, 2),
                    getLocalBounds().reduced (7, 2), juce::Justification::topRight);
        if (src.caption)
            g.drawText (src.caption(), getLocalBounds().reduced (7, 2), juce::Justification::topLeft);
    }

private:
    static constexpr int kHist = 96;
    Kind kind;
    Source src;
    std::array<float, kHist> hist {};
    int histPos = 0;
};

//==============================================================================
// Drawable curve table: click and drag to draw, right-click for shapes/tools.
class CurveEditor : public juce::Component
{
public:
    using Table = std::array<std::atomic<float>, sf::kCurvePoints>;

    CurveEditor (Table& t, std::function<float()> playPosFn, std::function<void()> editedFn)
        : table (t), playPos (std::move (playPosFn)), edited (std::move (editedFn)) {}

    void showMenu()
    {
        juce::PopupMenu m, shapes;
        const char* const* names = sf::curveShapeNames();
        for (int i = 0; names[i] != nullptr; ++i) shapes.addItem (100 + i, names[i]);
        m.addSubMenu ("Shapes", shapes);
        m.addSeparator();
        m.addItem (1, "Invert");
        m.addItem (2, "Reverse");
        m.addItem (3, "Smooth");
        m.addItem (4, "Randomise (stepped)");
        juce::Component::SafePointer<CurveEditor> safe (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [safe] (int r) { if (safe != nullptr && r != 0) safe->apply (r); });
    }

    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();
        g.setColour (kInset);
        g.fillRoundedRectangle (r, 5.0f);
        const auto a = r.reduced (4.0f);

        g.setColour (juce::Colours::white.withAlpha (0.06f));
        for (int i = 1; i < 8; ++i) g.drawVerticalLine ((int) (a.getX() + a.getWidth() * (float) i / 8.0f), a.getY(), a.getBottom());
        for (int i = 1; i < 4; ++i) g.drawHorizontalLine ((int) (a.getY() + a.getHeight() * (float) i / 4.0f), a.getX(), a.getRight());
        g.setColour (juce::Colours::white.withAlpha (0.22f));
        g.drawHorizontalLine ((int) a.getCentreY(), a.getX(), a.getRight());

        juce::Path line, fill;
        for (int i = 0; i < sf::kCurvePoints; ++i)
        {
            const float x = a.getX() + a.getWidth() * (float) i / (float) (sf::kCurvePoints - 1);
            const float y = a.getCentreY() - table[(size_t) i].load (std::memory_order_relaxed) * a.getHeight() * 0.5f;
            if (i == 0) { line.startNewSubPath (x, y); fill.startNewSubPath (x, a.getCentreY()); fill.lineTo (x, y); }
            else        { line.lineTo (x, y); fill.lineTo (x, y); }
        }
        fill.lineTo (a.getRight(), a.getCentreY());
        fill.closeSubPath();
        g.setColour (kAccent.withAlpha (0.16f));
        g.fillPath (fill);
        g.setColour (kAccent);
        g.strokePath (line, juce::PathStrokeType (1.8f));

        const float pos = playPos();
        if (pos >= 0.0f)
        {
            const float x = a.getX() + juce::jlimit (0.0f, 1.0f, pos) * a.getWidth();
            g.setColour (kWarn);
            g.drawVerticalLine ((int) x, a.getY(), a.getBottom());
        }

        g.setFont (theme::bodyFont (10.5f));
        g.setColour (kText.withAlpha (0.45f));
        g.drawText ("Draw with the mouse  |  right-click: shapes & tools  |  centre = neutral (unipolar slots: bottom = neutral)",
                    getLocalBounds().reduced (8, 4), juce::Justification::bottomLeft);
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu()) { showMenu(); return; }
        lastIdx = -1;
        paintAt (e.position);
    }
    void mouseDrag (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) paintAt (e.position); }
    void mouseUp (const juce::MouseEvent&) override { lastIdx = -1; if (edited) edited(); }

private:
    void paintAt (juce::Point<float> pt)
    {
        const auto a = getLocalBounds().toFloat().reduced (4.0f);
        const int idx = juce::jlimit (0, sf::kCurvePoints - 1, juce::roundToInt ((pt.x - a.getX()) / a.getWidth() * (float) (sf::kCurvePoints - 1)));
        float v = juce::jlimit (-1.0f, 1.0f, 1.0f - 2.0f * (pt.y - a.getY()) / a.getHeight());
        if (std::abs (v) < 0.03f) v = 0.0f;                       // magnetic centre line

        if (lastIdx < 0) table[(size_t) idx].store (v);
        else
        {
            const int lo = std::min (lastIdx, idx), hi = std::max (lastIdx, idx);
            for (int i = lo; i <= hi; ++i)
            {
                const float t = hi == lo ? 1.0f : (float) (i - lastIdx) / (float) (idx - lastIdx);
                table[(size_t) i].store (lastVal + t * (v - lastVal));
            }
        }
        lastIdx = idx; lastVal = v;
        repaint();
    }

    void apply (int id)
    {
        std::array<float, sf::kCurvePoints> v;
        for (int i = 0; i < sf::kCurvePoints; ++i) v[(size_t) i] = table[(size_t) i].load();

        if (id >= 100) for (int i = 0; i < sf::kCurvePoints; ++i) v[(size_t) i] = sf::curveShape (id - 100, (float) i / (float) (sf::kCurvePoints - 1));
        else if (id == 1) for (auto& x : v) x = -x;
        else if (id == 2) std::reverse (v.begin(), v.end());
        else if (id == 3)
        {
            auto o = v;
            for (int i = 0; i < sf::kCurvePoints; ++i)
            {
                float s = 0; int c = 0;
                for (int k = -3; k <= 3; ++k) { const int j = i + k; if (j >= 0 && j < sf::kCurvePoints) { s += o[(size_t) j]; ++c; } }
                v[(size_t) i] = s / (float) c;
            }
        }
        else if (id == 4)
        {
            juce::Random rnd;
            const int step = sf::kCurvePoints / 8;
            for (int i = 0; i < sf::kCurvePoints; i += step)
            {
                const float val = rnd.nextFloat() * 2.0f - 1.0f;
                for (int k = 0; k < step && i + k < sf::kCurvePoints; ++k) v[(size_t) (i + k)] = val;
            }
        }
        for (int i = 0; i < sf::kCurvePoints; ++i) table[(size_t) i].store (juce::jlimit (-1.0f, 1.0f, v[(size_t) i]));
        repaint();
        if (edited) edited();
    }

    Table& table;
    std::function<float()> playPos;
    std::function<void()> edited;
    int lastIdx = -1;
    float lastVal = 0.0f;
};
} // namespace sfui

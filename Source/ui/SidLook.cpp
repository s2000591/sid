#include "SidLook.h"

using namespace juce;
namespace ui = sd::ui;
using ui::palOf;
using ui::panelOf;

SidLook::SidLook() { refresh(); }

void SidLook::refresh()
{
    const auto& p = ui::base();
    const auto panel = panelOf (p);
    setColour (ResizableWindow::backgroundColourId, p.bg);
    setColour (TooltipWindow::backgroundColourId, p.bg.withAlpha (0.96f));
    setColour (TooltipWindow::textColourId, p.bright);
    setColour (TooltipWindow::outlineColourId, p.mid.withAlpha (0.7f));
    setColour (Slider::textBoxTextColourId, p.bright);
    setColour (Slider::textBoxOutlineColourId, p.dim);
    setColour (Slider::textBoxBackgroundColourId, p.bg);
    setColour (Label::textColourId, p.mid);
    setColour (Label::textWhenEditingColourId, p.bright);
    setColour (Label::backgroundWhenEditingColourId, p.bg);
    setColour (Label::outlineWhenEditingColourId, p.mid);
    setColour (TextEditor::textColourId, p.bright);
    setColour (TextEditor::backgroundColourId, p.bg);
    setColour (TextEditor::highlightColourId, p.mid.withAlpha (0.4f));
    setColour (TextEditor::highlightedTextColourId, p.bright);
    setColour (TextEditor::outlineColourId, p.dim);
    setColour (TextEditor::focusedOutlineColourId, p.mid);
    setColour (CaretComponent::caretColourId, p.bright);
    setColour (ComboBox::backgroundColourId, p.bg);
    setColour (ComboBox::outlineColourId, p.dim);
    setColour (ComboBox::textColourId, p.bright);
    setColour (ComboBox::arrowColourId, p.mid);
    setColour (PopupMenu::backgroundColourId, p.bg);
    setColour (PopupMenu::textColourId, p.mid);
    setColour (PopupMenu::highlightedBackgroundColourId, p.dim);
    setColour (PopupMenu::highlightedTextColourId, p.bright);
    setColour (PopupMenu::headerTextColourId, p.bright);
    setColour (TextButton::buttonColourId, panel);
    setColour (TextButton::buttonOnColourId, p.mid);
    setColour (TextButton::textColourOffId, p.mid);
    setColour (TextButton::textColourOnId, p.bg);
    setColour (ScrollBar::thumbColourId, p.dim);
}

Typeface::Ptr SidLook::getTypefaceForFont (const Font& f)
{
    if (f.getTypefaceName() == Font::getDefaultSansSerifFontName() || f.getTypefaceName() == Font::getDefaultMonospacedFontName())
        return ui::monoTypeface (f.isBold());
    return LookAndFeel_V4::getTypefaceForFont (f);
}

// Vektorinuppi (Vinegarista): ohut rengas, asteikon ruksit, arvo nupin sisällä
void SidLook::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float start, float end, Slider& s)
{
    const auto p = palOf (s);
    const auto b = Rectangle<int> (x, y, w, h).toFloat().reduced (2.0f);
    const float R = jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float ang = start + pos * (end - start);
    const float alpha = s.isEnabled() ? 1.0f : 0.35f;
    const bool bipolar = s.getMinimum() < 0 && s.getMaximum() > 0;
    const float from = bipolar ? (float) s.valueToProportionOfLength (0.0) : 0.0f;
    const float lo = jmin (from, pos), hi = jmax (from, pos);
    const bool glow = p.colored && s.isEnabled();
    const int n = 20;
    for (int i = 0; i <= n; ++i)
    {
        const float v = (float) i / (float) n, a = start + v * (end - start);
        const bool on = v >= lo - 1.0e-4f && v <= hi + 1.0e-4f && hi - lo > 1.0e-4f;
        const float r0 = R - 6.0f, r1 = (i % 5 == 0) ? R : R - 3.0f;
        const Line<float> ln (c.getPointOnCircumference (r0, a), c.getPointOnCircumference (r1, a));
        if (on && glow) { g.setColour (p.mid.withAlpha (0.22f)); g.drawLine (ln, 3.5f); }
        g.setColour ((on ? p.mid : p.dim).withMultipliedAlpha (alpha));
        g.drawLine (ln, on ? 1.4f : 1.0f);
    }
    const float rr = R - 9.5f;
    if (glow)
        for (int i = 3; i >= 1; --i)
        {
            g.setColour (p.mid.withAlpha (0.06f * (float) (4 - i)));
            g.drawEllipse (c.x - rr, c.y - rr, rr * 2, rr * 2, 1.0f + 2.2f * (float) i);
        }
    g.setColour ((s.isMouseOverOrDragging() ? p.bright : p.mid).withMultipliedAlpha (alpha));
    g.drawEllipse (c.x - rr, c.y - rr, rr * 2, rr * 2, 1.2f);
    const auto dot = c.getPointOnCircumference (rr, ang);
    if (glow) { g.setColour (p.bright.withAlpha (0.3f)); g.fillEllipse (Rectangle<float> (9.0f, 9.0f).withCentre (dot)); }
    g.setColour (p.bright.withMultipliedAlpha (alpha));
    g.fillEllipse (Rectangle<float> (5.5f, 5.5f).withCentre (dot));
    auto txt = s.getTextFromValue (s.getValue());
    String num = txt, unit;
    if (const int sp = txt.lastIndexOfChar (' '); sp > 0 && txt.substring (sp + 1).containsOnly ("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ%/"))
        { num = txt.substring (0, sp); unit = txt.substring (sp + 1); }
    const float tw = rr * 1.75f;
    auto fit = [&] (const String& t, float hgt, bool med)
    {
        auto f = ui::mono (hgt, med);
        while (f.getHeight() > 7.5f && GlyphArrangement::getStringWidth (f, t) > tw) f = ui::mono (f.getHeight() - 0.5f, med);
        return f;
    };
    g.setColour (p.bright.withMultipliedAlpha (alpha));
    g.setFont (fit (num, jmin (14.0f, rr * 0.6f), true));
    const float lineH = g.getCurrentFont().getHeight();
    g.drawText (num, Rectangle<float> (tw, lineH).withCentre ({ c.x, c.y - (unit.isEmpty() ? 0.0f : 4.5f) }), Justification::centred, false);
    if (unit.isNotEmpty())
    {
        g.setColour (p.mid.withMultipliedAlpha (alpha));
        g.setFont (ui::mono (10.0f));
        g.drawText (unit, Rectangle<float> (tw, 11.0f).withCentre ({ c.x, c.y + 8.0f }), Justification::centred, false);
    }
}

void SidLook::drawGroupComponentOutline (Graphics& g, int w, int h, const String& text, const Justification&, GroupComponent& gc)
{
    const auto p = palOf (gc);
    auto b = Rectangle<int> (0, 0, w, h).toFloat().reduced (4.0f).withTrimmedTop (3.0f);
    g.setColour (panelOf (p).withAlpha (ui::light() ? 0.5f : 0.35f));
    g.fillRoundedRectangle (b, 4.0f);
    ui::glowFrame (g, b, p.colored ? p.mid : p.dim, p.colored, 4.0f);
    g.setFont (ui::mono (12.5f, true));
    const int tw = GlyphArrangement::getStringWidthInt (g.getCurrentFont(), text) + 12;
    g.setColour (ui::base().bg);
    g.fillRect (12, 0, tw, 15);
    g.setColour (p.mid);
    g.drawText (text, 18, 0, tw, 15, Justification::centredLeft);
}

void SidLook::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& box)
{
    const auto p = palOf (box);
    const auto r = Rectangle<int> (w, h).toFloat().reduced (0.5f);
    g.setColour (p.bg);
    g.fillRoundedRectangle (r, 3.0f);
    g.setColour (box.hasKeyboardFocus (true) ? p.mid : p.dim);
    g.drawRoundedRectangle (r, 3.0f, 1.0f);
    Path arrow;
    const float ax = (float) w - 12.0f, ay = (float) h * 0.5f;
    arrow.addTriangle (ax - 4.0f, ay - 2.5f, ax + 4.0f, ay - 2.5f, ax, ay + 3.0f);
    g.setColour (p.mid.withAlpha (box.isEnabled() ? 1.0f : 0.4f));
    g.fillPath (arrow);
    box.setColour (ComboBox::textColourId, p.bright.withAlpha (box.isEnabled() ? 1.0f : 0.4f));
}

void SidLook::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
{
    const auto p = palOf (b);
    const auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = b.getToggleState();
    if (on && p.colored)
        for (int i = 2; i >= 1; --i) { g.setColour (p.mid.withAlpha (0.10f * (float) (3 - i))); g.drawRoundedRectangle (r, 3.0f, 1.0f + 2.5f * (float) i); }
    g.setColour (on ? p.mid : down ? p.dim : over ? panelOf (p).interpolatedWith (p.dim, 0.5f) : panelOf (p));
    g.fillRoundedRectangle (r, 3.0f);
    g.setColour (on || over ? p.mid : p.dim);
    g.drawRoundedRectangle (r, 3.0f, 1.0f);
    b.setColour (TextButton::textColourOffId, over ? p.bright : p.mid);
    b.setColour (TextButton::textColourOnId, p.bg);
}

void SidLook::fillTextEditorBackground (Graphics& g, int w, int h, TextEditor& e)
{
    g.setColour (palOf (e).bg);
    g.fillRoundedRectangle (Rectangle<int> (w, h).toFloat(), 3.0f);
}
void SidLook::drawTextEditorOutline (Graphics& g, int w, int h, TextEditor& e)
{
    const auto p = palOf (e);
    g.setColour (e.hasKeyboardFocus (true) ? p.mid : p.dim);
    g.drawRoundedRectangle (Rectangle<int> (w, h).toFloat().reduced (0.5f), 3.0f, 1.0f);
}

#include "Theme.h"
#include "CratedigFonts.h"

namespace cratedig
{
namespace
{
struct Typefaces
{
    juce::Typeface::Ptr medium = juce::Typeface::createSystemTypefaceFor (CratedigFonts::BarlowSemiCondensedMedium_ttf,
                                                                          CratedigFonts::BarlowSemiCondensedMedium_ttfSize);
    juce::Typeface::Ptr semibold = juce::Typeface::createSystemTypefaceFor (CratedigFonts::BarlowSemiCondensedSemiBold_ttf,
                                                                            CratedigFonts::BarlowSemiCondensedSemiBold_ttfSize);
};
} // namespace

juce::Colour instrumentColour (const Instrument i)
{
    switch (i)
    {
        case Instrument::drums: return juce::Colour { 0xffff8a3d };
        case Instrument::kick: return juce::Colour { 0xffff6b57 };
        case Instrument::snare: return juce::Colour { 0xffffb347 };
        case Instrument::clap: return juce::Colour { 0xffffd166 };
        case Instrument::hihat: return juce::Colour { 0xffe9e07a };
        case Instrument::cymbal: return juce::Colour { 0xffd8d0a0 };
        case Instrument::tom: return juce::Colour { 0xffff9f80 };
        case Instrument::percussion: return juce::Colour { 0xfff7a072 };
        case Instrument::bass808: return juce::Colour { 0xffc38bff };
        case Instrument::bass: return juce::Colour { 0xff9d8cff };
        case Instrument::vocals: return juce::Colour { 0xffff7eb6 };
        case Instrument::guitar: return juce::Colour { 0xff7fd18b };
        case Instrument::keys: return juce::Colour { 0xff6fc3ff };
        case Instrument::synth: return juce::Colour { 0xff5fd3c6 };
        case Instrument::strings: return juce::Colour { 0xff8fb8de };
        case Instrument::brass: return juce::Colour { 0xffe7c27d };
        case Instrument::bells: return juce::Colour { 0xffa8e6cf };
        case Instrument::fx: return juce::Colour { 0xff9be15d };
        case Instrument::other: return palette::muted;
    }
    return palette::muted;
}

juce::Font font (const float size, const Weight weight)
{
    const juce::SharedResourcePointer<Typefaces> faces;
    return juce::FontOptions (weight == Weight::semibold ? faces->semibold : faces->medium).withHeight (size);
}

Theme::Theme()
{
    using namespace palette;
    setColour (juce::ResizableWindow::backgroundColourId, ink);
    setColour (juce::TextEditor::backgroundColourId, raised);
    setColour (juce::TextEditor::textColourId, text);
    setColour (juce::TextEditor::highlightColourId, accent.withAlpha (0.35f));
    setColour (juce::TextEditor::highlightedTextColourId, text);
    setColour (juce::TextEditor::outlineColourId, line);
    setColour (juce::TextEditor::focusedOutlineColourId, accent);
    setColour (juce::CaretComponent::caretColourId, accent);
    setColour (juce::ListBox::backgroundColourId, ink);
    setColour (juce::ListBox::outlineColourId, juce::Colours::transparentBlack);
    setColour (juce::ScrollBar::thumbColourId, line);
    setColour (juce::PopupMenu::backgroundColourId, raised);
    setColour (juce::PopupMenu::textColourId, text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, line);
    setColour (juce::PopupMenu::highlightedTextColourId, text);
    setColour (juce::TooltipWindow::backgroundColourId, raised);
    setColour (juce::TooltipWindow::textColourId, text);
    setColour (juce::TooltipWindow::outlineColourId, line);
    setColour (juce::Slider::trackColourId, accent);
    setColour (juce::Slider::backgroundColourId, line);
    setColour (juce::Slider::thumbColourId, text);
    setColour (juce::AlertWindow::backgroundColourId, panel);
    setColour (juce::AlertWindow::textColourId, text);
    setColour (juce::TextButton::buttonColourId, raised);
    setColour (juce::TextButton::textColourOffId, text);
    setColour (juce::ResizableWindow::backgroundColourId, ink);
    setColour (juce::DocumentWindow::textColourId, text);
}

juce::Typeface::Ptr Theme::getTypefaceForFont (const juce::Font& f)
{
    const juce::SharedResourcePointer<Typefaces> faces;
    return f.isBold() ? faces->semibold : faces->medium;
}

void Theme::drawLinearSlider (juce::Graphics& g, const int x, const int y, const int width, const int height,
                              const float sliderPos, const float minSliderPos, const float maxSliderPos,
                              const juce::Slider::SliderStyle style, juce::Slider& slider)
{
    const auto area = juce::Rectangle<int> (x, y, width, height).toFloat();
    const auto cy = area.getCentreY();
    const auto track = slider.findColour (juce::Slider::trackColourId);

    g.setColour (palette::line);
    g.fillRoundedRectangle (area.getX(), cy - 2, area.getWidth(), 4, 2);

    const bool twoValue = style == juce::Slider::TwoValueHorizontal;
    const auto from = twoValue ? minSliderPos : area.getX();
    const auto to = twoValue ? maxSliderPos : sliderPos;
    g.setColour (track);
    g.fillRoundedRectangle (from, cy - 2, juce::jmax (0.0f, to - from), 4, 2);

    auto thumb = [&] (const float px)
    {
        g.setColour (palette::text);
        g.fillEllipse (px - 7, cy - 7, 14, 14);
        g.setColour (track);
        g.drawEllipse (px - 7, cy - 7, 14, 14, 2);
    };
    if (twoValue)
    {
        thumb (minSliderPos);
        thumb (maxSliderPos);
    }
    else
        thumb (sliderPos);
}

void Theme::drawScrollbar (juce::Graphics& g, juce::ScrollBar&, const int x, const int y, const int width,
                           const int height, const bool vertical, const int thumbStart, const int thumbSize,
                           const bool over, const bool down)
{
    auto thumb = vertical ? juce::Rectangle<int> (x, thumbStart, width, thumbSize)
                          : juce::Rectangle<int> (thumbStart, y, thumbSize, height);
    g.setColour (over || down ? palette::faint : palette::line);
    g.fillRoundedRectangle (thumb.toFloat().reduced (3, 2), 3);
}

void Theme::fillTextEditorBackground (juce::Graphics& g, const int width, const int height, juce::TextEditor& editor)
{
    g.setColour (editor.findColour (juce::TextEditor::backgroundColourId));
    g.fillRoundedRectangle (0, 0, (float) width, (float) height, (float) height / 2);
}

void Theme::drawTextEditorOutline (juce::Graphics& g, const int width, const int height, juce::TextEditor& editor)
{
    const auto focused = editor.hasKeyboardFocus (true);
    g.setColour (editor.findColour (focused ? juce::TextEditor::focusedOutlineColourId : juce::TextEditor::outlineColourId));
    g.drawRoundedRectangle (0.5f, 0.5f, (float) width - 1, (float) height - 1, (float) height / 2 - 0.5f, focused ? 1.5f : 1);
}

Chip::Chip (const juce::String& label, const juce::Colour colour)
    : juce::Button (label), tint (colour)
{
    setClickingTogglesState (true);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void Chip::setCount (const int n)
{
    if (n != count)
    {
        count = n;
        repaint();
    }
}

int Chip::idealWidth() const
{
    auto w = juce::GlyphArrangement::getStringWidthInt (font (14, Weight::semibold), getButtonText()) + 24;
    if (count >= 0)
        w += juce::GlyphArrangement::getStringWidthInt (font (12), juce::String (count)) + 7;
    return w;
}

void Chip::paintButton (juce::Graphics& g, const bool highlighted, const bool down)
{
    const auto area = getLocalBounds().toFloat().reduced (0.5f);
    const auto radius = area.getHeight() / 2;
    const bool on = getToggleState();
    const bool empty = count == 0 && ! on;

    g.setColour (on ? tint.withAlpha (0.18f) : (highlighted ? palette::raised : palette::panel));
    g.fillRoundedRectangle (area, radius);
    g.setColour (on ? tint : (highlighted ? palette::faint : palette::line));
    g.drawRoundedRectangle (area, radius, on ? 1.4f : 1.0f);

    auto inner = getLocalBounds().reduced (12, 0);
    if (down)
        inner.translate (0, 1);
    if (count >= 0)
    {
        const auto number = juce::String (count);
        const auto w = juce::GlyphArrangement::getStringWidthInt (font (12), number);
        g.setFont (font (12));
        g.setColour (on ? tint : palette::faint);
        g.drawText (number, inner.removeFromRight (w), juce::Justification::centredRight);
        inner.removeFromRight (7);
    }
    g.setFont (font (14, Weight::semibold));
    g.setColour (on ? palette::text : (empty ? palette::faint : palette::muted.brighter (highlighted ? 0.4f : 0.0f)));
    g.drawText (getButtonText(), inner, juce::Justification::centredLeft);
}
} // namespace cratedig

namespace cratedig
{
void drawLogo (juce::Graphics& g, const juce::Rectangle<float> square)
{
    const auto u = juce::jmin (square.getWidth(), square.getHeight()) / 32;
    const auto disc = juce::Rectangle<float> (22 * u, 22 * u).withCentre ({ square.getCentreX(), square.getY() + 14 * u });
    g.setColour (palette::accent);
    g.fillEllipse (disc);
    g.setColour (palette::ink);
    g.drawEllipse (disc.reduced (4.5f * u), 0.8f * u);
    g.drawEllipse (disc.reduced (7.5f * u), 0.8f * u);
    g.fillEllipse (disc.withSizeKeepingCentre (4 * u, 4 * u));

    // A crate of three slats, the top one hiding the record's lower half.
    const auto crate = juce::Rectangle<float> (disc.getX() - 3 * u, disc.getCentreY() + 1 * u, disc.getWidth() + 6 * u, 13 * u);
    g.setColour (palette::text);
    g.fillRoundedRectangle (crate, 2.2f * u);
    g.setColour (palette::ink);
    for (int slat = 1; slat <= 2; ++slat)
        g.fillRect (crate.getX(), crate.getY() + (float) slat * 4.3f * u - 0.6f * u, crate.getWidth(), 1.2f * u);
    g.setColour (palette::accent);
    g.fillRoundedRectangle (crate.withSizeKeepingCentre (5 * u, 1.6f * u), 0.8f * u);   // a label on the middle slat
}

juce::Image appIcon (const int size)
{
    juce::Image image (juce::Image::ARGB, size, size, true);
    juce::Graphics g (image);
    const auto tile = image.getBounds().toFloat().reduced ((float) size * 0.04f);
    g.setGradientFill (juce::ColourGradient (palette::raised, tile.getTopLeft(), palette::ink, tile.getBottomRight(), false));
    g.fillRoundedRectangle (tile, (float) size * 0.2f);
    g.setColour (palette::line);
    g.drawRoundedRectangle (tile.reduced ((float) size * 0.004f), (float) size * 0.2f, (float) size * 0.008f);
    drawLogo (g, tile.reduced (tile.getWidth() * 0.15f));
    return image;
}
} // namespace cratedig

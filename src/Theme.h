#pragma once

#include "Sample.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace cratedig
{
namespace palette
{
const juce::Colour ink { 0xff0e0f12 };       // window
const juce::Colour panel { 0xff15171c };     // sidebar, player
const juce::Colour raised { 0xff1d2027 };    // controls, hovered rows
const juce::Colour line { 0xff2a2e37 };
const juce::Colour text { 0xffeceae4 };
const juce::Colour muted { 0xff8d929e };
const juce::Colour faint { 0xff5a5f6b };
const juce::Colour accent { 0xffffa23a };    // amber: selection, playing
const juce::Colour keyTint { 0xff5fd3c6 };   // teal: musical key
const juce::Colour tempoTint { 0xffb69cff }; // violet: tempo
} // namespace palette

juce::Colour instrumentColour (Instrument);

// The logo, a record in a crate, drawn to fit a square.
void drawLogo (juce::Graphics&, juce::Rectangle<float> square);

// The app icon: the logo on a dark rounded tile.
juce::Image appIcon (int size);

enum class Weight { medium, semibold };
juce::Font font (float size, Weight = Weight::medium);

class Theme : public juce::LookAndFeel_V4
{
public:
    Theme();

    juce::Typeface::Ptr getTypefaceForFont (const juce::Font&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int width, int height, float sliderPos, float minSliderPos,
                           float maxSliderPos, juce::Slider::SliderStyle, juce::Slider&) override;
    int getSliderThumbRadius (juce::Slider&) override { return 7; }
    void drawScrollbar (juce::Graphics&, juce::ScrollBar&, int x, int y, int width, int height, bool isScrollbarVertical,
                        int thumbStartPosition, int thumbSize, bool isMouseOver, bool isMouseDown) override;
    int getDefaultScrollbarWidth() override { return 10; }
    void fillTextEditorBackground (juce::Graphics&, int width, int height, juce::TextEditor&) override;
    void drawTextEditorOutline (juce::Graphics&, int width, int height, juce::TextEditor&) override;
    juce::Font getPopupMenuFont() override { return font (15); }
};

// A rounded toggle used for every filter: instruments, type, key mode, and the small action buttons.
class Chip : public juce::Button
{
public:
    explicit Chip (const juce::String& label, juce::Colour tint = palette::accent);

    void setCount (int);
    void setTint (juce::Colour c) { tint = c; repaint(); }
    int idealWidth() const;

private:
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;

    juce::Colour tint;
    int count = -1;
};
} // namespace cratedig

#pragma once

#include "PluginProcessor.h"
#include "Theme.h"

#include <map>
#include <list>
#include <random>

namespace cratedig
{
// Waveform overviews, read in the background for the rows on screen.
class Waveforms : private juce::ChangeListener
{
public:
    explicit Waveforms (std::function<void()> onUpdate);
    ~Waveforms() override;

    void draw (juce::Graphics&, const juce::String& path, juce::Rectangle<float>, juce::Colour, double progress = -1);
    double length (const juce::String& path);

private:
    juce::AudioThumbnail& get (const juce::String& path);
    void changeListenerCallback (juce::ChangeBroadcaster*) override { onUpdate(); }

    std::function<void()> onUpdate;
    juce::AudioFormatManager formats;
    juce::AudioThumbnailCache cache { 600 };
    std::map<juce::String, std::unique_ptr<juce::AudioThumbnail>> thumbnails;
    std::list<juce::String> recent;   // least recently drawn last
};

// One octave of piano keys to pick the tonic.
class KeyPicker : public juce::Component
{
public:
    std::function<void (int)> onChange;
    void setTonic (int);
    int tonic() const { return selected; }

private:
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    int keyAt (juce::Point<float>) const;
    juce::Rectangle<float> keyBounds (int pitch) const;

    int selected = -1, hovered = -1;
};

class Editor;

class FolderList : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit FolderList (Editor& e) : owner (e) {}
    int idealHeight() const;

private:
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;

    Editor& owner;
    int hovered = -1;
};

// The FOLDERS title, which shows or hides the folder list under it.
class FolderHeader : public juce::Button
{
public:
    explicit FolderHeader (Editor& e);

private:
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;
    Editor& owner;
};

class NavItem : public juce::Button
{
public:
    NavItem (const juce::String& label, juce::String glyph);
    void setCount (int);

private:
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;
    juce::String glyph;
    int count = 0;
};

class ColumnHeader : public juce::Component
{
public:
    explicit ColumnHeader (Editor& e) : owner (e) {}

private:
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    Editor& owner;
};

class PlayerBar : public juce::Component
{
public:
    explicit PlayerBar (Editor& e);
    void resized() override;

private:
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    juce::Rectangle<int> playButton() const;
    juce::Rectangle<int> waveArea() const;

    Editor& owner;
    juce::Slider volume;
    bool dragging = false;
};

enum class Sort { none, name, instrument, kind, key, bpm, shuffled };

class Editor : public juce::AudioProcessorEditor,
               private juce::ListBoxModel,
               private juce::ChangeListener,
               private juce::Timer
{
public:
    explicit Editor (Processor&);
    ~Editor() override;

    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;

    // For the pieces of the window.
    Processor& processor;
    Library& library;
    Waveforms waveforms;
    const Sample* current() const;   // the selected sound
    void togglePlayback();
    void dragOut (const Sample&);
    void chooseFolder();
    void setSort (Sort, bool descending = false);
    void clickColumn (Sort);   // ascending, then descending, then unsorted
    Sort sortOrder() const { return (Sort) processor.sort; }
    bool sortDescending() const { return processor.sortDescending; }
    void refresh();

    struct Columns
    {
        juce::Rectangle<int> play, wave, name, instrument, kind, key, bpm, star;
    };
    Columns columns (juce::Rectangle<int> row) const;

    // A row of the results list.
    struct Row : public juce::Component
    {
        explicit Row (Editor& e) : owner (e) {}
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseEnter (const juce::MouseEvent&) override { repaint(); }
        void mouseExit (const juce::MouseEvent&) override { repaint(); }
        Editor& owner;
        int row = -1;
        bool dragging = false;
    };

private:
    int getNumRows() override { return (int) visible.size(); }
    void paintListBoxItem (int, juce::Graphics&, int, int, bool) override {}
    juce::Component* refreshComponentForRow (int row, bool selected, juce::Component* existing) override;
    void selectedRowsChanged (int row) override;
    void changeListenerCallback (juce::ChangeBroadcaster*) override { refresh(); }
    void timerCallback() override;

    void play (const Sample&);
    void showMenu (const Sample&);
    void editTempo (const juce::String& path, int bpm);
    void syncControls();
    void layoutChips (juce::Rectangle<int> area);
    juce::Rectangle<int> listArea() const;

    Theme theme;
    juce::TooltipWindow tooltips { this, 600 };
    Samples all;
    std::vector<int> visible;
    bool restoringSelection = false;
    bool wasPlaying = false;
    juce::Random shuffleSeed;
    std::unique_ptr<juce::FileChooser> chooser;
    std::unique_ptr<juce::AlertWindow> tempoDialog;

    NavItem allSounds { "All sounds", "all" }, oneShots { "One-shots", "oneshot" }, loops { "Loops", "loop" },
        favorites { "Favorites", "star" };
    FolderHeader folderHeader { *this };
    FolderList folderList { *this };
    Chip addFolder { "+  Add folder" }, rescan { "Rescan" }, addFirstFolder { "+  Add a sample folder" };

    juce::TextEditor search;
    Chip shuffle { "Shuffle" }, clear { "Clear filters" };
    juce::OwnedArray<Chip> instrumentChips;
    KeyPicker keyPicker;
    Chip major { "Major", palette::keyTint }, minor { "Minor", palette::keyTint };
    juce::Slider tempo { juce::Slider::TwoValueHorizontal, juce::Slider::NoTextBox };
    Chip projectTempo { "Project", palette::tempoTint };
    ColumnHeader header { *this };
    juce::ListBox list { "Sounds", this };
    PlayerBar player { *this };
    int chipsBottom = 0;
    int playingRow = -1;
};
} // namespace cratedig

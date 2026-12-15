#include "PluginEditor.h"

namespace cratedig
{
namespace
{
constexpr int sidebarWidth = 236, topBarHeight = 64, playerHeight = 92, rowHeight = 54, headerHeight = 30;
constexpr int tempoMin = 50, tempoMax = 200;

juce::Path star (const juce::Rectangle<float> area)
{
    juce::Path p;
    const auto r = juce::jmin (area.getWidth(), area.getHeight()) / 2;
    p.addStar (area.getCentre(), 5, r * 0.45f, r, 0);
    return p;
}

juce::Path playTriangle (const juce::Rectangle<float> area)
{
    juce::Path p;
    const auto r = area.getWidth() / 2;
    const auto c = area.getCentre();
    p.addTriangle (c.x - r * 0.38f, c.y - r * 0.5f, c.x - r * 0.38f, c.y + r * 0.5f, c.x + r * 0.52f, c.y);
    return p;
}

void drawPlayButton (juce::Graphics& g, const juce::Rectangle<float> area, const bool playing, const bool hot)
{
    if (playing)
    {
        g.setColour (palette::accent);
        g.fillEllipse (area);
        g.setColour (palette::ink);
        g.fillRoundedRectangle (area.withSizeKeepingCentre (area.getWidth() * 0.32f, area.getWidth() * 0.32f), 1.5f);
        return;
    }
    g.setColour (hot ? palette::text : palette::faint);
    g.drawEllipse (area.reduced (0.75f), 1.5f);
    g.fillPath (playTriangle (area));
}

juce::Rectangle<float> drawPill (juce::Graphics& g, juce::Rectangle<float> area, const juce::String& text, const juce::Colour colour)
{
    const auto f = font (13, Weight::semibold);
    area = area.withWidth (juce::jmin (area.getWidth(), (float) juce::GlyphArrangement::getStringWidthInt (f, text) + 18));
    g.setColour (colour.withAlpha (0.14f));
    g.fillRoundedRectangle (area, area.getHeight() / 2);
    g.setColour (colour);
    g.setFont (f);
    g.drawText (text, area, juce::Justification::centred);
    return area;
}

// The small dot after a value the user set by hand.
void drawEditedMark (juce::Graphics& g, const float x, const float centreY)
{
    g.setColour (palette::accent);
    g.fillEllipse (x, centreY - 2, 4, 4);
}

juce::String kindName (const Kind k) { return k == Kind::loop ? "Loop" : "One-shot"; }

void tidyFolder (juce::Graphics& g, juce::Rectangle<float> r, const juce::Colour c)
{
    juce::Path p;
    r = r.withSizeKeepingCentre (14, 11);
    p.startNewSubPath (r.getX(), r.getBottom());
    p.lineTo (r.getX(), r.getY());
    p.lineTo (r.getX() + 5, r.getY());
    p.lineTo (r.getX() + 6.5f, r.getY() + 2);
    p.lineTo (r.getRight(), r.getY() + 2);
    p.lineTo (r.getRight(), r.getBottom());
    p.closeSubPath();
    g.setColour (c);
    g.strokePath (p, juce::PathStrokeType (1.3f, juce::PathStrokeType::curved));
}

} // namespace

// ---------------------------------------------------------------------------------------------

Waveforms::Waveforms (std::function<void()> update) : onUpdate (std::move (update))
{
    formats.registerBasicFormats();
}

Waveforms::~Waveforms()
{
    for (auto& [path, t] : thumbnails)
        t->removeChangeListener (this);
}

juce::AudioThumbnail& Waveforms::get (const juce::String& path)
{
    recent.remove (path);
    recent.push_front (path);
    auto& slot = thumbnails[path];
    if (slot == nullptr)
    {
        slot = std::make_unique<juce::AudioThumbnail> (256, formats, cache);
        slot->setSource (new juce::FileInputSource (juce::File (path)));
        slot->addChangeListener (this);
    }
    while (recent.size() > 300)
    {
        thumbnails[recent.back()]->removeChangeListener (this);
        thumbnails.erase (recent.back());
        recent.pop_back();
    }
    return *thumbnails[path];
}

double Waveforms::length (const juce::String& path) { return get (path).getTotalLength(); }

void Waveforms::draw (juce::Graphics& g, const juce::String& path, const juce::Rectangle<float> area,
                      const juce::Colour colour, const double progress)
{
    auto& t = get (path);
    const auto length = t.getTotalLength();
    if (length <= 0)
    {
        g.setColour (palette::line);
        g.fillRect (area.withSizeKeepingCentre (area.getWidth(), 1));
        return;
    }
    const auto peak = t.getApproximatePeak();
    const auto zoom = peak > 0.001f ? juce::jmin (8.0f, 0.95f / peak) : 1.0f;
    const auto bounds = area.toNearestInt();

    g.setColour (progress >= 0 ? colour.withAlpha (0.35f) : colour.withAlpha (0.8f));
    t.drawChannel (g, bounds, 0, length, 0, zoom);
    if (progress >= 0)
    {
        juce::Graphics::ScopedSaveState save (g);
        g.reduceClipRegion (bounds.withWidth ((int) std::round (bounds.getWidth() * juce::jlimit (0.0, 1.0, progress))));
        g.setColour (colour);
        t.drawChannel (g, bounds, 0, length, 0, zoom);
    }
}

// ---------------------------------------------------------------------------------------------

namespace
{
constexpr int whitePitches[] { 0, 2, 4, 5, 7, 9, 11 };
constexpr int blackPitches[] { 1, 3, 6, 8, 10 };
bool isBlack (const int pitch) { return pitch == 1 || pitch == 3 || pitch == 6 || pitch == 8 || pitch == 10; }
} // namespace

void KeyPicker::setTonic (const int t)
{
    selected = t;
    repaint();
}

juce::Rectangle<float> KeyPicker::keyBounds (const int pitch) const
{
    const auto area = getLocalBounds().toFloat().reduced (0.5f);
    const auto w = area.getWidth() / 7;
    if (! isBlack (pitch))
    {
        const auto index = (int) (std::find (std::begin (whitePitches), std::end (whitePitches), pitch) - std::begin (whitePitches));
        return { area.getX() + w * (float) index, area.getY(), w, area.getHeight() };
    }
    const auto leftWhite = pitch < 5 ? (pitch - 1) / 2 : (pitch - 6) / 2 + 3;
    return { area.getX() + w * ((float) leftWhite + 1) - w * 0.32f, area.getY(), w * 0.64f, area.getHeight() * 0.58f };
}

int KeyPicker::keyAt (const juce::Point<float> p) const
{
    for (auto pitch : blackPitches)
        if (keyBounds (pitch).contains (p))
            return pitch;
    for (auto pitch : whitePitches)
        if (keyBounds (pitch).contains (p))
            return pitch;
    return -1;
}

void KeyPicker::paint (juce::Graphics& g)
{
    for (auto pitch : whitePitches)
    {
        auto r = keyBounds (pitch).reduced (1, 0);
        const bool on = pitch == selected;
        g.setColour (on ? palette::keyTint : (pitch == hovered ? juce::Colour (0xffd9dbe0) : juce::Colour (0xffb9bcc4)));
        g.fillRoundedRectangle (r, 3);
        g.setColour (palette::ink.withAlpha (on ? 0.9f : 0.55f));
        g.setFont (font (11, Weight::semibold));
        g.drawText (pitchName (pitch), r.removeFromBottom (16), juce::Justification::centred);
    }
    for (auto pitch : blackPitches)
    {
        const auto r = keyBounds (pitch);
        const bool on = pitch == selected;
        g.setColour (palette::ink);
        g.fillRoundedRectangle (r.expanded (1, 0), 3);
        g.setColour (on ? palette::keyTint : (pitch == hovered ? palette::line.brighter (0.3f) : juce::Colour (0xff23262d)));
        g.fillRoundedRectangle (r.reduced (1, 0).withTrimmedBottom (1), 2.5f);
    }
}

void KeyPicker::mouseMove (const juce::MouseEvent& e)
{
    if (const auto k = keyAt (e.position); k != hovered)
    {
        hovered = k;
        repaint();
    }
}

void KeyPicker::mouseExit (const juce::MouseEvent&)
{
    hovered = -1;
    repaint();
}

void KeyPicker::mouseDown (const juce::MouseEvent& e)
{
    const auto k = keyAt (e.position);
    setTonic (k == selected ? -1 : k);
    if (onChange)
        onChange (selected);
}

// ---------------------------------------------------------------------------------------------

int FolderList::idealHeight() const { return juce::jmax (1, owner.library.folders().size()) * 30; }

void FolderList::paint (juce::Graphics& g)
{
    const auto folders = owner.library.folders();
    if (folders.isEmpty())
    {
        g.setColour (palette::faint);
        g.setFont (font (14));
        g.drawText ("No folders yet", getLocalBounds().withTrimmedLeft (16), juce::Justification::centredLeft);
        return;
    }
    for (int i = 0; i < folders.size(); ++i)
    {
        auto r = juce::Rectangle<int> (0, i * 30, getWidth(), 30);
        if (i == hovered)
        {
            g.setColour (palette::raised);
            g.fillRoundedRectangle (r.toFloat().reduced (8, 2), 6);
        }
        r.removeFromLeft (16);
        tidyFolder (g, r.removeFromLeft (18).toFloat(), folders[i].isDirectory() ? palette::muted : juce::Colour (0xffff6b57));
        r.removeFromLeft (8);
        if (i == hovered)
        {
            g.setColour (palette::muted);
            g.setFont (font (18));
            g.drawText (juce::String::fromUTF8 ("\xc3\x97"), r.removeFromRight (34), juce::Justification::centred);
        }
        g.setColour (palette::text.withAlpha (0.85f));
        g.setFont (font (14));
        g.drawText (folders[i].getFileName(), r.withTrimmedRight (6), juce::Justification::centredLeft, true);
    }
}

void FolderList::mouseMove (const juce::MouseEvent& e)
{
    const auto folders = owner.library.folders();
    const auto i = e.y / 30;
    const auto next = i < folders.size() ? i : -1;
    if (next != hovered)
    {
        hovered = next;
        setTooltip (next >= 0 ? folders[next].getFullPathName() + "\nClick x to remove it from Cratedig. Files stay where they are." : juce::String());
        repaint();
    }
}

void FolderList::mouseExit (const juce::MouseEvent&)
{
    hovered = -1;
    repaint();
}

void FolderList::mouseDown (const juce::MouseEvent& e)
{
    const auto folders = owner.library.folders();
    const auto i = e.y / 30;
    if (i >= folders.size())
        return;
    if (e.x > getWidth() - 34 || e.mods.isPopupMenu())
    {
        hovered = -1;
        owner.library.removeFolder (folders[i]);
        getParentComponent()->resized();
    }
    else
        folders[i].revealToUser();
}

// ---------------------------------------------------------------------------------------------

FolderHeader::FolderHeader (Editor& e) : juce::Button ("Folders"), owner (e)
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void FolderHeader::paintButton (juce::Graphics& g, const bool highlighted, bool)
{
    auto r = getLocalBounds().reduced (8, 0);
    if (highlighted)
    {
        g.setColour (palette::raised.withAlpha (0.6f));
        g.fillRoundedRectangle (r.toFloat(), 6);
    }
    r.removeFromLeft (16);
    const auto title = font (11.5f, Weight::semibold).withExtraKerningFactor (0.08f);
    g.setFont (title);
    g.setColour (highlighted ? palette::muted : palette::faint);
    g.drawText ("FOLDERS", r, juce::Justification::centredLeft);
    r.removeFromLeft (juce::GlyphArrangement::getStringWidthInt (title, "FOLDERS") + 8);

    if (const auto count = owner.library.folders().size(); count > 0)
    {
        g.setFont (font (12, Weight::semibold));
        g.drawText (juce::String (count), r, juce::Justification::centredLeft);
    }

    // Points right when closed, down when open.
    const auto c = r.removeFromRight (30).toFloat().getCentre();
    juce::Path chevron;
    chevron.startNewSubPath (-2.5f, -4.5f);
    chevron.lineTo (2.0f, 0.0f);
    chevron.lineTo (-2.5f, 4.5f);
    chevron.applyTransform (juce::AffineTransform::rotation (getToggleState() ? juce::MathConstants<float>::halfPi : 0.0f).translated (c));
    g.strokePath (chevron, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

// ---------------------------------------------------------------------------------------------

NavItem::NavItem (const juce::String& label, juce::String g) : juce::Button (label), glyph (std::move (g))
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void NavItem::setCount (const int n)
{
    if (n != count)
    {
        count = n;
        repaint();
    }
}

void NavItem::paintButton (juce::Graphics& g, const bool highlighted, bool)
{
    const bool on = getToggleState();
    auto r = getLocalBounds().reduced (8, 2);
    if (on || highlighted)
    {
        g.setColour (on ? palette::raised : palette::raised.withAlpha (0.6f));
        g.fillRoundedRectangle (r.toFloat(), 7);
    }
    if (on)
    {
        g.setColour (palette::accent);
        g.fillRoundedRectangle (r.getX() + 0.0f, r.getCentreY() - 8.0f, 3, 16, 1.5f);
    }
    r.removeFromLeft (10);
    const auto icon = r.removeFromLeft (18).toFloat().withSizeKeepingCentre (14, 14);
    const auto tint = on ? palette::accent : palette::muted;
    g.setColour (tint);
    if (glyph == "star")
        g.fillPath (star (icon));
    else if (glyph == "loop")
    {
        juce::Path p;
        p.addCentredArc (icon.getCentreX(), icon.getCentreY(), 6, 6, 0, 0.6f, juce::MathConstants<float>::twoPi + 0.1f, true);
        g.strokePath (p, juce::PathStrokeType (1.6f));
        g.fillEllipse (icon.getCentreX() + 2.5f, icon.getY() - 0.5f, 4, 4);
    }
    else if (glyph == "oneshot")
    {
        g.fillRect (icon.getX() + 1, icon.getCentreY() - 0.75f, 12.0f, 1.5f);
        g.fillRect (icon.getX() + 3, icon.getY() + 1, 1.6f, 12.0f);
    }
    else
        for (int i = 0; i < 4; ++i)
            g.fillRoundedRectangle (icon.getX() + (float) i * 3.7f, icon.getBottom() - (float) (4 + (i * 5) % 11),
                                    2.2f, (float) (4 + (i * 5) % 11), 1);
    r.removeFromLeft (8);
    g.setFont (font (11.5f));
    g.setColour (palette::faint);
    g.drawText (juce::String (count), r.removeFromRight (40).withTrimmedRight (6), juce::Justification::centredRight);
    g.setFont (font (15, on ? Weight::semibold : Weight::medium));
    g.setColour (on ? palette::text : palette::text.withAlpha (highlighted ? 0.9f : 0.7f));
    g.drawText (getButtonText(), r, juce::Justification::centredLeft);
}

// ---------------------------------------------------------------------------------------------

void ColumnHeader::paint (juce::Graphics& g)
{
    const auto c = owner.columns (getLocalBounds());
    const auto sort = owner.sortOrder();
    g.setFont (font (11.5f, Weight::semibold));
    auto label = [&] (juce::Rectangle<int> r, const char* text, Sort s)
    {
        const bool on = sort == s;
        const auto arrow = owner.sortDescending() ? " \xe2\x86\x91" : " \xe2\x86\x93";
        g.setColour (on ? palette::accent : palette::faint);
        g.drawText (juce::String (text) + (on ? juce::String::fromUTF8 (arrow) : juce::String()), r,
                    juce::Justification::centredLeft);
    };
    label (c.name, "SOUND", Sort::name);
    label (c.instrument, "INSTRUMENT", Sort::instrument);
    label (c.kind, "TYPE", Sort::kind);
    label (c.key, "KEY", Sort::key);
    label (c.bpm, "BPM", Sort::bpm);
    g.setColour (palette::line);
    g.fillRect (getLocalBounds().removeFromBottom (1));
}

void ColumnHeader::mouseDown (const juce::MouseEvent& e)
{
    const auto c = owner.columns (getLocalBounds());
    if (c.name.contains (e.getPosition()) || c.wave.contains (e.getPosition())) owner.clickColumn (Sort::name);
    else if (c.instrument.contains (e.getPosition())) owner.clickColumn (Sort::instrument);
    else if (c.kind.contains (e.getPosition())) owner.clickColumn (Sort::kind);
    else if (c.key.contains (e.getPosition())) owner.clickColumn (Sort::key);
    else if (c.bpm.contains (e.getPosition())) owner.clickColumn (Sort::bpm);
}

// ---------------------------------------------------------------------------------------------

PlayerBar::PlayerBar (Editor& e) : owner (e)
{
    volume.setSliderStyle (juce::Slider::LinearHorizontal);
    volume.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    volume.setRange (0, 1);
    volume.setValue (owner.processor.volume.load(), juce::dontSendNotification);
    volume.setDoubleClickReturnValue (true, 0.8);
    volume.setTooltip ("Preview volume");
    volume.onValueChange = [this] { owner.processor.volume = (float) volume.getValue(); };
    addAndMakeVisible (volume);
}

juce::Rectangle<int> PlayerBar::playButton() const { return { 22, getHeight() / 2 - 22, 44, 44 }; }

juce::Rectangle<int> PlayerBar::waveArea() const
{
    return getLocalBounds().withTrimmedLeft (sidebarWidth + 150).withTrimmedRight (190).reduced (0, 16);
}

void PlayerBar::resized()
{
    volume.setBounds (getWidth() - 150, getHeight() / 2 - 10, 126, 20);
}

void PlayerBar::paint (juce::Graphics& g)
{
    g.fillAll (palette::panel);
    g.setColour (palette::line);
    g.fillRect (0, 0, getWidth(), 1);

    const auto* s = owner.current();
    const auto& preview = owner.processor.preview;
    const bool playing = s != nullptr && preview.isPlaying() && preview.currentFile().getFullPathName() == s->path;
    drawPlayButton (g, playButton().toFloat(), playing, s != nullptr);

    // Speaker glyph by the volume slider.
    {
        const auto v = volume.getBounds().toFloat();
        const auto c = juce::Point<float> (v.getX() - 14, v.getCentreY());
        juce::Path p;
        p.startNewSubPath (c.x - 7, c.y - 3);
        p.lineTo (c.x - 4, c.y - 3);
        p.lineTo (c.x, c.y - 7);
        p.lineTo (c.x, c.y + 7);
        p.lineTo (c.x - 4, c.y + 3);
        p.lineTo (c.x - 7, c.y + 3);
        p.closeSubPath();
        g.setColour (palette::muted);
        g.fillPath (p);
    }

    if (s == nullptr)
    {
        g.setColour (palette::faint);
        g.setFont (font (15));
        g.drawText ("Pick a sound to hear it. Arrow keys step through the list, space plays and stops.",
                    getLocalBounds().withTrimmedLeft (84).withTrimmedRight (200), juce::Justification::centredLeft);
        return;
    }

    auto info = juce::Rectangle<int> (84, 14, sidebarWidth + 140 - 84, getHeight() - 28);
    g.setColour (palette::text);
    g.setFont (font (16, Weight::semibold));
    g.drawText (s->name, info.removeFromTop (22), juce::Justification::centredLeft, true);
    g.setColour (palette::muted);
    g.setFont (font (13));
    g.drawText (s->pack, info.removeFromTop (18), juce::Justification::centredLeft, true);
    info.removeFromTop (4);
    auto pills = info.removeFromTop (22).toFloat();
    auto pill = [&] (const juce::String& text, juce::Colour colour)
    {
        if (text.isEmpty())
            return;
        const auto w = (float) juce::GlyphArrangement::getStringWidthInt (font (13, Weight::semibold), text) + 18;
        drawPill (g, pills.removeFromLeft (w), text, colour);
        pills.removeFromLeft (6);
    };
    pill (instrumentName (s->instrument), instrumentColour (s->instrument));
    pill (s->key.toString(), palette::keyTint);
    pill (s->bpm > 0 ? juce::String (s->bpm) + " BPM" : juce::String(), palette::tempoTint);

    const auto wave = waveArea();
    const auto length = owner.waveforms.length (s->path);
    const auto progress = playing && length > 0 ? std::fmod (preview.position(), length) / length : 0.0;
    owner.waveforms.draw (g, s->path, wave.toFloat(), instrumentColour (s->instrument), progress);
    g.setColour (palette::faint);
    g.setFont (font (12));
    g.drawText (length > 0 ? juce::String (length, 2) + " s" : juce::String(), wave.withTrimmedTop (-14).removeFromTop (12),
                juce::Justification::centredRight);
    g.drawText ("Drag into your project", wave.withTrimmedBottom (-14).removeFromBottom (12),
                juce::Justification::centredRight);
}

void PlayerBar::mouseDown (const juce::MouseEvent& e)
{
    dragging = false;
    if (playButton().contains (e.getPosition()))
        owner.togglePlayback();
}

void PlayerBar::mouseDrag (const juce::MouseEvent& e)
{
    if (! dragging && waveArea().contains (e.getMouseDownPosition()) && e.getDistanceFromDragStart() > 6)
        if (const auto* s = owner.current())
        {
            dragging = true;
            owner.dragOut (*s);
        }
}

// ---------------------------------------------------------------------------------------------

Editor::Editor (Processor& p)
    : juce::AudioProcessorEditor (p),
      processor (p),
      library (*p.library),
      waveforms ([this] { list.repaint(); player.repaint(); })
{
    setLookAndFeel (&theme);
    setWantsKeyboardFocus (true);

    for (auto* nav : { &allSounds, &oneShots, &loops, &favorites })
    {
        nav->setRadioGroupId (1);
        addAndMakeVisible (nav);
    }
    allSounds.onClick = [this] { processor.filter.kind.reset(); processor.filter.favoritesOnly = false; refresh(); };
    oneShots.onClick = [this] { processor.filter.kind = Kind::oneShot; processor.filter.favoritesOnly = false; refresh(); };
    loops.onClick = [this] { processor.filter.kind = Kind::loop; processor.filter.favoritesOnly = false; refresh(); };
    favorites.onClick = [this] { processor.filter.kind.reset(); processor.filter.favoritesOnly = true; refresh(); };

    folderHeader.setClickingTogglesState (true);
    folderHeader.setToggleState (processor.foldersOpen, juce::dontSendNotification);
    folderHeader.setTooltip ("Show or hide the folders Cratedig looks in");
    folderHeader.onClick = [this]
    {
        processor.foldersOpen = folderHeader.getToggleState();
        resized();
        repaint();
    };
    addAndMakeVisible (folderHeader);
    addChildComponent (folderList);
    for (auto* b : { &addFolder, &rescan, &addFirstFolder, &shuffle, &clear })
    {
        b->setClickingTogglesState (false);
        addChildComponent (b);
    }
    addFolder.setVisible (true);
    rescan.setVisible (true);
    shuffle.setVisible (true);
    addFolder.onClick = addFirstFolder.onClick = [this] { chooseFolder(); };
    rescan.onClick = [this] { library.rescan(); repaint(); };
    rescan.setTooltip ("Look through the folders again for added or removed sounds");
    shuffle.onClick = [this] { shuffleSeed.setSeedRandomly(); setSort (Sort::shuffled); };
    shuffle.setTooltip ("Show the results in a random order");
    clear.onClick = [this]
    {
        processor.filter = Filter {};
        search.clear();
        refresh();
    };

    search.setTextToShowWhenEmpty ("Search sounds, packs, instruments", palette::faint);
    search.setFont (font (16));
    search.setIndents (40, 9);
    search.setText (processor.filter.text, false);
    search.onTextChange = [this] { processor.filter.text = search.getText(); refresh(); };
    search.onReturnKey = [this] { if (! visible.empty()) { list.selectRow (0); list.grabKeyboardFocus(); } };
    search.onEscapeKey = [this] { search.clear(); processor.filter.text.clear(); refresh(); };
    addAndMakeVisible (search);

    for (int i = 0; i < instrumentCount; ++i)
    {
        const auto instrument = (Instrument) i;
        auto* chip = instrumentChips.add (new Chip (instrumentName (instrument), instrumentColour (instrument)));
        chip->onClick = [this, i]
        {
            processor.filter.instruments.flip ((size_t) i);
            refresh();
        };
        addAndMakeVisible (chip);
    }

    keyPicker.onChange = [this] (int tonic) { processor.filter.tonic = tonic; refresh(); };
    addAndMakeVisible (keyPicker);
    major.onClick = [this] { processor.filter.mode = major.getToggleState() ? Mode::major : Mode::any; refresh(); };
    minor.onClick = [this] { processor.filter.mode = minor.getToggleState() ? Mode::minor : Mode::any; refresh(); };
    addAndMakeVisible (major);
    addAndMakeVisible (minor);

    tempo.setRange (tempoMin, tempoMax, 1);
    tempo.setMinAndMaxValues (tempoMin, tempoMax, juce::dontSendNotification);
    tempo.onValueChange = [this]
    {
        const auto low = (int) tempo.getMinValue(), high = (int) tempo.getMaxValue();
        processor.filter.bpmLow = low <= tempoMin ? 0 : low;
        processor.filter.bpmHigh = high >= tempoMax ? 0 : high;
        refresh();
    };
    tempo.setColour (juce::Slider::trackColourId, palette::tempoTint);
    tempo.setTooltip ("Drag both ends to keep sounds in a tempo range");
    addAndMakeVisible (tempo);
    projectTempo.onClick = [this]
    {
        const auto bpm = (int) std::round (processor.hostTempo());
        const bool on = projectTempo.getToggleState() && bpm > 0;
        processor.filter.bpmLow = on ? bpm : 0;
        processor.filter.bpmHigh = on ? bpm : 0;
        refresh();
    };
    projectTempo.setTooltip ("Only sounds at the project's tempo");
    addChildComponent (projectTempo);

    addAndMakeVisible (header);
    list.setRowHeight (rowHeight);
    list.setMultipleSelectionEnabled (false);
    list.setColour (juce::ListBox::backgroundColourId, palette::ink);
    addAndMakeVisible (list);
    addAndMakeVisible (player);

    library.addChangeListener (this);
    setResizable (true, true);
    setResizeLimits (980, 620, 2400, 1600);
    setSize (1220, 780);
    refresh();
    startTimerHz (30);
}

Editor::~Editor()
{
    library.removeChangeListener (this);
    setLookAndFeel (nullptr);
}

const Sample* Editor::current() const
{
    const auto row = list.getSelectedRow();
    return row >= 0 && row < (int) visible.size() ? &(*all)[(size_t) visible[(size_t) row]] : nullptr;
}

void Editor::play (const Sample& s)
{
    processor.preview.play (juce::File (s.path));
    playingRow = list.getSelectedRow();
    list.repaint();
    player.repaint();
}

void Editor::togglePlayback()
{
    const auto* s = current();
    if (s == nullptr)
        return;
    if (processor.preview.isPlaying() && processor.preview.currentFile().getFullPathName() == s->path)
        processor.preview.stop();
    else
        play (*s);
    list.repaint();
    player.repaint();
}

void Editor::dragOut (const Sample& s)
{
    juce::DragAndDropContainer::performExternalDragDropOfFiles ({ s.path }, false, this);
}

void Editor::chooseFolder()
{
    const auto start = library.folders().isEmpty() ? juce::File::getSpecialLocation (juce::File::userMusicDirectory)
                                                   : library.folders().getLast().getParentDirectory();
    chooser = std::make_unique<juce::FileChooser> ("Add a folder of sounds", start);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                          [this] (const juce::FileChooser& fc)
                          {
                              const auto folder = fc.getResult();
                              if (folder.isDirectory())
                              {
                                  library.addFolder (folder);
                                  resized();
                                  repaint();
                              }
                          });
}

void Editor::setSort (const Sort s, const bool descending)
{
    processor.sort = (int) s;
    processor.sortDescending = descending;
    refresh();
    list.scrollToEnsureRowIsOnscreen (0);
}

void Editor::clickColumn (const Sort s)
{
    if (sortOrder() != s)
        setSort (s);
    else if (! sortDescending())
        setSort (s, true);
    else
        setSort (Sort::none);
}

void Editor::showMenu (const Sample& s)
{
    juce::PopupMenu menu;
    const auto file = juce::File (s.path);
    const auto fav = library.isFavorite (s.path);
#if JUCE_MAC
    menu.addItem ("Reveal in Finder", [file] { file.revealToUser(); });
#else
    menu.addItem ("Show in Explorer", [file] { file.revealToUser(); });
#endif
    menu.addItem ("Copy file path", [file] { juce::SystemClipboard::copyTextToClipboard (file.getFullPathName()); });
    menu.addItem (fav ? "Remove from favorites" : "Add to favorites", [this, path = s.path] { library.toggleFavorite (path); });

    // Each choice changes one field and keeps the others the user already set.
    const auto path = s.path;
    auto edit = [this, path] (auto change)
    {
        return [this, path, change]
        {
            auto c = library.correctionFor (path);
            change (c);
            library.setCorrection (path, c);
        };
    };

    juce::PopupMenu instruments;
    for (int i = 0; i < instrumentCount; ++i)
    {
        const auto instrument = (Instrument) i;
        instruments.addItem (instrumentName (instrument), true, s.instrument == instrument,
                             edit ([instrument] (Correction& c) { c.instrument = instrument; }));
    }

    juce::PopupMenu kinds;
    for (const auto kind : { Kind::oneShot, Kind::loop })
        kinds.addItem (kindName (kind), true, s.kind == kind, edit ([kind] (Correction& c) { c.kind = kind; }));

    // Major and minor side by side, so each line is one tonic.
    juce::PopupMenu keys;
    for (const bool inMinor : { false, true })
    {
        if (inMinor)
            keys.addColumnBreak();
        keys.addSectionHeader (inMinor ? "Minor" : "Major");
        for (int tonic = 0; tonic < 12; ++tonic)
        {
            const Key key { tonic, inMinor };
            keys.addItem (key.toString(), true, s.key == key, edit ([key] (Correction& c) { c.key = key; }));
        }
        if (! inMinor)
        {
            keys.addSeparator();
            keys.addItem ("No key", true, ! s.key.isKnown(), edit ([] (Correction& c) { c.key = Key {}; }));
        }
    }

    menu.addSeparator();
    menu.addSubMenu ("Instrument", instruments);
    menu.addSubMenu ("Type", kinds);
    menu.addSubMenu ("Key", keys);
    menu.addItem (juce::String::fromUTF8 ("Tempo\xe2\x80\xa6"), [this, path, bpm = s.bpm] { editTempo (path, bpm); });
    menu.addItem ("Reset to detected", ! library.correctionFor (path).isEmpty(), false, [this, path] { library.setCorrection (path, {}); });
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMousePosition());
}

void Editor::editTempo (const juce::String& path, const int bpm)
{
    tempoDialog = std::make_unique<juce::AlertWindow> ("Tempo", "Beats per minute. Leave it empty for no tempo.",
                                                     juce::MessageBoxIconType::NoIcon, this);
    tempoDialog->setLookAndFeel (&theme);
    tempoDialog->addTextEditor ("bpm", bpm > 0 ? juce::String (bpm) : juce::String());
    tempoDialog->getTextEditor ("bpm")->setInputRestrictions (3, "0123456789");
    tempoDialog->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey));
    tempoDialog->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    tempoDialog->enterModalState (true, juce::ModalCallbackFunction::create ([editor = SafePointer<Editor> (this), path] (const int result)
    {
        if (editor == nullptr)
            return;
        const auto text = editor->tempoDialog->getTextEditorContents ("bpm").trim();
        editor->tempoDialog.reset();
        const auto typed = text.getIntValue();   // 0 when empty, which means no tempo
        if (result != 1 || (text.isNotEmpty() && (typed < 1 || typed > 999)))
            return;
        auto c = editor->library.correctionFor (path);
        c.bpm = typed;
        editor->library.setCorrection (path, c);
    }));
}

void Editor::refresh()
{
    const auto selectedPath = current() != nullptr ? current()->path : juce::String();
    all = library.samples();
    auto& filter = processor.filter;

    std::array<int, instrumentCount> counts {};
    int oneShotCount = 0, loopCount = 0, favoriteCount = 0;
    auto withoutInstruments = filter;
    withoutInstruments.instruments.reset();
    visible.clear();
    for (size_t i = 0; i < all->size(); ++i)
    {
        const auto& s = (*all)[i];
        const auto fav = library.isFavorite (s.path);
        (s.kind == Kind::loop ? loopCount : oneShotCount)++;
        favoriteCount += fav ? 1 : 0;
        if (! matches (s, withoutInstruments, fav))
            continue;
        counts[(size_t) s.instrument]++;
        if (filter.instruments.none() || filter.instruments.test ((size_t) s.instrument))
            visible.push_back ((int) i);
    }

    const auto& samples = *all;
    const auto descending = sortDescending();
    // Sounds with no key or tempo stay at the end in both directions; ties keep name order.
    auto by = [&] (auto key, auto known)
    {
        std::stable_sort (visible.begin(), visible.end(), [&] (int a, int b)
        {
            const auto& x = samples[(size_t) a];
            const auto& y = samples[(size_t) b];
            if (known (x) != known (y))
                return known (x);
            return descending ? key (y) < key (x) : key (x) < key (y);
        });
    };
    auto always = [] (const Sample&) { return true; };
    switch (sortOrder())
    {
        case Sort::none: break;
        case Sort::name: if (descending) std::reverse (visible.begin(), visible.end()); break;
        case Sort::instrument: by ([] (const Sample& s) { return (int) s.instrument; }, always); break;
        case Sort::kind: by ([] (const Sample& s) { return (int) s.kind; }, always); break;
        case Sort::key: by ([] (const Sample& s) { return s.key.tonic * 2 + (s.key.minor ? 1 : 0); },
                            [] (const Sample& s) { return s.key.isKnown(); }); break;
        case Sort::bpm: by ([] (const Sample& s) { return s.bpm; }, [] (const Sample& s) { return s.bpm > 0; }); break;
        case Sort::shuffled:
        {
            std::mt19937 rng ((unsigned) shuffleSeed.nextInt());
            std::shuffle (visible.begin(), visible.end(), rng);
            break;
        }
    }

    for (int i = 0; i < instrumentCount; ++i)
        instrumentChips[i]->setCount (counts[(size_t) i]);
    allSounds.setCount ((int) all->size());
    oneShots.setCount (oneShotCount);
    loops.setCount (loopCount);
    favorites.setCount (favoriteCount);

    list.updateContent();
    restoringSelection = true;
    list.deselectAllRows();
    playingRow = -1;
    const auto playingPath = processor.preview.currentFile().getFullPathName();
    for (size_t row = 0; row < visible.size(); ++row)
    {
        const auto& path = samples[(size_t) visible[row]].path;
        if (path == selectedPath)
            list.selectRow ((int) row, true, true);
        if (path == playingPath)
            playingRow = (int) row;
    }
    // A sound the filters hide has no row or player to stop it from, so it stops now.
    if (playingRow < 0 && processor.preview.isPlaying())
        processor.preview.stop();
    restoringSelection = false;

    syncControls();
    resized();
    repaint();
}

void Editor::syncControls()
{
    const auto& f = processor.filter;
    allSounds.setToggleState (! f.kind && ! f.favoritesOnly, juce::dontSendNotification);
    oneShots.setToggleState (f.kind == Kind::oneShot && ! f.favoritesOnly, juce::dontSendNotification);
    loops.setToggleState (f.kind == Kind::loop && ! f.favoritesOnly, juce::dontSendNotification);
    favorites.setToggleState (f.favoritesOnly, juce::dontSendNotification);
    for (int i = 0; i < instrumentCount; ++i)
        instrumentChips[i]->setToggleState (f.instruments.test ((size_t) i), juce::dontSendNotification);
    keyPicker.setTonic (f.tonic);
    major.setToggleState (f.mode == Mode::major, juce::dontSendNotification);
    minor.setToggleState (f.mode == Mode::minor, juce::dontSendNotification);
    tempo.setMinAndMaxValues (f.bpmLow > 0 ? f.bpmLow : tempoMin, f.bpmHigh > 0 ? f.bpmHigh : tempoMax, juce::dontSendNotification);
    const auto bpm = (int) std::round (processor.hostTempo());
    projectTempo.setToggleState (bpm > 0 && f.bpmLow == bpm && f.bpmHigh == bpm, juce::dontSendNotification);

    auto withoutText = f;
    withoutText.text.clear();
    clear.setVisible (! withoutText.isEmpty() || f.text.isNotEmpty());

    const bool hasFolders = ! library.folders().isEmpty();
    addFirstFolder.setVisible (! hasFolders);
    header.setVisible (hasFolders);
    list.setVisible (hasFolders && ! visible.empty());
}

juce::Rectangle<int> Editor::listArea() const
{
    return getLocalBounds().withTrimmedLeft (sidebarWidth).withTrimmedBottom (playerHeight).withTrimmedTop (chipsBottom + headerHeight);
}

Editor::Columns Editor::columns (juce::Rectangle<int> r) const
{
    Columns c;
    r = r.withTrimmedLeft (14).withTrimmedRight (16);
    c.play = r.removeFromLeft (36).withSizeKeepingCentre (30, 30);
    r.removeFromLeft (12);
    c.wave = r.removeFromLeft (r.getWidth() > 900 ? 150 : 110).reduced (0, 12);
    r.removeFromLeft (16);
    c.star = r.removeFromRight (34);
    c.bpm = r.removeFromRight (62);
    c.key = r.removeFromRight (62);
    c.kind = r.removeFromRight (84);
    c.instrument = r.removeFromRight (136);
    c.name = r.withTrimmedRight (12);
    return c;
}

void Editor::layoutChips (juce::Rectangle<int> area)
{
    int x = area.getX(), y = area.getY();
    for (auto* chip : instrumentChips)
    {
        const auto w = chip->idealWidth();
        if (x + w > area.getRight())
        {
            x = area.getX();
            y += 36;
        }
        chip->setBounds (x, y, w, 28);
        x += w + 7;
    }
    chipsBottom = y + 28;
}

void Editor::resized()
{
    auto side = getLocalBounds().removeFromLeft (sidebarWidth).withTrimmedBottom (playerHeight);
    side.removeFromTop (78);
    for (auto* nav : { &allSounds, &oneShots, &loops, &favorites })
        nav->setBounds (side.removeFromTop (38));
    side.removeFromTop (12);
    folderHeader.setBounds (side.removeFromTop (30));
    folderHeader.repaint();   // the folder count may have changed
    folderList.setVisible (processor.foldersOpen);
    if (processor.foldersOpen)
        folderList.setBounds (side.removeFromTop (folderList.idealHeight()));
    side.removeFromTop (10);
    auto buttons = side.removeFromTop (30).reduced (16, 0);
    addFolder.setBounds (buttons.removeFromLeft (addFolder.idealWidth()));
    buttons.removeFromLeft (8);
    rescan.setBounds (buttons.removeFromLeft (rescan.idealWidth()));
    rescan.setVisible (! library.folders().isEmpty());

    auto main = getLocalBounds().withTrimmedLeft (sidebarWidth).withTrimmedBottom (playerHeight).reduced (24, 0);
    auto top = main.removeFromTop (topBarHeight).withSizeKeepingCentre (main.getWidth(), 40);
    shuffle.setBounds (top.removeFromRight (shuffle.idealWidth()).reduced (0, 5));
    top.removeFromRight (16);
    search.setBounds (top.removeFromLeft (juce::jmin (560, top.getWidth() - 180)));

    main.removeFromTop (4);
    auto keyRow = main.removeFromTop (86);
    keyRow.removeFromTop (22);
    keyPicker.setBounds (keyRow.removeFromLeft (196).withHeight (58));
    keyRow.removeFromLeft (12);
    auto modes = keyRow.removeFromLeft (76);
    major.setBounds (modes.removeFromTop (27));
    modes.removeFromTop (4);
    minor.setBounds (modes.removeFromTop (27));
    keyRow.removeFromLeft (40);
    auto tempoArea = keyRow.removeFromLeft (juce::jmin (320, keyRow.getWidth() - 150));
    const auto bpm = (int) std::round (processor.hostTempo());
    projectTempo.setButtonText ("Project " + juce::String (bpm));
    projectTempo.setVisible (bpm > 0);
    projectTempo.setBounds (tempoArea.removeFromRight (projectTempo.idealWidth()).withHeight (28).translated (0, 15));
    tempo.setBounds (tempoArea.withTrimmedRight (14).withHeight (28).translated (0, 15));
    clear.setBounds (keyRow.removeFromRight (clear.idealWidth()).withHeight (28).translated (0, 15));

    main.removeFromTop (10);
    layoutChips (main);

    const auto results = getLocalBounds().withTrimmedLeft (sidebarWidth).withTrimmedBottom (playerHeight);
    chipsBottom += 14;
    header.setBounds (results.withTop (chipsBottom).withHeight (headerHeight));
    list.setBounds (listArea());
    addFirstFolder.setBounds (results.withTop (chipsBottom).withSizeKeepingCentre (230, 40).translated (0, 40));
    player.setBounds (getLocalBounds().removeFromBottom (playerHeight));
}

void Editor::paint (juce::Graphics& g)
{
    g.fillAll (palette::ink);

    auto side = getLocalBounds().removeFromLeft (sidebarWidth).withTrimmedBottom (playerHeight);
    g.setColour (palette::panel);
    g.fillRect (side);
    g.setColour (palette::line);
    g.fillRect (side.removeFromRight (1));

    auto brand = side.removeFromTop (78).reduced (20, 0);
    drawLogo (g, brand.removeFromLeft (28).toFloat().withSizeKeepingCentre (32, 32).translated (0, -1));
    brand.removeFromLeft (10);
    g.setColour (palette::text);
    g.setFont (font (25, Weight::semibold).withExtraKerningFactor (0.02f));
    g.drawText ("Cratedig", brand, juce::Justification::centredLeft);

    // Scan status at the foot of the sidebar.
    {
        auto status = side.removeFromBottom (44).reduced (24, 0);
        juce::String text;
        if (library.isScanning())
            text = "Scanning... " + juce::String (library.foundSoFar()) + " sounds";
        else if (! library.folders().isEmpty())
            text = juce::String ((int) all->size()) + " sounds indexed";
        g.setColour (library.isScanning() ? palette::accent : palette::faint);
        g.setFont (font (13));
        g.drawText (text, status, juce::Justification::centredLeft);
    }

    // Filter labels.
    g.setFont (font (11.5f, Weight::semibold).withExtraKerningFactor (0.08f));
    g.setColour (palette::faint);
    const auto& f = processor.filter;
    auto labelAbove = [&] (juce::Rectangle<int> r, const juce::String& title, const juce::String& value, juce::Colour tint)
    {
        auto line = r.withY (r.getY() - 22).withHeight (16).withWidth (260);
        g.setFont (font (11.5f, Weight::semibold).withExtraKerningFactor (0.08f));
        g.setColour (palette::faint);
        g.drawText (title, line, juce::Justification::centredLeft);
        g.setFont (font (13.5f, Weight::semibold));
        g.setColour (value.startsWith ("Any") ? palette::muted : tint);
        g.drawText (value, line.withTrimmedLeft (juce::GlyphArrangement::getStringWidthInt (font (11.5f, Weight::semibold).withExtraKerningFactor (0.08f), title) + 10),
                    juce::Justification::centredLeft);
    };
    const auto keyText = f.tonic >= 0 ? pitchName (f.tonic) + (f.mode == Mode::minor ? " minor" : f.mode == Mode::major ? " major" : "")
                         : f.mode == Mode::minor ? juce::String ("Any minor key")
                         : f.mode == Mode::major ? juce::String ("Any major key")
                                                 : juce::String ("Any");
    labelAbove (keyPicker.getBounds(), "KEY", keyText, palette::keyTint);
    const auto tempoText = f.bpmLow == 0 && f.bpmHigh == 0 ? juce::String ("Any")
                           : f.bpmLow == f.bpmHigh         ? juce::String (f.bpmLow) + " BPM"
                           : juce::String (f.bpmLow > 0 ? f.bpmLow : tempoMin) + juce::String::fromUTF8 ("\xe2\x80\x93")
                                 + juce::String (f.bpmHigh > 0 ? f.bpmHigh : tempoMax) + " BPM";
    labelAbove (tempo.getBounds().translated (0, -15), "TEMPO", tempoText, palette::tempoTint);

    // Result count next to the search.
    {
        const auto r = search.getBounds().withX (search.getRight() + 16).withRight (shuffle.getX() - 12);
        g.setColour (palette::muted);
        g.setFont (font (14));
        g.drawText (juce::String ((int) visible.size()) + ((int) visible.size() == 1 ? " sound" : " sounds"), r,
                    juce::Justification::centredLeft);
    }

    const auto area = listArea();
    if (library.folders().isEmpty())
    {
        auto r = area.withSizeKeepingCentre (520, 160).translated (0, -40);
        g.setColour (palette::text);
        g.setFont (font (26, Weight::semibold));
        g.drawText ("Point Cratedig at your sounds", r.removeFromTop (36), juce::Justification::centred);
        g.setColour (palette::muted);
        g.setFont (font (16));
        g.drawFittedText ("Add any folder of samples: your downloads, packs you bought, your own bounces. "
                          "Cratedig reads the instrument, key and tempo from the file and folder names.",
                          r.removeFromTop (60), juce::Justification::centred, 3);
    }
    else if (visible.empty())
    {
        g.setColour (palette::muted);
        g.setFont (font (17));
        g.drawText (library.isScanning() ? "Looking through your folders..." : "No sounds match these filters",
                    area.withHeight (120), juce::Justification::centred);
    }
}

// The magnifier sits inside the search box, so it is drawn over it.
void Editor::paintOverChildren (juce::Graphics& g)
{
    const auto s = search.getBounds().toFloat();
    const auto c = juce::Point<float> (s.getX() + 21, s.getCentreY() - 1);
    g.setColour (palette::muted);
    g.drawEllipse (c.x - 6, c.y - 6, 11, 11, 1.6f);
    g.drawLine (c.x + 3.5f, c.y + 3.5f, c.x + 8, c.y + 8, 1.8f);
}

bool Editor::keyPressed (const juce::KeyPress& key)
{
    if (key == juce::KeyPress::spaceKey)
    {
        togglePlayback();
        return true;
    }
    if (key == juce::KeyPress::escapeKey)
    {
        processor.preview.stop();
        return true;
    }
    if (key == juce::KeyPress ('f', juce::ModifierKeys::commandModifier, 0))
    {
        search.grabKeyboardFocus();
        return true;
    }
    if ((key == juce::KeyPress::downKey || key == juce::KeyPress::upKey) && ! visible.empty())
    {
        list.grabKeyboardFocus();
        if (list.getSelectedRow() < 0)
            list.selectRow (0);
        return true;
    }
    return false;
}

void Editor::timerCallback()
{
    const bool playing = processor.preview.isPlaying();
    if (playing || playing != wasPlaying)
    {
        player.repaint();
        if (playingRow >= 0)
            list.repaintRow (playingRow);
    }
    wasPlaying = playing;

    static bool wasScanning = false;
    if (library.isScanning() || wasScanning)
        repaint (0, getHeight() - playerHeight - 44, sidebarWidth, 44);
    wasScanning = library.isScanning();

    const auto bpm = (int) std::round (processor.hostTempo());
    if ((bpm > 0) != projectTempo.isVisible() || (bpm > 0 && ! projectTempo.getButtonText().endsWith (juce::String (bpm))))
        resized();
}

juce::Component* Editor::refreshComponentForRow (const int row, bool, juce::Component* existing)
{
    auto* r = dynamic_cast<Row*> (existing);
    if (r == nullptr)
    {
        delete existing;
        r = new Row (*this);
    }
    r->row = row;
    r->repaint();
    return r;
}

void Editor::selectedRowsChanged (const int row)
{
    if (! restoringSelection && row >= 0 && row < (int) visible.size())
        play ((*all)[(size_t) visible[(size_t) row]]);
    player.repaint();
}

// ---------------------------------------------------------------------------------------------

void Editor::Row::paint (juce::Graphics& g)
{
    if (row < 0 || row >= (int) owner.visible.size())
        return;
    const auto& s = (*owner.all)[(size_t) owner.visible[(size_t) row]];
    const bool selected = owner.list.isRowSelected (row);
    const bool hovered = isMouseOver (true);
    const auto& preview = owner.processor.preview;
    const bool playing = preview.isPlaying() && preview.currentFile().getFullPathName() == s.path;

    auto bounds = getLocalBounds().toFloat();
    if (selected || hovered)
    {
        g.setColour (selected ? palette::raised : palette::panel);
        g.fillRoundedRectangle (bounds.reduced (6, 2), 8);
    }
    if (selected)
    {
        g.setColour (palette::accent);
        g.fillRoundedRectangle (6, bounds.getCentreY() - 12, 3, 24, 1.5f);
    }

    const auto c = owner.columns (getLocalBounds());
    drawPlayButton (g, c.play.toFloat(), playing, hovered || selected);

    const auto tint = instrumentColour (s.instrument);
    double progress = -1;
    if (playing)
    {
        const auto length = owner.waveforms.length (s.path);
        progress = length > 0 ? std::fmod (preview.position(), length) / length : 0;
    }
    owner.waveforms.draw (g, s.path, c.wave.toFloat(), tint, progress);

    auto name = c.name;
    g.setColour (palette::text);
    g.setFont (font (15, Weight::semibold));
    g.drawText (s.name, name.removeFromTop (getHeight() / 2 + 1).withTrimmedTop (8), juce::Justification::bottomLeft, true);
    g.setColour (palette::muted);
    g.setFont (font (13));
    g.drawText (s.pack, name.withTrimmedBottom (8), juce::Justification::topLeft, true);

    const auto edited = owner.library.correctionFor (s.path);
    const auto centreY = bounds.getCentreY();
    const auto pill = drawPill (g, c.instrument.toFloat().withSizeKeepingCentre ((float) c.instrument.getWidth() - 10, 24).withX ((float) c.instrument.getX()),
                                instrumentName (s.instrument), tint);
    if (edited.instrument)
        drawEditedMark (g, pill.getRight() + 5, centreY);

    auto value = [&] (const juce::String& text, juce::Rectangle<int> column, const juce::Colour colour, const bool byHand)
    {
        g.setColour (colour);
        g.drawText (text, column, juce::Justification::centredLeft);
        if (byHand)
            drawEditedMark (g, (float) column.getX() + juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), text) + 5, centreY);
    };
    const auto none = juce::String::fromUTF8 ("\xe2\x80\x93");
    g.setFont (font (14));
    value (kindName (s.kind), c.kind, palette::muted, edited.kind.has_value());
    g.setFont (font (14.5f, Weight::semibold));
    value (s.key.isKnown() ? s.key.toString() : none, c.key, s.key.isKnown() ? palette::keyTint : palette::faint, edited.key.has_value());
    value (s.bpm > 0 ? juce::String (s.bpm) : none, c.bpm, s.bpm > 0 ? palette::tempoTint : palette::faint, edited.bpm.has_value());

    const bool fav = owner.library.isFavorite (s.path);
    const auto starArea = c.star.toFloat().withSizeKeepingCentre (17, 17);
    if (fav)
    {
        g.setColour (palette::accent);
        g.fillPath (star (starArea));
    }
    else if (hovered || selected)
    {
        g.setColour (palette::faint);
        g.strokePath (star (starArea), juce::PathStrokeType (1.3f));
    }
}

void Editor::Row::mouseDown (const juce::MouseEvent& e)
{
    dragging = false;
    if (row < 0 || row >= (int) owner.visible.size())
        return;
    const auto& s = (*owner.all)[(size_t) owner.visible[(size_t) row]];
    const auto c = owner.columns (getLocalBounds());

    if (e.mods.isPopupMenu())
    {
        owner.list.selectRow (row);
        owner.showMenu (s);
    }
    else if (c.star.contains (e.getPosition()))
        owner.library.toggleFavorite (s.path);
    else if (owner.list.isRowSelected (row))
        c.play.expanded (6).contains (e.getPosition()) ? owner.togglePlayback() : owner.play (s);
    else
        owner.list.selectRow (row);
}

void Editor::Row::mouseDrag (const juce::MouseEvent& e)
{
    if (! dragging && e.getDistanceFromDragStart() > 6 && row >= 0 && row < (int) owner.visible.size())
    {
        dragging = true;
        owner.dragOut ((*owner.all)[(size_t) owner.visible[(size_t) row]]);
    }
}
} // namespace cratedig

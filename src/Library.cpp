#include "Library.h"

namespace cratedig
{
namespace
{
juce::File settingsFile (const juce::File& storage) { return storage.getChildFile ("settings.json"); }
juce::File indexFile (const juce::File& storage) { return storage.getChildFile ("index.txt"); }

// index.txt lists each library folder on a line starting with '>' and the sounds found in it below.
std::vector<Sample> readIndex (const juce::File& file, const juce::Array<juce::File>& roots)
{
    std::vector<Sample> samples;
    juce::StringArray lines;
    file.readLines (lines);
    std::optional<juce::File> root;
    for (auto& line : lines)
    {
        if (line.startsWith (">"))
        {
            const juce::File candidate (line.substring (1));
            root = roots.contains (candidate) ? std::optional (candidate) : std::nullopt;
        }
        else if (root && line.isNotEmpty())
            samples.push_back (classify (*root, juce::File (line)));
    }
    return samples;
}

void writeIndex (const juce::File& file, const juce::Array<juce::File>& roots, const std::vector<juce::StringArray>& paths)
{
    juce::String text;
    for (int i = 0; i < roots.size(); ++i)
    {
        text << ">" << roots[i].getFullPathName() << "\n";
        for (auto& p : paths[(size_t) i])
            text << p << "\n";
    }
    file.replaceWithText (text);
}

// Only the fields the user set: {"instrument": "keys", "kind": "loop", "key": "F#m", "bpm": 120}.
juce::var toVar (const Correction& c)
{
    auto* object = new juce::DynamicObject();
    if (c.instrument)
        object->setProperty ("instrument", instrumentId (*c.instrument));
    if (c.kind)
        object->setProperty ("kind", *c.kind == Kind::loop ? "loop" : "oneshot");
    if (c.key)
        object->setProperty ("key", c.key->toString());
    if (c.bpm)
        object->setProperty ("bpm", *c.bpm);
    return object;
}

std::optional<Key> keyFromString (const juce::String& text)
{
    for (int tonic = 0; tonic < 12; ++tonic)
        for (const bool minor : { false, true })
            if (const Key key { tonic, minor }; key.toString() == text)
                return key;
    return text.isEmpty() ? std::optional (Key {}) : std::nullopt;
}

// Anything in settings.json that Cratedig would not have written is dropped.
Correction parseCorrection (const juce::var& v)
{
    Correction c;
    c.instrument = instrumentFromId (v["instrument"].toString());
    if (const auto kind = v["kind"].toString(); kind == "loop")
        c.kind = Kind::loop;
    else if (kind == "oneshot")
        c.kind = Kind::oneShot;
    // A missing key would read as "", which means "no key".
    if (v["key"].isString())
        c.key = keyFromString (v["key"].toString());
    if (const auto& bpm = v["bpm"]; (bpm.isInt() || bpm.isInt64()) && (juce::int64) bpm >= 0 && (juce::int64) bpm <= 999)
        c.bpm = (int) bpm;
    return c;
}
} // namespace

Library::Library()
    : Library (juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Cratedig"))
{
}

Library::Library (const juce::File& storageFolder)
    : juce::Thread ("Cratedig scan"), storage (storageFolder)
{
    storage.createDirectory();
    const auto settings = juce::JSON::parse (settingsFile (storage));
    if (auto* list = settings["folders"].getArray())
        for (auto& f : *list)
            roots.add (juce::File (f.toString()));
    if (auto* list = settings["favorites"].getArray())
        for (auto& f : *list)
            favorites.insert (f.toString());
    if (auto* object = settings["corrections"].getDynamicObject())
        for (auto& entry : object->getProperties())
            if (const auto c = parseCorrection (entry.value); ! c.isEmpty())
                corrections[entry.name.toString()] = c;

    if (! roots.isEmpty())
        startScan (true);
}

Library::~Library()
{
    stopThread (5000);
}

void Library::saveSettings() const
{
    juce::Array<juce::var> folderList, favoriteList;
    for (auto& r : roots)
        folderList.add (r.getFullPathName());
    for (auto& f : favorites)
        favoriteList.add (f);
    auto* correctionList = new juce::DynamicObject();
    {
        const std::lock_guard lock (snapshotLock);
        for (auto& [path, c] : corrections)
            correctionList->setProperty (path, toVar (c));
    }
    auto* object = new juce::DynamicObject();
    object->setProperty ("folders", folderList);
    object->setProperty ("favorites", favoriteList);
    object->setProperty ("corrections", correctionList);
    settingsFile (storage).replaceWithText (juce::JSON::toString (juce::var (object)));
}

void Library::addFolder (const juce::File& folder)
{
    if (! folder.isDirectory() || roots.contains (folder))
        return;
    roots.add (folder);
    saveSettings();
    rescan();
}

void Library::removeFolder (const juce::File& folder)
{
    roots.removeAllInstancesOf (folder);
    saveSettings();
    rescan();
}

void Library::rescan() { startScan (false); }

void Library::startScan (const bool fromIndexFirst)
{
    stopThread (5000);
    scanRoots = roots;
    readIndexFirst = fromIndexFirst;
    startThread (juce::Thread::Priority::low);
}

void Library::waitForScan() const
{
    while (isThreadRunning())
        juce::Thread::sleep (20);
}

void Library::toggleFavorite (const juce::String& path)
{
    if (! favorites.erase (path))
        favorites.insert (path);
    saveSettings();
    sendChangeMessage();
}

Correction Library::correctionFor (const juce::String& path) const
{
    const std::lock_guard lock (snapshotLock);
    const auto c = corrections.find (path);
    return c != corrections.end() ? c->second : Correction {};
}

void Library::setCorrection (const juce::String& path, Correction c)
{
    {
        const std::lock_guard lock (snapshotLock);
        if (c.isEmpty())
            corrections.erase (path);
        else
            corrections[path] = c;
        applyCorrections();
    }
    saveSettings();
    sendChangeMessage();
}

Samples Library::samples() const
{
    const std::lock_guard lock (snapshotLock);
    return snapshot;
}

void Library::applyCorrections()
{
    if (corrections.empty())
    {
        snapshot = scanned;
        return;
    }
    auto samples = *scanned;
    for (auto& s : samples)
        if (const auto c = corrections.find (s.path); c != corrections.end())
            s = corrected (std::move (s), c->second);
    snapshot = std::make_shared<const std::vector<Sample>> (std::move (samples));
}

void Library::publish (std::vector<Sample> samples)
{
    std::sort (samples.begin(), samples.end(), [] (auto& a, auto& b) { return a.name.compareNatural (b.name) < 0; });
    {
        const std::lock_guard lock (snapshotLock);
        scanned = std::make_shared<const std::vector<Sample>> (std::move (samples));
        applyCorrections();
    }
    sendChangeMessage();
}

void Library::run()
{
    if (readIndexFirst)
    {
        auto cached = readIndex (indexFile (storage), scanRoots);
        found = (int) cached.size();
        if (! cached.empty())
            publish (std::move (cached));
    }

    found = 0;
    std::vector<Sample> samples;
    std::vector<juce::StringArray> paths (scanRoots.size());
    for (int r = 0; r < scanRoots.size(); ++r)
    {
        const auto& root = scanRoots.getReference (r);
        for (const auto& entry : juce::RangedDirectoryIterator (root, true, "*", juce::File::findFiles))
        {
            if (threadShouldExit())
                return;
            const auto& file = entry.getFile();
            if (entry.isHidden() || ! isIndexable (root, file))
                continue;
            samples.push_back (classify (root, file));
            paths[(size_t) r].add (file.getFullPathName());
            ++found;
        }
    }
    writeIndex (indexFile (storage), scanRoots, paths);
    publish (std::move (samples));
}
} // namespace cratedig

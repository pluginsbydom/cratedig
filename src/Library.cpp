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
    auto* object = new juce::DynamicObject();
    object->setProperty ("folders", folderList);
    object->setProperty ("favorites", favoriteList);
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

Samples Library::samples() const
{
    const std::lock_guard lock (snapshotLock);
    return snapshot;
}

void Library::publish (std::vector<Sample> samples)
{
    std::sort (samples.begin(), samples.end(), [] (auto& a, auto& b) { return a.name.compareNatural (b.name) < 0; });
    {
        const std::lock_guard lock (snapshotLock);
        snapshot = std::make_shared<const std::vector<Sample>> (std::move (samples));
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

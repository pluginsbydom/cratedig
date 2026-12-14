#pragma once

#include "Sample.h"

#include <juce_events/juce_events.h>

#include <map>
#include <mutex>
#include <set>

namespace cratedig
{
using Samples = std::shared_ptr<const std::vector<Sample>>;

// The folders the user added and every sound found in them. One library is shared by
// every open Cratedig window. A background thread walks the folders and publishes
// immutable snapshots; everything else runs on the message thread.
class Library : public juce::ChangeBroadcaster, private juce::Thread
{
public:
    Library();   // keeps its files in the user's application data folder
    explicit Library (const juce::File& storageFolder);
    ~Library() override;

    juce::Array<juce::File> folders() const { return roots; }
    void addFolder (const juce::File&);
    void removeFolder (const juce::File&);
    void rescan();

    Samples samples() const;
    bool isScanning() const { return isThreadRunning(); }
    int foundSoFar() const { return found.load(); }
    void waitForScan() const;

    bool isFavorite (const juce::String& path) const { return favorites.count (path) > 0; }
    void toggleFavorite (const juce::String& path);

    // What the user set by hand, applied over every scan. An empty correction forgets it.
    Correction correctionFor (const juce::String& path) const;
    void setCorrection (const juce::String& path, Correction);

private:
    void run() override;
    void publish (std::vector<Sample>);
    void applyCorrections();   // with snapshotLock held
    void startScan (bool fromIndexFirst);
    void saveSettings() const;

    juce::File storage;
    juce::Array<juce::File> roots;
    juce::Array<juce::File> scanRoots;   // the scan thread's copy
    bool readIndexFirst = false;
    std::set<juce::String> favorites;

    // The scan thread and the message thread both read and write these.
    mutable std::mutex snapshotLock;
    Samples scanned = std::make_shared<std::vector<Sample>>();    // as the names say
    Samples snapshot = scanned;                                   // with the corrections applied
    std::map<juce::String, Correction> corrections;
    std::atomic<int> found { 0 };
};
} // namespace cratedig

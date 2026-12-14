#pragma once

#include <juce_core/juce_core.h>

#include <array>
#include <bitset>

namespace cratedig
{
enum class Kind : std::uint8_t { oneShot, loop };

// Listed in the order the filter bar shows them.
enum class Instrument : std::uint8_t
{
    drums, kick, snare, clap, hihat, cymbal, tom, percussion,
    bass808, bass, vocals, guitar, keys, synth, strings, brass, bells, fx, other
};
constexpr int instrumentCount = (int) Instrument::other + 1;

juce::String instrumentName (Instrument);

// A stable lowercase name for saving, such as "hihat".
juce::String instrumentId (Instrument);
std::optional<Instrument> instrumentFromId (const juce::String&);

// tonic is a pitch class, 0 = C, or -1 when the name gives no key.
struct Key
{
    int tonic = -1;
    bool minor = false;

    bool isKnown() const { return tonic >= 0; }
    juce::String toString() const;
    bool operator== (const Key&) const = default;
};

juce::String pitchName (int pitchClass);

struct Sample
{
    juce::String path;
    juce::String name;    // file name without extension
    juce::String pack;    // first meaningful folder under the library folder
    Kind kind = Kind::oneShot;
    Instrument instrument = Instrument::other;
    int bpm = 0;          // 0 when the name gives none
    Key key;
};

// What the user set by hand on one sound. An empty field keeps what the name says.
struct Correction
{
    std::optional<Instrument> instrument;
    std::optional<Kind> kind;
    std::optional<Key> key;   // Key{} means the user says "no key"
    std::optional<int> bpm;   // 0 means the user says "no tempo"

    bool isEmpty() const { return ! instrument && ! kind && ! key && ! bpm; }
    bool operator== (const Correction&) const = default;
};

Sample corrected (Sample, const Correction&);

// Reads what a sample is from its file and folder names alone.
Sample classify (const juce::File& root, const juce::File& file);

// An audio file not inside a hidden folder such as ".splice".
bool isIndexable (const juce::File& root, const juce::File& file);

enum class Mode : std::uint8_t { any, major, minor };

struct Filter
{
    juce::String text;
    std::optional<Kind> kind;
    std::bitset<instrumentCount> instruments;   // none set = all
    int tonic = -1;                             // -1 = any key
    Mode mode = Mode::any;
    int bpmLow = 0, bpmHigh = 0;                // 0 = no limit
    bool favoritesOnly = false;

    bool isEmpty() const;
};

bool matches (const Sample&, const Filter&, bool isFavorite);
} // namespace cratedig

#include "Sample.h"

#include <initializer_list>

namespace cratedig
{
namespace
{
using Words = std::initializer_list<const char*>;

bool isOneOf (const juce::String& s, Words words)
{
    for (auto* w : words)
        if (s == w)
            return true;
    return false;
}

bool containsAny (const juce::StringArray& tokens, Words words)
{
    for (auto& t : tokens)
        if (isOneOf (t, words))
            return true;
    return false;
}

// Splits on everything but letters, digits and '#', keeping the original case.
juce::StringArray rawTokens (const juce::String& text)
{
    juce::StringArray tokens;
    juce::String current;
    for (auto c : text)
    {
        if (juce::CharacterFunctions::isLetterOrDigit (c) || c == '#')
            current += c;
        else if (current.isNotEmpty())
            tokens.add (std::exchange (current, {}));
    }
    if (current.isNotEmpty())
        tokens.add (current);
    return tokens;
}

// Lowercase words, also split at camel case and letter-digit boundaries:
// "PercTops" -> perc tops, "top125" -> top 125. "no kick" drops the kick.
juce::StringArray wordTokens (const juce::String& text)
{
    juce::StringArray words;
    for (auto& raw : rawTokens (text))
    {
        juce::String current;
        for (int i = 0; i < raw.length(); ++i)
        {
            const juce::juce_wchar c = raw[i];
            const juce::juce_wchar prev = i > 0 ? raw[i - 1] : 0;
            const juce::juce_wchar next = i + 1 < raw.length() ? raw[i + 1] : 0;
            const bool lowerToUpper = juce::CharacterFunctions::isLowerCase (prev) && juce::CharacterFunctions::isUpperCase (c);
            const bool acronymEnd = juce::CharacterFunctions::isUpperCase (prev) && juce::CharacterFunctions::isUpperCase (c)
                                    && juce::CharacterFunctions::isLowerCase (next);
            const bool digitEdge = prev != 0 && (juce::CharacterFunctions::isDigit (prev) != juce::CharacterFunctions::isDigit (c));
            if (current.isNotEmpty() && (lowerToUpper || acronymEnd || digitEdge))
                words.add (std::exchange (current, {}).toLowerCase());
            current += c;
        }
        if (current.isNotEmpty())
            words.add (current.toLowerCase());
    }

    juce::StringArray kept;
    for (int i = 0; i < words.size(); ++i)
    {
        if (isOneOf (words[i], { "no", "without", "minus" }) && i + 1 < words.size())
            ++i;
        else if (! isOneOf (words[i], { "nokick", "nosnare", "nohats", "nohat", "noperc" }))
            kept.add (words[i]);
    }
    return kept;
}

struct InstrumentRule
{
    Instrument instrument;
    Words exact;
    Words inside;   // also found inside a longer word, e.g. "waterdrop"
};

// First match wins, so the specific drum hits come before the families that share words with them.
const InstrumentRule rules[] {
    { Instrument::kick, { "kick", "kicks", "kik", "bd", "bassdrum" }, { "kick" } },
    { Instrument::snare, { "snare", "snares", "snr", "sd" }, { "snare" } },
    { Instrument::clap, { "clap", "claps", "clp", "snap", "snaps", "fingersnap" }, { "clap" } },
    { Instrument::hihat, { "hihat", "hihats", "hat", "hats", "hh", "openhat", "closedhat" }, { "hihat" } },
    { Instrument::cymbal, { "cymbal", "cymbals", "crash", "crashes", "ride", "rides", "china" }, { "cymbal", "crash" } },
    { Instrument::tom, { "tom", "toms" }, {} },
    { Instrument::percussion,
      { "perc", "percs", "percussion", "percussions", "shaker", "shakers", "tamb", "tambourine", "conga", "congas", "bongo",
        "bongos", "rim", "rims", "rimshot", "cowbell", "clave", "claves", "guiro", "cabasa", "djembe", "timbale", "timbales",
        "triangle", "woodblock", "agogo", "cajon", "tabla", "darbuka" },
      { "perc", "shaker", "conga", "bongo", "cowbell" } },
    { Instrument::bass808, { "808", "808s" }, {} },
    { Instrument::bass, { "bass", "basses", "bassline", "basslines", "sub", "subbass", "reese" }, { "bass" } },
    { Instrument::vocals,
      { "vocal", "vocals", "vox", "voice", "voices", "acapella", "acappella", "adlib", "adlibs", "rap", "chant", "chants",
        "choir", "vocoder", "spoken" },
      { "vocal", "vox" } },
    { Instrument::guitar, { "guitar", "guitars", "gtr", "strum", "strums", "riff", "riffs" }, { "guitar" } },
    { Instrument::keys,
      { "keys", "piano", "pianos", "rhodes", "epiano", "ep", "organ", "organs", "wurli", "wurlitzer", "clav", "keyboard" },
      { "piano", "rhodes", "organ" } },
    { Instrument::synth,
      { "synth", "synths", "lead", "leads", "pad", "pads", "pluck", "plucks", "arp", "arps", "stab", "stabs", "seq" },
      { "synth", "pluck" } },
    { Instrument::strings,
      { "string", "strings", "violin", "violins", "viola", "cello", "cellos", "orchestra", "orchestral", "pizz",
        "pizzicato", "harp", "erhu", "sitar", "koto", "guzheng", "oud", "bouzouki" },
      { "string", "violin" } },
    { Instrument::brass,
      { "brass", "horn", "horns", "trumpet", "trumpets", "trombone", "sax", "saxophone", "flute", "flutes", "woodwind",
        "woodwinds", "clarinet", "whistle", "duduk", "bansuri", "didgeridoo", "ocarina", "panflute", "shakuhachi", "oboe" },
      { "brass", "trumpet", "flute" } },
    { Instrument::bells,
      { "bell", "bells", "mallet", "mallets", "marimba", "vibraphone", "xylophone", "kalimba", "glockenspiel", "celesta",
        "lithophone", "balafon", "steelpan", "handpan" },
      { "mallet", "marimba", "kalimba" } },
    { Instrument::fx,
      { "fx", "sfx", "effect", "effects", "riser", "risers", "uplifter", "uplifters", "downlifter", "downlifters", "downer",
        "downers", "impact", "impacts", "sweep", "sweeps", "transition", "transitions", "whoosh", "swoosh", "foley", "noise",
        "texture", "textures", "atmos", "atmosphere", "atmospheres", "ambience", "drone", "drones", "reverse", "glitch",
        "zap", "laser", "splash", "water", "rain", "vinyl", "crackle", "braam", "ambient", "recording", "recordings", "field" },
      { "riser", "uplift", "downlift", "impact", "sweep", "whoosh", "foley", "water", "splash" } },
};

const Words drumWords { "drum", "drums", "beat", "beats", "breakbeat" };
const Words drumLoopWords { "loop", "loops", "fill", "fills", "groove", "grooves", "break", "breaks", "top", "tops", "full" };

std::optional<Instrument> findInstrument (const juce::StringArray& words)
{
    if ((containsAny (words, drumWords) && containsAny (words, drumLoopWords))
        || (containsAny (words, { "top", "tops" }) && containsAny (words, { "loop", "loops" }))
        || containsAny (words, { "breakbeat", "breakbeats", "drumloop", "drumloops", "toploop", "toploops" }))
        return Instrument::drums;

    for (auto& rule : rules)
        if (containsAny (words, rule.exact))
            return rule.instrument;

    for (auto& rule : rules)
        for (auto& w : words)
            for (auto* part : rule.inside)
                if (w.contains (part))
                    return rule.instrument;

    // Stems and folders that only say "drums".
    if (containsAny (words, { "drum", "drums", "fill", "fills", "top", "tops", "break", "breaks", "beat", "beats", "groove", "grooves" }))
        return Instrument::drums;
    return {};
}

std::optional<Kind> findKind (const juce::StringArray& words)
{
    for (int i = 0; i < words.size(); ++i)
        if (isOneOf (words[i], { "oneshot", "oneshots", "hit", "hits", "single", "singles" })
            || (words[i] == "one" && isOneOf (words[i + 1], { "shot", "shots" })))
            return Kind::oneShot;
    if (containsAny (words, { "loop", "loops", "looped", "drumloop", "toploop" }))
        return Kind::loop;
    return {};
}

bool isNumber (const juce::String& s) { return s.isNotEmpty() && s.containsOnly ("0123456789"); }

bool plausibleTempo (const int bpm) { return bpm >= 50 && bpm <= 250; }

// A tempo the name spells out: "126bpm", "126 BPM", "bpm126". Also the "80bmp" typo.
int markedTempo (const juce::StringArray& tokens)
{
    for (int i = 0; i < tokens.size(); ++i)
    {
        const auto t = tokens[i].toLowerCase();
        for (auto* unit : { "bpm", "bmp" })
        {
            int bpm = 0;
            if (t.endsWith (unit) && isNumber (t.dropLastCharacters (3)))
                bpm = t.dropLastCharacters (3).getIntValue();
            else if (t.startsWith (unit) && isNumber (t.substring (3)))
                bpm = t.substring (3).getIntValue();
            else if (t == unit && i > 0 && isNumber (tokens[i - 1]))
                bpm = tokens[i - 1].getIntValue();
            if (plausibleTempo (bpm))
                return bpm;
        }
    }
    return 0;
}

// A bare number in tempo range, like the 90 in "OS_4AM_90_Perc_Loop", or the 125 stuck to a word in "top125".
int bareTempo (const juce::StringArray& tokens)
{
    auto inRange = [] (const juce::String& n) { return n.length() >= 2 && n.length() <= 3 && n.getIntValue() >= 60 && n.getIntValue() <= 200; };
    for (auto& t : tokens)
        if (isNumber (t) && inRange (t))
            return t.getIntValue();
    for (auto& t : tokens)
    {
        const auto digits = t.retainCharacters ("0123456789");
        if (digits.length() == 3 && t.endsWith (digits) && t.dropLastCharacters (3).containsOnly ("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ")
            && inRange (digits))
            return digits.getIntValue();
    }
    return 0;
}

struct KeyReading
{
    Key key;
    bool bare = false;   // a lone uppercase letter such as "_A_", which could also be a variation name
};

std::optional<KeyReading> readKey (const juce::StringArray& tokens, const int i)
{
    const auto original = tokens[i];
    const auto t = original.toLowerCase();
    if (t.isEmpty() || t[0] < 'a' || t[0] > 'g')
        return {};

    constexpr int naturals[] { 9, 11, 0, 2, 4, 5, 7 };   // a b c d e f g
    int pitch = naturals[t[0] - 'a'];
    auto rest = t.substring (1);
    char accidental = 0;
    if (rest.startsWith ("#")) { accidental = '#'; ++pitch; rest = rest.substring (1); }
    else if (rest.startsWith ("sharp")) { accidental = '#'; ++pitch; rest = rest.substring (5); }
    else if (rest.startsWith ("flat")) { accidental = 'b'; --pitch; rest = rest.substring (4); }
    else if (rest.startsWith ("b")) { accidental = 'b'; --pitch; rest = rest.substring (1); }

    bool lookaheadMinor = false, lookaheadMajor = false;
    for (int j = i + 1; j <= i + 2 && j < tokens.size(); ++j)
    {
        const auto next = tokens[j].toLowerCase();
        lookaheadMinor = lookaheadMinor || isOneOf (next, { "min", "minor" });
        lookaheadMajor = lookaheadMajor || isOneOf (next, { "maj", "major" });
    }

    const bool upper = juce::CharacterFunctions::isUpperCase (original[0]);
    KeyReading reading;
    reading.key.tonic = (pitch + 12) % 12;

    if (isOneOf (rest, { "min", "minor" }))
        reading.key.minor = true;
    else if (isOneOf (rest, { "maj", "major" }))
        reading.key.minor = false;
    else if (rest == "m")
    {
        // "Em" or "C#m", but not "FM" or "am".
        if (! upper || original.getLastCharacter() != 'm')
            return {};
        reading.key.minor = true;
    }
    else if (rest.isNotEmpty())
        return {};
    else if (lookaheadMinor || lookaheadMajor)
        reading.key.minor = lookaheadMinor;
    else if (accidental == '#')
        reading.key.minor = false;
    else if (! upper)
        return {};
    else if (accidental == 'b')
        reading.key.minor = false;
    else
    {
        static const Words variationWords { "loop", "kit", "part", "take", "version", "ver", "var", "variation", "section", "mix", "pt" };
        if (i > 0 && isOneOf (tokens[i - 1].toLowerCase(), variationWords))
            return {};
        reading.bare = true;
    }
    return reading;
}

// Keys usually come last. A spelled-out key beats a lone letter: "C Min E Piano" is C minor.
std::optional<KeyReading> findKey (const juce::StringArray& tokens)
{
    std::optional<KeyReading> bare;
    for (int i = tokens.size(); --i >= 0;)
        if (auto k = readKey (tokens, i))
        {
            if (! k->bare)
                return k;
            if (! bare)
                bare = k;
        }
    return bare;
}

bool isUnpitchedDrum (const Instrument i)
{
    return i == Instrument::drums || i == Instrument::snare || i == Instrument::clap || i == Instrument::hihat
           || i == Instrument::cymbal;
}

bool isDrumHit (const Instrument i)
{
    return isUnpitchedDrum (i) || i == Instrument::kick || i == Instrument::tom || i == Instrument::percussion;
}

bool isGenericFolder (const juce::String& name)
{
    return isOneOf (name.toLowerCase().trim(),
                    { "samples", "sample", "packs", "pack", "audio", "wav", "wavs", "sounds", "splice", "sample packs" });
}
} // namespace

juce::String instrumentName (const Instrument i)
{
    switch (i)
    {
        case Instrument::drums: return "Drums";
        case Instrument::kick: return "Kick";
        case Instrument::snare: return "Snare";
        case Instrument::clap: return "Clap";
        case Instrument::hihat: return "Hi-hat";
        case Instrument::cymbal: return "Cymbal";
        case Instrument::tom: return "Tom";
        case Instrument::percussion: return "Percussion";
        case Instrument::bass808: return "808";
        case Instrument::bass: return "Bass";
        case Instrument::vocals: return "Vocals";
        case Instrument::guitar: return "Guitar";
        case Instrument::keys: return "Keys";
        case Instrument::synth: return "Synth";
        case Instrument::strings: return "Strings";
        case Instrument::brass: return "Brass & Winds";
        case Instrument::bells: return "Bells & Mallets";
        case Instrument::fx: return "FX";
        case Instrument::other: return "Other";
    }
    return {};
}

juce::String instrumentId (const Instrument i)
{
    static const char* ids[instrumentCount] { "drums", "kick", "snare", "clap", "hihat", "cymbal", "tom",
                                              "percussion", "808", "bass", "vocals", "guitar", "keys", "synth",
                                              "strings", "brass", "bells", "fx", "other" };
    return ids[(size_t) i];
}

std::optional<Instrument> instrumentFromId (const juce::String& id)
{
    for (int i = 0; i < instrumentCount; ++i)
        if (instrumentId ((Instrument) i) == id)
            return (Instrument) i;
    return {};
}

Sample corrected (Sample s, const Correction& c)
{
    s.instrument = c.instrument.value_or (s.instrument);
    s.kind = c.kind.value_or (s.kind);
    s.key = c.key.value_or (s.key);
    s.bpm = c.bpm.value_or (s.bpm);
    return s;
}

juce::String pitchName (const int pitchClass)
{
    static const char* names[] { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    return names[((pitchClass % 12) + 12) % 12];
}

juce::String Key::toString() const
{
    return isKnown() ? pitchName (tonic) + (minor ? "m" : "") : juce::String();
}

bool isIndexable (const juce::File& root, const juce::File& file)
{
    if (! file.hasFileExtension ("wav;aif;aiff;flac;mp3;ogg"))
        return false;
    const auto relative = file.getRelativePathFrom (root).replaceCharacter ('\\', '/');
    return ! relative.startsWith (".") && ! relative.contains ("/.");
}

Sample classify (const juce::File& root, const juce::File& file)
{
    Sample s;
    s.path = file.getFullPathName();
    s.name = file.getFileNameWithoutExtension();

    auto folders = juce::StringArray::fromTokens (file.getParentDirectory().getRelativePathFrom (root), "\\/", {});
    folders.removeString (".");
    folders.removeEmptyStrings();
    s.pack = root.getFileName();
    for (auto& f : folders)
        if (! isGenericFolder (f))
        {
            s.pack = f;
            break;
        }

    // Name first, then folders from the nearest to the library folder.
    juce::Array<juce::String> sources { s.name };
    for (int i = folders.size(); --i >= 0;)
        sources.add (folders[i]);

    s.instrument = Instrument::other;
    for (auto& source : sources)
        if (auto found = findInstrument (wordTokens (source)))
        {
            s.instrument = *found;
            break;
        }
    // "Chords" only says keys when no folder names another instrument, like a guitar pack's chord loops.
    if (s.instrument == Instrument::other)
        for (auto& source : sources)
            if (containsAny (wordTokens (source), { "chord", "chords" }))
            {
                s.instrument = Instrument::keys;
                break;
            }

    const auto nameTokens = rawTokens (s.name);
    const int marked = markedTempo (nameTokens);
    const int bare = marked == 0 ? bareTempo (nameTokens) : 0;
    s.bpm = marked != 0 ? marked : bare;
    for (int i = folders.size(); --i >= 0 && s.bpm == 0;)
    {
        const auto tokens = rawTokens (folders[i]);
        s.bpm = markedTempo (tokens);
        if (s.bpm == 0 && tokens.size() == 1 && isNumber (tokens[0]) && plausibleTempo (tokens[0].getIntValue()))
            s.bpm = tokens[0].getIntValue();
    }

    std::optional<Kind> kind;
    for (auto& source : sources)
        if ((kind = findKind (wordTokens (source))))
            break;
    s.kind = kind.value_or (marked != 0 || (bare != 0 && ! isDrumHit (s.instrument)) ? Kind::loop : Kind::oneShot);

    // On a single drum hit a plain number is a variation number, and a folder's tempo is the kit's.
    if (s.kind == Kind::oneShot && marked == 0 && isDrumHit (s.instrument) && s.instrument != Instrument::drums)
        s.bpm = 0;

    for (auto& source : sources)
        if (auto reading = findKey (rawTokens (source)))
        {
            if (reading->bare && isUnpitchedDrum (s.instrument))
                continue;
            s.key = reading->key;
            break;
        }
    return s;
}

bool Filter::isEmpty() const
{
    return text.trim().isEmpty() && ! kind && instruments.none() && tonic < 0 && mode == Mode::any && bpmLow == 0
           && bpmHigh == 0 && ! favoritesOnly;
}

bool matches (const Sample& s, const Filter& f, const bool isFavorite)
{
    if (f.favoritesOnly && ! isFavorite)
        return false;
    if (f.kind && s.kind != *f.kind)
        return false;
    if (f.instruments.any() && ! f.instruments.test ((size_t) s.instrument))
        return false;
    if (f.tonic >= 0 && s.key.tonic != f.tonic)
        return false;
    if (f.mode != Mode::any && (! s.key.isKnown() || s.key.minor != (f.mode == Mode::minor)))
        return false;
    if ((f.bpmLow > 0 || f.bpmHigh > 0)
        && (s.bpm == 0 || (f.bpmLow > 0 && s.bpm < f.bpmLow) || (f.bpmHigh > 0 && s.bpm > f.bpmHigh)))
        return false;

    for (auto& word : juce::StringArray::fromTokens (f.text, false))
        if (! s.name.containsIgnoreCase (word) && ! s.pack.containsIgnoreCase (word)
            && ! instrumentName (s.instrument).containsIgnoreCase (word))
            return false;
    return true;
}
} // namespace cratedig

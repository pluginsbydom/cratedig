// Checks what a user sees: how sounds are labelled, what each filter keeps, and that
// the library remembers folders, favorites and the tags the user set by hand.
//
//   CratedigTests                              run the checks
//   CratedigTests --report <folder>...         how the names in real folders are read
//   CratedigTests --dump <folder>...           one line per sound: instrument, type, tempo, key, path
//   CratedigTests --snapshot <png> [search]    draw the window with your library into a PNG
//   CratedigTests --icon <png>                 draw the app icon, assets/icon.png
//   CratedigTests --installer-art <folder>     draw the installer's icon, wizard panels and badges into installer/

#include "../src/PluginEditor.h"

#include <iostream>
#include <map>

using namespace cratedig;

namespace
{
int failures = 0;

void check (const bool ok, const juce::String& what)
{
    if (! ok)
    {
        ++failures;
        std::cout << "FAIL: " << what << "\n";
    }
}

struct Expect
{
    const char* path;   // relative to the library folder
    Instrument instrument;
    Kind kind;
    int bpm;
    const char* key;    // "" when none
    const char* pack = nullptr;
};

// Real names from Splice and other packs.
const Expect expectations[] {
    { "#Producersdiary Splice Exclusive 3/Diginoiz_-_PSE3_-_Drum_One_Shots/Diginoiz_-_PSE3_Kick_5.wav",
      Instrument::kick, Kind::oneShot, 0, "", "#Producersdiary Splice Exclusive 3" },
    { "4AM VIBE/Origin_Sound_-_4AM_VIBE/Drum_Loops/Perc_Loops/OS_4AM_90_Perc_Loop_Kingston_1.wav",
      Instrument::percussion, Kind::loop, 90, "" },
    { "Ambient Cinematic Guitars/Ambient_Cinematic_Guitars_repack/Guitar_Loops/77bpm_Groove2These/77bpm_Groove2These_Dry/"
      "ESM_Guitar_Loop_Ambient_Groove2These_77bpm_A_1_Dry_Emotional_Heartbreak_Sad_Boy_Downtempo.wav",
      Instrument::guitar, Kind::loop, 77, "A" },
    { "Axsens/JON_SINE_sample_pack/JON_SINE_guitar_loops/JON_SINE_guitar_loop_electric_dry_picky_126_Dmin.wav",
      Instrument::guitar, Kind::loop, 126, "Dm" },
    { "Chilled RnB & Soul/Chilled_RnB___Soul_2/FX/LSCRS_Fx_Water_110BPM.wav", Instrument::fx, Kind::loop, 110, "" },
    { "Denny White Vocal Sample Pack/DENNY_WHITE_sample_pack/DENNY_WHITE_guitar/DENNY_WHITE_acoustic_guitar_dry/"
      "DENNY_WHITE_guitar_acoustic_dry_jack_128_D.wav",
      Instrument::guitar, Kind::loop, 128, "D" },
    { "Flamenco Essentials - Guitars Vol. 1/Audio/Loops/Guitar/GIO_GVO_105_guitar_riff_donostia_rumba_Fmaj.wav",
      Instrument::guitar, Kind::loop, 105, "F" },
    { "Fusion Vocal Pop/Dropgun_Samples_-_Fusion_Vocal_Pop/FVP_kit5_104_f#_harmonic_minor/loops/FVP_kit5_drop_waterdrop_loop_104.wav",
      Instrument::fx, Kind::loop, 104, "F#m" },
    { "Highstrung/AudeoB_x_-_Highstrung_Vol.1_-_R&B/82_BPM/Loop_2/Dry/ABHS_Electric_Guitar_Loop_Sunday_Drive_Full_Em_82BPM_Dry.wav",
      Instrument::guitar, Kind::loop, 82, "Em" },
    { "Melodic Trap & Smooth Rnb/FL_Kit_02_105BPM_F#/One_Shots/Kit_02_Kick_01.wav", Instrument::kick, Kind::oneShot, 0, "F#" },
    { "Cymatics - 808 Mob/Drums - One Shots/808s/Cymatics - 808 Mob 808 1 - C.wav", Instrument::bass808, Kind::oneShot, 0, "C" },
    { "Cymatics - 808 Mob/Drums - One Shots/Claps/Cymatics - 808 Mob Clap 1.wav", Instrument::clap, Kind::oneShot, 0, "" },
    { "Cymatics - 808 Mob/Drums - Loops/Full Drum Loops/Cymatics - 808 Mob Full Drum Loop 2 - 90 BPM.wav",
      Instrument::drums, Kind::loop, 90, "" },
    { "Cymatics - 808 Mob/Drums - Loops/Hi Hat Loops/Cymatics - 808 Mob Hihat Loop 2 - 140 BPM.wav",
      Instrument::hihat, Kind::loop, 140, "" },
    { "Samples/packs/MEMPHIS TYPE BEATS/OS/loops/drum_loops_no_kick_loops/OS_MEM2_160_drum_loop_no_kick_slide.wav",
      Instrument::drums, Kind::loop, 160, "", "MEMPHIS TYPE BEATS" },
    { "Essential Flamenco Guitars/WAV_ACID_Essential_Flamenco_Guitars/Essential_Flamenco_Guitars/125bpm/Emin/AStrum_125_Emin_PL_1.wav",
      Instrument::guitar, Kind::loop, 125, "Em" },
    { "Vocal Phonk 3/DS/One_Shots/Melodic_One_Shots/Synth_One_Shots/Cowbell_One_Shots/DS_VP3_synth_cowbell_closed_A.wav",
      Instrument::percussion, Kind::oneShot, 0, "A" },
    { "UK Bass/91V/loops/Vocal_Loops/Rap_Vocals/Wet/91V_UKB_134_vocal_hook_male_rap_hard_new_funk_star_wet.wav",
      Instrument::vocals, Kind::loop, 134, "" },
    { "Tech House Hype/PM/01._Drums/Kicks/TH_Kick_20.wav", Instrument::kick, Kind::oneShot, 0, "" },
    { "World Class Percussion Vol. 2/World_Class_Percussion_2/Conga/WCP2_Conga_Loop_80bmp_12.wav", Instrument::percussion, Kind::loop, 80, "" },
    { "Jack House/SM_White_Label_-_Jack_House_-_Wav/top_loops/jh_top125_pumper.wav", Instrument::drums, Kind::loop, 125, "" },
    { "Water and Aquatic Bible/PebbleDropSplash_SFXB.4803.wav", Instrument::fx, Kind::oneShot, 0, "" },
    { "Winter Tropical House/Construction_Kits/Construction_Kit_02/Dry/PR_WTH_Kit_02_Dry_110bpm_Water_Stream.wav",
      Instrument::fx, Kind::loop, 110, "" },
    { "Melodic Techno 2/DS/One_Shots/Drum_One_Shots/Fills/DS_MT2_124_drum_fill_one_shot_door.wav", Instrument::drums, Kind::oneShot, 124, "" },
    { "Lakeshore/MO/loops/vocal_loops/MO_AP_148_vocal_loop_parsec_angel_Amaj.wav", Instrument::vocals, Kind::loop, 148, "A" },
    { "Night Rider 2/DBK/oneshots/sax_oneshots/DBK_NR2_120_sax_solo_oneshot_cold_start_Emin.wav", Instrument::brass, Kind::oneShot, 120, "Em" },
    { "Sounds of KSHMR Vol 5/DHARMA/One_Shots/Kicks/Pop_Kicks/KSHMR_sok5_kick_pop_modern.wav", Instrument::kick, Kind::oneShot, 0, "" },
    { "Speed Garage/DS/One_Shots/FX_One_Shots/Risers/DS_SG_fx_riser_everything_chop.wav", Instrument::fx, Kind::oneShot, 0, "" },
    { "Dream Pop/SKU#SM-1011-FL-R_-_Dream_Pop_-_WAV/one-shots/drum_hits/snare/dp_snare_live_supercrisp.wav", Instrument::snare, Kind::oneShot, 0, "" },
    { "Loops/Synth/Bright_Pad_Loop_A_120.wav", Instrument::synth, Kind::loop, 120, "" },
    { "Keys/Lofi_Rhodes_Chords_90_C#m.wav", Instrument::keys, Kind::loop, 90, "C#m" },
    { "Bass/Reese_Bass_174_Bb.wav", Instrument::bass, Kind::loop, 174, "A#" },
    { "Essential Flamenco Guitars/WAV/Essential_Flamenco_Guitars/130bpm/Emin/Chord_130_Emin_PL_2.wav", Instrument::guitar, Kind::loop, 130, "Em" },
    { "Melody Pack/Chords/Warm_Chords_90_F.wav", Instrument::keys, Kind::loop, 90, "F" },
    { "Cymatics - Serenity Guitar Loops/Loop Stems and MIDI/Cymatics - I Want to Give Up - 130 BPM C Min/Cymatics - I Want to Give Up - 130 BPM C Min E Piano.wav",
      Instrument::keys, Kind::loop, 130, "Cm" },
    { "KSHMR/Sounds of KSHMR Vol. 4/Instruments/Human Whistle/One Shots/KSHMR Whistle One Shot 09 (G#m).wav", Instrument::brass, Kind::oneShot, 0, "G#m" },
    { "UNISON/Unison Loop Pack/Funk/Unison Funk - 1 - 100bpm - Tops.wav", Instrument::drums, Kind::loop, 100, "" },
};

void classifierReadsNames()
{
    const juce::File root ("C:\\Library");
    for (auto& e : expectations)
    {
        const auto s = classify (root, root.getChildFile (e.path));
        const juce::String where = juce::String (e.path).fromLastOccurrenceOf ("/", false, false);
        check (s.instrument == e.instrument, where + ": instrument " + instrumentName (s.instrument) + ", expected " + instrumentName (e.instrument));
        check (s.kind == e.kind, where + ": kind");
        check (s.bpm == e.bpm, where + ": bpm " + juce::String (s.bpm) + ", expected " + juce::String (e.bpm));
        check (s.key.toString() == e.key, where + ": key '" + s.key.toString() + "', expected '" + e.key + "'");
        if (e.pack != nullptr)
            check (s.pack == e.pack, where + ": pack '" + s.pack + "'");
    }
}

void filtersKeepTheRightSounds()
{
    const juce::File root ("C:\\Library");
    const auto kick = classify (root, root.getChildFile ("Crate Pack/One_Shots/Kick_Punchy.wav"));
    const auto loop = classify (root, root.getChildFile ("Crate Pack/Loops/Guitar_Loop_Warm_120_Am.wav"));

    Filter f;
    check (f.isEmpty() && matches (kick, f, false) && matches (loop, f, false), "an empty filter keeps everything");

    f.kind = Kind::loop;
    check (! matches (kick, f, false) && matches (loop, f, false), "Loops keeps only loops");

    f = {};
    f.instruments.set ((size_t) Instrument::kick);
    f.instruments.set ((size_t) Instrument::snare);
    check (matches (kick, f, false) && ! matches (loop, f, false), "instrument chips combine");

    f = {};
    f.tonic = 9;
    check (matches (loop, f, false) && ! matches (kick, f, false), "a tonic drops sounds without a key");
    f.mode = Mode::major;
    check (! matches (loop, f, false), "A major does not keep A minor");
    f.tonic = -1;
    f.mode = Mode::minor;
    check (matches (loop, f, false), "any minor key");

    f = {};
    f.bpmLow = 110;
    f.bpmHigh = 125;
    check (matches (loop, f, false) && ! matches (kick, f, false), "tempo range");
    f.bpmHigh = 119;
    check (! matches (loop, f, false), "tempo above the range");

    f = {};
    f.text = "warm GUITAR";
    check (matches (loop, f, false) && ! matches (kick, f, false), "every search word must match, in any case");
    f.text = "kick pack";
    check (matches (kick, f, false), "search looks at the pack and instrument too");

    f = {};
    f.favoritesOnly = true;
    check (matches (kick, f, true) && ! matches (kick, f, false), "favorites");
}

void libraryRemembersFoldersAndFavorites()
{
    const auto temp = juce::File::createTempFile ("cratedig");
    const auto sounds = temp.getChildFile ("Sounds");
    const auto storage = temp.getChildFile ("Storage");
    for (auto* p : { "Pack A/Kicks/Kick_1.wav", "Pack A/Loops/Perc_Loop_120.wav", "Pack B/Vox_Cm_90.aif", "Pack B/readme.txt",
                     "Pack B/.hidden/Kick_2.wav" })
    {
        sounds.getChildFile (p).create();
        sounds.getChildFile (p).replaceWithText ("x");
    }

    {
        Library library (storage);
        library.addFolder (sounds);
        library.waitForScan();
        const auto samples = library.samples();
        check (samples->size() == 3, "finds the 3 sounds and skips other files, found " + juce::String ((int) samples->size()));
        library.toggleFavorite (sounds.getChildFile ("Pack A/Kicks/Kick_1.wav").getFullPathName());
    }
    {
        Library reopened (storage);
        check (reopened.folders() == juce::Array<juce::File> { sounds }, "folders are remembered");
        reopened.waitForScan();
        check (reopened.samples()->size() == 3, "the reopened library has the sounds");
        check (reopened.isFavorite (sounds.getChildFile ("Pack A/Kicks/Kick_1.wav").getFullPathName()), "favorites are remembered");

        sounds.getChildFile ("Pack A/Loops/Perc_Loop_120.wav").deleteFile();
        reopened.rescan();
        reopened.waitForScan();
        check (reopened.samples()->size() == 2, "rescan drops deleted sounds");

        reopened.removeFolder (sounds);
        reopened.waitForScan();
        check (reopened.samples()->empty(), "removing the folder removes its sounds");
    }
    temp.deleteRecursively();
}

void correctionsReplaceWhatTheNameSays()
{
    const juce::File root ("C:\\Library");
    const auto s = classify (root, root.getChildFile ("Keys/Lofi_Rhodes_Chords_90_C#m.wav"));

    const auto same = corrected (s, {});
    check (same.instrument == Instrument::keys && same.kind == Kind::loop && same.bpm == 90 && same.key.toString() == "C#m",
           "an empty correction keeps what the name says");

    const auto edited = corrected (s, { .instrument = Instrument::synth, .kind = Kind::oneShot, .key = Key { 9, true }, .bpm = 120 });
    check (edited.instrument == Instrument::synth && edited.kind == Kind::oneShot && edited.key.toString() == "Am" && edited.bpm == 120,
           "a correction replaces every field it sets");

    const auto cleared = corrected (s, { .key = Key {}, .bpm = 0 });
    check (! cleared.key.isKnown() && cleared.bpm == 0, "a correction can say there is no key and no tempo");
    check (cleared.instrument == Instrument::keys && cleared.kind == Kind::loop && cleared.path == s.path,
           "fields a correction leaves empty keep what the name says");
}

void libraryKeepsCorrections()
{
    const auto temp = juce::File::createTempFile ("cratedig");
    const auto sounds = temp.getChildFile ("Sounds");
    const auto storage = temp.getChildFile ("Storage");
    for (auto* p : { "Pack/Keys/Rhodes_Chords_90_C#m.wav", "Pack/Loops/Guitar_Loop_120_Dm.wav", "Pack/Kicks/Kick_1.wav" })
    {
        sounds.getChildFile (p).create();
        sounds.getChildFile (p).replaceWithText ("x");
    }
    const auto rhodes = sounds.getChildFile ("Pack/Keys/Rhodes_Chords_90_C#m.wav").getFullPathName();
    const auto guitar = sounds.getChildFile ("Pack/Loops/Guitar_Loop_120_Dm.wav").getFullPathName();
    const auto kick = sounds.getChildFile ("Pack/Kicks/Kick_1.wav").getFullPathName();

    auto find = [] (const Library& library, const juce::String& path)
    {
        for (auto& s : *library.samples())
            if (s.path == path)
                return s;
        return Sample {};
    };
    auto showsEdits = [&] (const Library& library, const juce::String& when)
    {
        const auto r = find (library, rhodes), g = find (library, guitar);
        check (r.instrument == Instrument::synth && r.kind == Kind::oneShot && r.key.toString() == "Am" && r.bpm == 120,
               when + ": the edited instrument, type, key and tempo show");
        check (! g.key.isKnown() && g.bpm == 0 && g.instrument == Instrument::guitar && g.kind == Kind::loop,
               when + ": no key and no tempo show, the rest stays detected");
        check (find (library, kick).instrument == Instrument::kick, when + ": unedited sounds keep what the name says");
    };

    {
        Library library (storage);
        library.addFolder (sounds);
        library.waitForScan();
        library.setCorrection (rhodes, { .instrument = Instrument::synth, .kind = Kind::oneShot, .key = Key { 9, true }, .bpm = 120 });
        library.setCorrection (guitar, { .key = Key {}, .bpm = 0 });
        showsEdits (library, "after editing");

        library.rescan();
        library.waitForScan();
        showsEdits (library, "after a rescan");
    }
    {
        Library reopened (storage);
        reopened.waitForScan();
        showsEdits (reopened, "after reopening");

        reopened.setCorrection (rhodes, {});
        const auto r = find (reopened, rhodes);
        check (r.instrument == Instrument::keys && r.kind == Kind::loop && r.key.toString() == "C#m" && r.bpm == 90,
               "resetting brings back what the name says");
        check (reopened.correctionFor (rhodes).isEmpty(), "a reset sound has no correction");
    }
    check (Library (storage).correctionFor (rhodes).isEmpty(), "a reset is remembered");

    // settings.json is the user's file and may hold anything.
    const auto settings = storage.getChildFile ("settings.json");
    auto writeSettings = [&] (const juce::String& corrections)
    {
        settings.replaceWithText ("{\"folders\": [" + juce::JSON::toString (sounds.getFullPathName()) + "], \"corrections\": " + corrections + "}");
    };
    writeSettings ("\"nonsense\"");
    {
        Library library (storage);
        library.waitForScan();
        check (find (library, rhodes).key.toString() == "C#m", "a corrections list that is not a list is ignored");
    }
    writeSettings ("{" + juce::JSON::toString (rhodes) + ": {\"instrument\": \"tuba\", \"kind\": 7, \"key\": \"H#\", \"bpm\": \"fast\"}, "
                   + juce::JSON::toString (guitar) + ": [1, 2], "
                   + juce::JSON::toString (kick) + ": {\"bpm\": 5000, \"key\": \"Em\"}}");
    {
        Library library (storage);
        library.waitForScan();
        const auto r = find (library, rhodes);
        check (r.instrument == Instrument::keys && r.kind == Kind::loop && r.key.toString() == "C#m" && r.bpm == 90,
               "unknown values in a correction are dropped");
        check (library.correctionFor (rhodes).isEmpty() && library.correctionFor (guitar).isEmpty(), "unreadable corrections are forgotten");
        const auto k = find (library, kick);
        check (k.key.toString() == "Em" && k.bpm == 0, "the readable fields of a correction still apply");
    }
    temp.deleteRecursively();
}

// Picking a sound plays it out of the plugin once, then it stops.
void previewPlaysThroughTheOutput()
{
    const auto wav = juce::File::createTempFile (".wav");
    {
        juce::WavAudioFormat format;
        std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::FileOutputStream> (wav);
        auto writer = format.createWriterFor (stream, juce::AudioFormatWriterOptions().withSampleRate (44100).withNumChannels (1).withBitsPerSample (16));
        juce::AudioBuffer<float> tone (1, 4410);
        for (int i = 0; i < tone.getNumSamples(); ++i)
            tone.setSample (0, i, 0.5f * std::sin (0.06f * (float) i));
        writer->writeFromAudioSampleBuffer (tone, 0, tone.getNumSamples());
    }

    Processor processor;
    processor.prepareToPlay (48000, 512);
    juce::AudioBuffer<float> block (2, 512);
    juce::MidiBuffer midi;
    auto loudness = [&] (int blocks)
    {
        float peak = 0;
        for (int b = 0; b < blocks; ++b)
        {
            juce::Thread::sleep (2);
            processor.processBlock (block, midi);
            peak = juce::jmax (peak, block.getMagnitude (0, 512), block.getMagnitude (1, 512));
        }
        return peak;
    };

    check (loudness (4) == 0, "silent before anything is picked");
    check (processor.preview.play (wav), "the preview opens a wav");
    check (loudness (20) > 0.1f, "a picked sound is heard");
    loudness (60);
    check (loudness (10) == 0 && ! processor.preview.isPlaying(), "it stops at its end");
    processor.preview.play (wav);
    check (loudness (10) > 0.1f, "picking it again plays it again");
    processor.preview.stop();
    loudness (2);
    check (loudness (4) == 0, "stop silences it");
    processor.releaseResources();
    wav.deleteFile();
}

int report (const juce::StringArray& folders, const bool dump)
{
    std::map<Instrument, int> byInstrument;
    int total = 0, loops = 0, withKey = 0, withTempo = 0, loopsWithTempo = 0;
    juce::StringArray others;
    for (auto& folder : folders)
    {
        const juce::File root (folder);
        for (const auto& entry : juce::RangedDirectoryIterator (root, true, "*", juce::File::findFiles))
        {
            if (! isIndexable (root, entry.getFile()) || entry.isHidden())
                continue;
            const auto s = classify (root, entry.getFile());
            ++total;
            byInstrument[s.instrument]++;
            loops += s.kind == Kind::loop;
            withKey += s.key.isKnown();
            withTempo += s.bpm > 0;
            loopsWithTempo += s.kind == Kind::loop && s.bpm > 0;
            if (s.instrument == Instrument::other)
                others.add (entry.getFile().getRelativePathFrom (root));
            if (dump)
                std::cout << instrumentName (s.instrument) << "\t" << (s.kind == Kind::loop ? "loop" : "one-shot") << "\t" << s.bpm << "\t" << s.key.toString() << "\t" << entry.getFile().getRelativePathFrom (root) << "\n";
        }
    }
    auto pct = [total] (int n) { return juce::String (100.0 * n / juce::jmax (1, total), 1) + "%"; };
    std::cout << total << " sounds, " << loops << " loops (" << pct (loops) << "), key " << pct (withKey) << ", tempo "
              << pct (withTempo) << ", loops with tempo " << loopsWithTempo << "/" << loops << "\n";
    for (auto& [instrument, n] : byInstrument)
        std::cout << "  " << instrumentName (instrument) << ": " << n << " (" << pct (n) << ")\n";
    std::cout << "Unlabelled examples:\n";
    juce::Random rng (1);
    for (int i = 0; i < juce::jmin (25, others.size()); ++i)
        std::cout << "  " << others[rng.nextInt (others.size())] << "\n";
    return 0;
}

int snapshot (const juce::File& png, const juce::String& query)
{
    Processor processor;
    processor.library->waitForScan();
    processor.filter.text = query;
    std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());
    editor->setSize (1320, 820);
    juce::MessageManager::getInstance()->runDispatchLoopUntil (300);
    editor->keyPressed (juce::KeyPress (juce::KeyPress::downKey));
    // Waveforms start loading when a row is first drawn, and an offscreen window only draws when asked.
    for (int pass = 0; pass < 2; ++pass)
    {
        editor->createComponentSnapshot (editor->getLocalBounds());
        juce::MessageManager::getInstance()->runDispatchLoopUntil (1500);
    }
    const auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, 1.0f);
    png.deleteFile();
    juce::FileOutputStream out (png);
    juce::PNGImageFormat().writeImageToStream (image, out);
    processor.preview.stop();
    std::cout << "Wrote " << png.getFullPathName() << "\n";
    return 0;
}

bool writePng (const juce::Image& image, const juce::File& file)
{
    file.deleteFile();
    juce::FileOutputStream out (file);
    return out.openedOk() && juce::PNGImageFormat().writeImageToStream (image, out);
}

// The installer's art: cratedig.ico, the wizard's side panel and its header badge at 100..200% scale.
int installerArt (const juce::File& folder)
{
    folder.createDirectory();
    bool ok = true;

    for (const int percent : { 100, 125, 150, 175, 200 })
    {
        const auto s = (float) percent / 100.0f;
        const auto w = juce::roundToInt (164 * s), h = juce::roundToInt (314 * s);
        juce::Image side (juce::Image::ARGB, w, h, true);
        {
            juce::Graphics g (side);
            g.setGradientFill (juce::ColourGradient (palette::raised, 0, 0, palette::ink, 0, (float) h, false));
            g.fillAll();
            drawLogo (g, juce::Rectangle<float> (96 * s, 96 * s).withCentre ({ (float) w / 2, 86 * s }));

            // A short stack of instrument chips, like the filters.
            const Instrument chips[] { Instrument::kick, Instrument::bass808, Instrument::keys, Instrument::vocals, Instrument::synth };
            for (int i = 0; i < 5; ++i)
            {
                const auto chip = juce::Rectangle<float> (14 * s, (160 + 14 * (float) i) * s, ((float) w - 28 * s) * (1.0f - 0.13f * (float) i), 9 * s);
                g.setColour (instrumentColour (chips[i]).withAlpha (0.85f));
                g.fillRoundedRectangle (chip, 4.5f * s);
            }

            g.setColour (palette::text);
            g.setFont (font (27 * s, Weight::semibold));
            g.drawText ("Cratedig", juce::Rectangle<float> (14 * s, 236 * s, (float) w - 28 * s, 32 * s), juce::Justification::left);
            g.setColour (palette::muted);
            g.setFont (font (12.5f * s));
            g.drawText ("dig through your own sounds", juce::Rectangle<float> (14 * s, 268 * s, (float) w - 20 * s, 18 * s),
                        juce::Justification::left);
        }
        ok &= writePng (side, folder.getChildFile ("wizard-" + juce::String (percent) + ".png"));
        ok &= writePng (appIcon (juce::roundToInt (55 * s)), folder.getChildFile ("badge-" + juce::String (percent) + ".png"));
    }

    // An .ico of PNG frames, which Windows reads from Vista on.
    const int sizes[] { 256, 64, 48, 32, 24, 16 };
    juce::Array<juce::MemoryBlock> frames;
    for (const auto size : sizes)
    {
        juce::MemoryOutputStream png;
        juce::PNGImageFormat().writeImageToStream (appIcon (size), png);
        frames.add (png.getMemoryBlock());
    }
    juce::MemoryOutputStream ico;
    ico.writeShort (0);
    ico.writeShort (1);
    ico.writeShort ((short) frames.size());
    auto offset = 6 + 16 * frames.size();
    for (int i = 0; i < frames.size(); ++i)
    {
        const auto dim = (char) (sizes[i] >= 256 ? 0 : sizes[i]);
        ico.writeByte (dim);
        ico.writeByte (dim);
        ico.writeByte (0);       // no palette
        ico.writeByte (0);
        ico.writeShort (1);      // planes
        ico.writeShort (32);     // bits per pixel
        ico.writeInt ((int) frames[i].getSize());
        ico.writeInt (offset);
        offset += (int) frames[i].getSize();
    }
    for (const auto& frame : frames)
        ico.write (frame.getData(), frame.getSize());
    ok &= folder.getChildFile ("cratedig.ico").replaceWithData (ico.getData(), ico.getDataSize());

    std::cout << (ok ? "Wrote" : "Could not write") << " the installer art in " << folder.getFullPathName() << "\n";
    return ok ? 0 : 1;
}
} // namespace

int main (int argc, char** argv)
{
    const juce::ScopedJuceInitialiser_GUI gui;
    juce::StringArray args;
    for (int i = 1; i < argc; ++i)
        args.add (juce::CharPointer_UTF8 (argv[i]));

    if (args[0] == "--report")
        return report ({ args.begin() + 1, args.size() - 1 }, false);
    if (args[0] == "--dump")
        return report ({ args.begin() + 1, args.size() - 1 }, true);
    if (args[0] == "--icon")
        return writePng (appIcon (1024), juce::File (args[1])) ? 0 : 1;
    if (args[0] == "--installer-art")
        return installerArt (juce::File (args[1]));
    if (args[0] == "--snapshot")
        return snapshot (juce::File (args[1]), args[2]);

    classifierReadsNames();
    filtersKeepTheRightSounds();
    libraryRemembersFoldersAndFavorites();
    correctionsReplaceWhatTheNameSays();
    libraryKeepsCorrections();
    previewPlaysThroughTheOutput();
    std::cout << (failures == 0 ? "All checks passed\n" : juce::String (failures) + " checks failed\n");
    return failures == 0 ? 0 : 1;
}

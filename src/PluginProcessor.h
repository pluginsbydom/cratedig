#pragma once

#include "Library.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>

namespace cratedig
{
// Plays the sound being previewed into the host, once through.
class Preview
{
public:
    Preview();
    ~Preview();

    bool play (const juce::File&);
    void stop();
    bool isPlaying() const { return transport.isPlaying(); }
    juce::File currentFile() const { return current; }
    double position() const { return transport.getCurrentPosition(); }
    double length() const { return transport.getLengthInSeconds(); }

    void prepare (double sampleRate, int blockSize);
    void render (juce::AudioBuffer<float>&);
    void release() { transport.releaseResources(); }

    juce::AudioFormatManager formats;

private:
    juce::TimeSliceThread readAhead { "Cratedig preview" };
    juce::AudioTransportSource transport;
    std::unique_ptr<juce::AudioFormatReaderSource> source;
    juce::File current;
};

class Processor : public juce::AudioProcessor
{
public:
    Processor();

    void prepareToPlay (double sampleRate, int blockSize) override;
    void releaseResources() override { preview.release(); }
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Cratedig"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // The project's tempo, or 0 when the host does not say.
    double hostTempo() const { return tempo.load(); }

    juce::SharedResourcePointer<Library> library;
    Preview preview;
    std::atomic<float> volume { 0.8f };

    // What the window showed last, so closing and reopening it keeps the search.
    Filter filter;
    int sort = 0;
    bool foldersOpen = false;
    bool sortDescending = false;

private:
    std::atomic<double> tempo { 0 };
    juce::SmoothedValue<float> gain;
};
} // namespace cratedig

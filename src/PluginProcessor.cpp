#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace cratedig
{
Preview::Preview()
{
    formats.registerBasicFormats();
    readAhead.startThread (juce::Thread::Priority::normal);
}

Preview::~Preview()
{
    transport.setSource (nullptr);
}

bool Preview::play (const juce::File& file, const bool loop)
{
    std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));
    if (reader == nullptr)
        return false;

    const auto rate = reader->sampleRate;
    auto next = std::make_unique<juce::AudioFormatReaderSource> (reader.release(), true);
    next->setLooping (loop);
    transport.setSource (next.get(), 32768, &readAhead, rate, 2);
    source = std::move (next);
    current = file;
    transport.setPosition (0);
    transport.start();
    return true;
}

void Preview::stop()
{
    transport.stop();
    transport.setPosition (0);
}

void Preview::prepare (const double sampleRate, const int blockSize)
{
    transport.prepareToPlay (blockSize, sampleRate);
}

void Preview::render (juce::AudioBuffer<float>& buffer)
{
    transport.getNextAudioBlock (juce::AudioSourceChannelInfo (buffer));
}

Processor::Processor()
    : juce::AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
}

void Processor::prepareToPlay (const double sampleRate, const int samplesPerBlock)
{
    preview.prepare (sampleRate, samplesPerBlock);
    gain.reset (sampleRate, 0.03);
    gain.setCurrentAndTargetValue (volume.load());
}

bool Processor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    midi.clear();
    if (auto* head = getPlayHead())
        if (const auto position = head->getPosition())
            tempo = position->getBpm().orFallback (0.0);

    buffer.clear();
    preview.render (buffer);
    gain.setTargetValue (volume.load());
    gain.applyGain (buffer, buffer.getNumSamples());
}

juce::AudioProcessorEditor* Processor::createEditor() { return new Editor (*this); }

void Processor::getStateInformation (juce::MemoryBlock& data)
{
    juce::XmlElement xml ("Cratedig");
    xml.setAttribute ("volume", (double) volume.load());
    copyXmlToBinary (xml, data);
}

void Processor::setStateInformation (const void* data, const int size)
{
    if (const auto xml = getXmlFromBinary (data, size))
        volume = (float) juce::jlimit (0.0, 1.0, xml->getDoubleAttribute ("volume", 0.8));
}
} // namespace cratedig

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new cratedig::Processor(); }

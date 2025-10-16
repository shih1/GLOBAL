#include "PluginProcessor.h"
#include "PluginEditor.h"

RatioTuneAudioProcessor::RatioTuneAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
    int numVoices = 8;
    for (int i = 0; i < numVoices; ++i)
        synth.addVoice(new RatioSynthVoice());

    synth.addSound(new RatioSynthSound());
}

RatioTuneAudioProcessor::~RatioTuneAudioProcessor()
{
}

const juce::String RatioTuneAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool RatioTuneAudioProcessor::acceptsMidi() const
{
    return true;
}

bool RatioTuneAudioProcessor::producesMidi() const
{
    return false;
}

bool RatioTuneAudioProcessor::isMidiEffect() const
{
    return false;
}

double RatioTuneAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int RatioTuneAudioProcessor::getNumPrograms()
{
    return 1;
}

int RatioTuneAudioProcessor::getCurrentProgram()
{
    return 0;
}

void RatioTuneAudioProcessor::setCurrentProgram(int index)
{
}

const juce::String RatioTuneAudioProcessor::getProgramName(int index)
{
    return {};
}

void RatioTuneAudioProcessor::changeProgramName(int index, const juce::String &newName)
{
}

void RatioTuneAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    synth.setCurrentPlaybackSampleRate(sampleRate);

    for (int i = 0; i < synth.getNumVoices(); ++i)
    {
        if (auto *voice = dynamic_cast<RatioSynthVoice *>(synth.getVoice(i)))
        {
            voice->prepareToPlay(sampleRate, samplesPerBlock, getTotalNumOutputChannels());
        }
    }
}

void RatioTuneAudioProcessor::releaseResources()
{
}

bool RatioTuneAudioProcessor::isBusesLayoutSupported(const BusesLayout &layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono() && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    return true;
}

void RatioTuneAudioProcessor::processBlock(juce::AudioBuffer<float> &buffer, juce::MidiBuffer &midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    auto totalNumInputChannels = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, buffer.getNumSamples());

    // Update all voices with current parameters
    for (int i = 0; i < synth.getNumVoices(); ++i)
    {
        if (auto *voice = dynamic_cast<RatioSynthVoice *>(synth.getVoice(i)))
        {
            voice->updateParams(apvts);
        }
    }

    synth.renderNextBlock(buffer, midiMessages, 0, buffer.getNumSamples());
    // Update mono mode state
    isMonoMode = *apvts.getRawParameterValue("MONO_MODE") > 0.5f;

    // Handle mono mode - keep only the most recently triggered voice
    if (isMonoMode)
    {
        int mostRecentVoice = -1;

        // Find the most recently started voice
        for (int i = synth.getNumVoices() - 1; i >= 0; --i)
        {
            if (auto *voice = synth.getVoice(i))
            {
                if (voice->isVoiceActive())
                {
                    if (mostRecentVoice == -1)
                    {
                        mostRecentVoice = i;
                    }
                    else
                    {
                        // Stop this voice, keep only the most recent
                        voice->stopNote(0.0f, false);
                    }
                }
            }
        }
    }
}

bool RatioTuneAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor *RatioTuneAudioProcessor::createEditor()
{
    return new RatioTuneAudioProcessorEditor(*this);
}

void RatioTuneAudioProcessor::getStateInformation(juce::MemoryBlock &destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void RatioTuneAudioProcessor::setStateInformation(const void *data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));

    if (xmlState.get() != nullptr)
        if (xmlState->hasTagName(apvts.state.getType()))
            apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

juce::AudioProcessorValueTreeState::ParameterLayout RatioTuneAudioProcessor::createParameters()
{
    using namespace juce;

    std::vector<std::unique_ptr<RangedAudioParameter>> params;

    // Tuning Controls
    params.push_back(std::make_unique<AudioParameterFloat>(
        "BASE_FREQUENCY", "Base Frequency (Hz)",
        NormalisableRange<float>(20.0f, 880.0f, 0.01f),
        440.0f));

    params.push_back(std::make_unique<AudioParameterInt>(
        "NOTES_PER_OCTAVE", "Notes Per Octave",
        1, 96,
        12));

    // ADSR Controls
    params.push_back(std::make_unique<AudioParameterFloat>("ATTACK", "Attack", NormalisableRange<float>(0.001f, 2.0f, 0.001f), 0.01f));
    params.push_back(std::make_unique<AudioParameterFloat>("DECAY", "Decay", NormalisableRange<float>(0.001f, 2.0f, 0.001f), 0.2f));
    params.push_back(std::make_unique<AudioParameterFloat>("SUSTAIN", "Sustain", NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.7f));
    params.push_back(std::make_unique<AudioParameterFloat>("RELEASE", "Release", NormalisableRange<float>(0.001f, 3.0f, 0.001f), 0.5f));

    params.push_back(std::make_unique<AudioParameterBool>("MONO_MODE", "Mono Mode", false));
    return {params.begin(), params.end()};
}

double getFrequencyFromMIDINote(int midiNote, float baseFreq, int notesPerOctave)
{
    int offsetFromA4 = midiNote - 69; // A4 = MIDI note 69 = 440 Hz
    return baseFreq * std::pow(2.0, offsetFromA4 / static_cast<double>(notesPerOctave));
}

juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter()
{
    return new RatioTuneAudioProcessor();
}
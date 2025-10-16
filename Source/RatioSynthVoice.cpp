#include "RatioSynthVoice.h"

RatioSynthVoice::RatioSynthVoice()
{
}

void RatioSynthVoice::startNote(int midiNoteNumber, float velocity,
                                juce::SynthesiserSound *, int /*currentPitchWheelPosition*/)
{
  if (!baseFreqParam || !notesPerOctaveParam)
    return;

  double frequency = getFrequencyFromMIDINote(
      midiNoteNumber,
      *baseFreqParam,
      static_cast<int>(*notesPerOctaveParam));

  osc.setFrequency(static_cast<float>(frequency));
  adsr.noteOn();
}

void RatioSynthVoice::stopNote(float velocity, bool allowTailOff)
{
  adsr.noteOff();

  if (!allowTailOff || !adsr.isActive())
    clearCurrentNote();
}

void RatioSynthVoice::renderNextBlock(juce::AudioBuffer<float> &outputBuffer, int startSample, int numSamples)
{
  if (!adsr.isActive())
    return;

  juce::AudioBuffer<float> synthBuffer(outputBuffer.getNumChannels(), numSamples);
  synthBuffer.clear();

  juce::dsp::AudioBlock<float> audioBlock(synthBuffer);
  juce::dsp::ProcessContextReplacing<float> context(audioBlock);
  osc.process(context);

  adsr.applyEnvelopeToBuffer(synthBuffer, 0, numSamples);

  for (int channel = 0; channel < outputBuffer.getNumChannels(); ++channel)
  {
    outputBuffer.addFrom(channel, startSample, synthBuffer, channel, 0, numSamples);
  }

  if (!adsr.isActive())
    clearCurrentNote();
}

void RatioSynthVoice::prepareToPlay(double sampleRate, int samplesPerBlock, int outputChannels)
{
  currentSampleRate = sampleRate;

  juce::dsp::ProcessSpec spec{
      sampleRate,
      static_cast<juce::uint32>(samplesPerBlock),
      static_cast<juce::uint32>(outputChannels)};

  osc.prepare(spec);

  // Sawtooth wave
  osc.initialise([](float x)
                 { return juce::jmap(x,
                                     float(-juce::MathConstants<float>::pi),
                                     float(juce::MathConstants<float>::pi),
                                     -1.0f, 1.0f); });

  adsr.setSampleRate(sampleRate);
}

void RatioSynthVoice::updateParams(juce::AudioProcessorValueTreeState &apvts)
{
  baseFreqParam = apvts.getRawParameterValue("BASE_FREQUENCY");
  notesPerOctaveParam = apvts.getRawParameterValue("NOTES_PER_OCTAVE");

  juce::ADSR::Parameters env{
      *apvts.getRawParameterValue("ATTACK"),
      *apvts.getRawParameterValue("DECAY"),
      *apvts.getRawParameterValue("SUSTAIN"),
      *apvts.getRawParameterValue("RELEASE")};

  adsr.setParameters(env);
}
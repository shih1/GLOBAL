#pragma once

#include <JuceHeader.h>

class RatioSynthSound : public juce::SynthesiserSound
{
public:
  bool appliesToNote(int) override { return true; }
  bool appliesToChannel(int) override { return true; }
};

class RatioSynthVoice : public juce::SynthesiserVoice
{
public:
  RatioSynthVoice();

  bool canPlaySound(juce::SynthesiserSound *) override { return true; }

  void startNote(int midiNoteNumber, float velocity,
                 juce::SynthesiserSound *, int currentPitchWheelPosition) override;

  void stopNote(float velocity, bool allowTailOff) override;

  void pitchWheelMoved(int newPitchWheelValue) override {}
  void controllerMoved(int controllerNumber, int newControllerValue) override {}

  void renderNextBlock(juce::AudioBuffer<float> &outputBuffer, int startSample, int numSamples) override;

  void prepareToPlay(double sampleRate, int samplesPerBlock, int outputChannels);

  void updateParams(juce::AudioProcessorValueTreeState &apvts);

private:
  juce::dsp::Oscillator<float> osc;
  juce::ADSR adsr;

  std::atomic<float> *baseFreqParam = nullptr;
  std::atomic<float> *notesPerOctaveParam = nullptr;

  bool monoMode = false;

  double currentSampleRate = 44100.0;
};

// Frequency mapping function declaration
double getFrequencyFromMIDINote(int midiNote, float baseFreq, int notesPerOctave);
#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class MidiKeyboardDisplay : public juce::Component
{
public:
  MidiKeyboardDisplay();
  void paint(juce::Graphics &g) override;
  void setNoteOn(int midiNote, bool isOn);
  void resized() override;

private:
  std::array<bool, 128> noteStates;
  int startNote = 36; // C2
  int endNote = 96;   // C7

  struct KeyInfo
  {
    int note;
    bool isBlack;
    juce::Rectangle<float> bounds;
  };

  std::vector<KeyInfo> keys;
  void calculateKeyPositions();
  bool isBlackKey(int midiNote);
};

class RatioTuneAudioProcessorEditor : public juce::AudioProcessorEditor,
                                      private juce::Timer
{
public:
  RatioTuneAudioProcessorEditor(RatioTuneAudioProcessor &);
  ~RatioTuneAudioProcessorEditor() override;

  void paint(juce::Graphics &) override;
  void resized() override;

private:
  void timerCallback() override;
  juce::String generateRatioDisplay(int N);
  juce::String approximateToRational(double value, int maxDenominator = 1000);
  void updateMidiKeyboard();

  RatioTuneAudioProcessor &processor;

  juce::Slider baseFreqSlider, notesPerOctaveSlider;
  juce::Slider attackSlider, decaySlider, sustainSlider, releaseSlider;
  juce::Slider monoModeSlider;

  juce::Label monoModeLabel;
  juce::Label baseFreqLabel, notesPerOctaveLabel;
  juce::Label attackLabel, decayLabel, sustainLabel, releaseLabel;

  juce::AudioProcessorValueTreeState::SliderAttachment baseFreqAttachment;
  juce::AudioProcessorValueTreeState::SliderAttachment notesPerOctaveAttachment;
  juce::AudioProcessorValueTreeState::SliderAttachment attackAttachment;
  juce::AudioProcessorValueTreeState::SliderAttachment decayAttachment;
  juce::AudioProcessorValueTreeState::SliderAttachment sustainAttachment;
  juce::AudioProcessorValueTreeState::SliderAttachment releaseAttachment;
  juce::AudioProcessorValueTreeState::SliderAttachment monoModeAttachment;

  juce::TextEditor ratioDisplay;
  MidiKeyboardDisplay midiKeyboard;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RatioTuneAudioProcessorEditor)
};
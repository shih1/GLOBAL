#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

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

  RatioTuneAudioProcessor &processor;

  juce::Slider baseFreqSlider, notesPerOctaveSlider;
  juce::Slider attackSlider, decaySlider, sustainSlider, releaseSlider;

  juce::Label baseFreqLabel, notesPerOctaveLabel;
  juce::Label attackLabel, decayLabel, sustainLabel, releaseLabel;

  juce::AudioProcessorValueTreeState::SliderAttachment baseFreqAttachment;
  juce::AudioProcessorValueTreeState::SliderAttachment notesPerOctaveAttachment;
  juce::AudioProcessorValueTreeState::SliderAttachment attackAttachment;
  juce::AudioProcessorValueTreeState::SliderAttachment decayAttachment;
  juce::AudioProcessorValueTreeState::SliderAttachment sustainAttachment;
  juce::AudioProcessorValueTreeState::SliderAttachment releaseAttachment;

  juce::TextEditor ratioDisplay;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RatioTuneAudioProcessorEditor)
};
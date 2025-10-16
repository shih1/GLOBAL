#include "PluginProcessor.h"
#include "PluginEditor.h"

RatioTuneAudioProcessorEditor::RatioTuneAudioProcessorEditor(RatioTuneAudioProcessor &p)
    : AudioProcessorEditor(&p), processor(p),
      baseFreqAttachment(p.apvts, "BASE_FREQUENCY", baseFreqSlider),
      notesPerOctaveAttachment(p.apvts, "NOTES_PER_OCTAVE", notesPerOctaveSlider),
      attackAttachment(p.apvts, "ATTACK", attackSlider),
      decayAttachment(p.apvts, "DECAY", decaySlider),
      sustainAttachment(p.apvts, "SUSTAIN", sustainSlider),
      releaseAttachment(p.apvts, "RELEASE", releaseSlider)
{
  setSize(600, 500);

  // Setup sliders
  for (auto *comp : {&baseFreqSlider, &notesPerOctaveSlider,
                     &attackSlider, &decaySlider, &sustainSlider, &releaseSlider})
  {
    addAndMakeVisible(*comp);
    comp->setSliderStyle(juce::Slider::LinearBar);
    comp->setTextBoxStyle(juce::Slider::TextBoxRight, false, 80, 20);
  }

  // Setup labels
  auto setupLabel = [this](juce::Label &label, const juce::String &text)
  {
    addAndMakeVisible(label);
    label.setText(text, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centredLeft);
    label.setFont(juce::Font(14.0f));
    label.setColour(juce::Label::textColourId, juce::Colours::white);
  };

  setupLabel(baseFreqLabel, "Base Frequency");
  setupLabel(notesPerOctaveLabel, "Notes Per Octave");
  setupLabel(attackLabel, "Attack");
  setupLabel(decayLabel, "Decay");
  setupLabel(sustainLabel, "Sustain");
  setupLabel(releaseLabel, "Release");

  // Setup ratio display
  addAndMakeVisible(ratioDisplay);
  ratioDisplay.setMultiLine(true);
  ratioDisplay.setReadOnly(true);
  ratioDisplay.setScrollbarsShown(true);
  ratioDisplay.setCaretVisible(false);
  ratioDisplay.setFont(juce::Font("Courier New", 13.0f, juce::Font::plain));
  ratioDisplay.setColour(juce::TextEditor::textColourId, juce::Colours::lime);
  ratioDisplay.setColour(juce::TextEditor::backgroundColourId, juce::Colours::black);
  ratioDisplay.setColour(juce::TextEditor::outlineColourId, juce::Colours::grey);

  startTimerHz(2); // Update ratio display 2x/sec
}

RatioTuneAudioProcessorEditor::~RatioTuneAudioProcessorEditor()
{
  stopTimer();
}

void RatioTuneAudioProcessorEditor::paint(juce::Graphics &g)
{
  g.fillAll(juce::Colour(0xff1a1a1a));

  g.setColour(juce::Colours::white);
  g.setFont(juce::Font(24.0f, juce::Font::bold));
  g.drawText("RatioTune", 10, 10, 200, 30, juce::Justification::centredLeft);

  g.setFont(juce::Font(12.0f));
  g.setColour(juce::Colours::grey);
  g.drawText("Microtonal Frequency Mapper", 10, 35, 250, 20, juce::Justification::centredLeft);
}

void RatioTuneAudioProcessorEditor::resized()
{
  auto bounds = getLocalBounds();
  auto topSection = bounds.removeFromTop(70);
  bounds.removeFromTop(5);

  auto controlsArea = bounds.removeFromTop(180);
  controlsArea.reduce(10, 0);

  auto rowHeight = 28;
  auto labelWidth = 130;

  auto createRow = [&](juce::Label &label, juce::Slider &slider)
  {
    auto row = controlsArea.removeFromTop(rowHeight);
    label.setBounds(row.removeFromLeft(labelWidth));
    slider.setBounds(row.reduced(5, 2));
    controlsArea.removeFromTop(2);
  };

  createRow(baseFreqLabel, baseFreqSlider);
  createRow(notesPerOctaveLabel, notesPerOctaveSlider);
  createRow(attackLabel, attackSlider);
  createRow(decayLabel, decaySlider);
  createRow(sustainLabel, sustainSlider);
  createRow(releaseLabel, releaseSlider);

  bounds.removeFromTop(10);
  ratioDisplay.setBounds(bounds.reduced(10));
}

void RatioTuneAudioProcessorEditor::timerCallback()
{
  auto *notesParam = processor.apvts.getRawParameterValue("NOTES_PER_OCTAVE");
  if (!notesParam)
    return;

  int notes = static_cast<int>(*notesParam);
  ratioDisplay.setText(generateRatioDisplay(notes), juce::dontSendNotification);
}

juce::String RatioTuneAudioProcessorEditor::generateRatioDisplay(int N)
{
  juce::String text;
  text += "Interval Ratios for " + juce::String(N) + " notes per octave:\n";
  text += juce::String::repeatedString("=", 50) + "\n\n";

  for (int i = 0; i <= N; ++i)
  {
    double ratio = std::pow(2.0, static_cast<double>(i) / N);
    auto rational = approximateToRational(ratio);

    juce::String line = "Step " + juce::String(i).paddedLeft('0', 2) + ": ";
    line += rational.paddedRight(' ', 12);
    line += " (" + juce::String(ratio, 4) + ")";

    if (i == 0)
      line += "  [Unison]";
    else if (i == N)
      line += "  [Octave]";

    text += line + "\n";
  }

  return text;
}

juce::String RatioTuneAudioProcessorEditor::approximateToRational(double value, int maxDenominator)
{
  // Continued fractions algorithm
  if (value < 0.0001)
    return "0/1";

  int sign = (value < 0) ? -1 : 1;
  value = std::abs(value);

  // Starting values for continued fraction
  int h1 = 1, h2 = 0;
  int k1 = 0, k2 = 1;
  double b = value;

  for (int i = 0; i < 20; ++i) // Max 20 iterations
  {
    int a = static_cast<int>(std::floor(b));

    int h = a * h1 + h2;
    int k = a * k1 + k2;

    if (k > maxDenominator)
      break;

    h2 = h1;
    h1 = h;
    k2 = k1;
    k1 = k;

    double diff = std::abs(value - static_cast<double>(h) / k);
    if (diff < 0.00001)
      break;

    b = 1.0 / (b - a);

    if (b > 1000000.0)
      break;
  }

  int numerator = sign * h1;
  int denominator = k1;

  // Simplify the fraction
  int gcd = std::abs(numerator);
  int temp = denominator;
  while (temp != 0)
  {
    int r = gcd % temp;
    gcd = temp;
    temp = r;
  }

  if (gcd > 1)
  {
    numerator /= gcd;
    denominator /= gcd;
  }

  return juce::String(numerator) + "/" + juce::String(denominator);
}
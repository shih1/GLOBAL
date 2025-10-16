#include "PluginProcessor.h"
#include "PluginEditor.h"

// ============================================================================
// MidiKeyboardDisplay Implementation
// ============================================================================

MidiKeyboardDisplay::MidiKeyboardDisplay()
{
  noteStates.fill(false);
  calculateKeyPositions();
}

void MidiKeyboardDisplay::setNoteOn(int midiNote, bool isOn)
{
  if (midiNote >= 0 && midiNote < 128)
  {
    noteStates[midiNote] = isOn;
    repaint();
  }
}

bool MidiKeyboardDisplay::isBlackKey(int midiNote)
{
  int note = midiNote % 12;
  return (note == 1 || note == 3 || note == 6 || note == 8 || note == 10);
}

void MidiKeyboardDisplay::calculateKeyPositions()
{
  keys.clear();

  auto bounds = getLocalBounds().toFloat();
  int numWhiteKeys = 0;

  // Count white keys
  for (int note = startNote; note <= endNote; ++note)
  {
    if (!isBlackKey(note))
      numWhiteKeys++;
  }

  float whiteKeyWidth = bounds.getWidth() / numWhiteKeys;
  float whiteKeyHeight = bounds.getHeight();
  float blackKeyWidth = whiteKeyWidth * 0.6f;
  float blackKeyHeight = whiteKeyHeight * 0.6f;

  float xPos = 0.0f;

  // Create white keys first
  for (int note = startNote; note <= endNote; ++note)
  {
    if (!isBlackKey(note))
    {
      KeyInfo key;
      key.note = note;
      key.isBlack = false;
      key.bounds = juce::Rectangle<float>(xPos, 0, whiteKeyWidth, whiteKeyHeight);
      keys.push_back(key);
      xPos += whiteKeyWidth;
    }
  }

  // Create black keys on top
  xPos = 0.0f;
  int whiteKeyIndex = 0;
  for (int note = startNote; note <= endNote; ++note)
  {
    if (!isBlackKey(note))
    {
      // Check if next note is black
      if (note + 1 <= endNote && isBlackKey(note + 1))
      {
        KeyInfo key;
        key.note = note + 1;
        key.isBlack = true;
        key.bounds = juce::Rectangle<float>(
            xPos + whiteKeyWidth - blackKeyWidth * 0.5f,
            0,
            blackKeyWidth,
            blackKeyHeight);
        keys.push_back(key);
      }
      xPos += whiteKeyWidth;
    }
  }
}

void MidiKeyboardDisplay::resized()
{
  calculateKeyPositions();
}

void MidiKeyboardDisplay::paint(juce::Graphics &g)
{
  g.fillAll(juce::Colours::black);

  // Draw white keys first
  for (const auto &key : keys)
  {
    if (!key.isBlack)
    {
      bool isPressed = noteStates[key.note];
      g.setColour(isPressed ? juce::Colours::lightblue : juce::Colours::white);
      g.fillRect(key.bounds.reduced(1.0f));

      g.setColour(juce::Colours::black);
      g.drawRect(key.bounds, 1.0f);
    }
  }

  // Draw black keys on top
  for (const auto &key : keys)
  {
    if (key.isBlack)
    {
      bool isPressed = noteStates[key.note];
      g.setColour(isPressed ? juce::Colours::cyan : juce::Colours::black);
      g.fillRect(key.bounds);

      g.setColour(juce::Colours::grey);
      g.drawRect(key.bounds, 1.0f);
    }
  }
}

// ============================================================================
// RatioTuneAudioProcessorEditor Implementation
// ============================================================================

RatioTuneAudioProcessorEditor::RatioTuneAudioProcessorEditor(RatioTuneAudioProcessor &p)
    : AudioProcessorEditor(&p), processor(p),
      baseFreqAttachment(p.apvts, "BASE_FREQUENCY", baseFreqSlider),
      notesPerOctaveAttachment(p.apvts, "NOTES_PER_OCTAVE", notesPerOctaveSlider),
      attackAttachment(p.apvts, "ATTACK", attackSlider),
      decayAttachment(p.apvts, "DECAY", decaySlider),
      sustainAttachment(p.apvts, "SUSTAIN", sustainSlider),
      releaseAttachment(p.apvts, "RELEASE", releaseSlider),
      monoModeAttachment(p.apvts, "MONO_MODE", monoModeSlider)

{
  setSize(700, 600);

  // Setup rotary knobs
  for (auto *comp : {&baseFreqSlider, &notesPerOctaveSlider,
                     &attackSlider, &decaySlider, &sustainSlider, &releaseSlider})
  {
    addAndMakeVisible(*comp);
    comp->setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    comp->setTextBoxStyle(juce::Slider::TextBoxBelow, false, 80, 20);
    comp->setColour(juce::Slider::rotarySliderFillColourId, juce::Colours::cyan);
    comp->setColour(juce::Slider::thumbColourId, juce::Colours::white);
  }

  // Setup labels
  auto setupLabel = [this](juce::Label &label, const juce::String &text)
  {
    addAndMakeVisible(label);
    label.setText(text, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setFont(juce::Font(13.0f, juce::Font::bold));
    label.setColour(juce::Label::textColourId, juce::Colours::white);
  };

  setupLabel(baseFreqLabel, "Base Freq");
  setupLabel(notesPerOctaveLabel, "Notes/Oct");
  setupLabel(attackLabel, "Attack");
  setupLabel(decayLabel, "Decay");
  setupLabel(sustainLabel, "Sustain");
  setupLabel(releaseLabel, "Release");

  addAndMakeVisible(monoModeSlider);
  monoModeSlider.setSliderStyle(juce::Slider::LinearHorizontal);
  monoModeSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
  monoModeSlider.setColour(juce::Slider::trackColourId, juce::Colours::grey);
  monoModeSlider.setColour(juce::Slider::thumbColourId, juce::Colours::cyan);

  setupLabel(monoModeLabel, "MONO");

  // Setup ratio display
  addAndMakeVisible(ratioDisplay);
  ratioDisplay.setMultiLine(true);
  ratioDisplay.setReadOnly(true);
  ratioDisplay.setScrollbarsShown(true);
  ratioDisplay.setCaretVisible(false);
  ratioDisplay.setFont(juce::Font("Courier New", 12.0f, juce::Font::plain));
  ratioDisplay.setColour(juce::TextEditor::textColourId, juce::Colours::lime);
  ratioDisplay.setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xff0a0a0a));
  ratioDisplay.setColour(juce::TextEditor::outlineColourId, juce::Colours::grey);

  // Setup MIDI keyboard display
  addAndMakeVisible(midiKeyboard);

  startTimerHz(30); // Update 30x/sec for smooth MIDI display
}

RatioTuneAudioProcessorEditor::~RatioTuneAudioProcessorEditor()
{
  stopTimer();
}

void RatioTuneAudioProcessorEditor::paint(juce::Graphics &g)
{
  g.fillAll(juce::Colour(0xff1a1a1a));

  // Header
  g.setColour(juce::Colours::white);
  g.setFont(juce::Font(28.0f, juce::Font::bold));
  g.drawText("GLOBAL", 15, 10, 250, 35, juce::Justification::centredLeft);

  g.setFont(juce::Font(12.0f));
  g.setColour(juce::Colours::grey);
  g.drawText("Microtonal Frequency Mapper", 15, 40, 280, 20, juce::Justification::centredLeft);

  g.setFont(juce::Font(14.0f, juce::Font::bold));
  g.setColour(juce::Colours::lightgrey);

  int sectionLabelY = 55;
  g.drawText("TUNING", 15, sectionLabelY, 100, 20, juce::Justification::centredLeft);
  g.drawText("ENVELOPE", 180, sectionLabelY, 100, 20, juce::Justification::centredLeft);
  g.drawText("INTERVAL RATIOS", 420, sectionLabelY, 200, 20, juce::Justification::centredLeft);
}

void RatioTuneAudioProcessorEditor::resized()
{
  auto bounds = getLocalBounds();

  // Reserve space for header
  bounds.removeFromTop(70);

  // Knobs section
  auto knobsArea = bounds.removeFromTop(140);
  knobsArea.reduce(10, 0);

  int knobSize = 90;
  int spacing = 10;

  auto createKnobWithLabel = [&](juce::Label &label, juce::Slider &slider)
  {
    auto knobArea = knobsArea.removeFromLeft(knobSize + spacing);
    label.setBounds(knobArea.removeFromTop(20));
    slider.setBounds(knobArea.withHeight(knobSize));
  };

  // Tuning knobs
  createKnobWithLabel(baseFreqLabel, baseFreqSlider);
  createKnobWithLabel(notesPerOctaveLabel, notesPerOctaveSlider);

  knobsArea.removeFromLeft(20); // Gap between sections

  // ADSR knobs
  createKnobWithLabel(attackLabel, attackSlider);
  createKnobWithLabel(decayLabel, decaySlider);
  createKnobWithLabel(sustainLabel, sustainSlider);
  createKnobWithLabel(releaseLabel, releaseSlider);

  bounds.removeFromTop(10);

  // Ratio display on the right
  auto ratioArea = bounds.removeFromRight(260);
  ratioArea.reduce(10, 0);
  ratioDisplay.setBounds(ratioArea.removeFromTop(bounds.getHeight() - 100));

  // MIDI keyboard at bottom
  bounds.removeFromTop(10);
  auto keyboardArea = bounds.reduced(10, 0);
  keyboardArea.removeFromBottom(10);

  auto monoArea = keyboardArea.removeFromLeft(100);
  monoModeLabel.setBounds(monoArea.removeFromTop(20));
  monoModeSlider.setBounds(monoArea.removeFromTop(30).reduced(5, 0));

  midiKeyboard.setBounds(keyboardArea);
}

void RatioTuneAudioProcessorEditor::timerCallback()
{
  auto *notesParam = processor.apvts.getRawParameterValue("NOTES_PER_OCTAVE");
  if (notesParam)
  {
    int notes = static_cast<int>(*notesParam);
    static int lastNotes = -1;
    if (notes != lastNotes)
    {
      ratioDisplay.setText(generateRatioDisplay(notes), juce::dontSendNotification);
      lastNotes = notes;
    }
  }

  updateMidiKeyboard();
}

void RatioTuneAudioProcessorEditor::updateMidiKeyboard()
{
  // Get active notes from synth
  for (int i = 0; i < 128; ++i)
  {
    bool isNoteOn = false;

    // Check all synth voices for this note
    for (int v = 0; v < processor.synth.getNumVoices(); ++v)
    {
      if (auto *voice = processor.synth.getVoice(v))
      {
        if (voice->isVoiceActive() && voice->getCurrentlyPlayingNote() == i)
        {
          isNoteOn = true;
          break;
        }
      }
    }

    midiKeyboard.setNoteOn(i, isNoteOn);
  }
}

juce::String RatioTuneAudioProcessorEditor::generateRatioDisplay(int N)
{
  juce::String text;
  text += "Intervals for " + juce::String(N) + "-EDO:\n";
  text += juce::String::repeatedString("=", 35) + "\n\n";

  for (int i = 0; i <= N; ++i)
  {
    double ratio = std::pow(2.0, static_cast<double>(i) / N);
    auto rational = approximateToRational(ratio);

    juce::String line = "Step " + juce::String(i).paddedLeft('0', 2) + ": ";
    line += rational.paddedRight(' ', 10);
    line += " (" + juce::String(ratio, 3) + ")";

    if (i == 0)
      line += " *";
    else if (i == N)
      line += " *";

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

  for (int i = 0; i < 20; ++i)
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
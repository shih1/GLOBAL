# RatioTune - Modular Microtonal Frequency Mapper

VST3/AU/Standalone plugin built with JUCE 8/C++ for microtonal exploration using equal divisions of the octave with rational approximation display.

## Core Implementation

**Frequency Mapping:**

```cpp
f(n) = baseFreq × 2^((midiNote - 69) / notesPerOctave)
```

**Key Components:**

- 1-96 equal divisions per octave
- Base frequency: 20-880 Hz (A4 reference)
- Sawtooth oscillator + ADSR envelope
- 8-voice polyphony
- Real-time rational approximation via continued fractions

**Rational Approximation:**
Displays interval ratios (e.g., `3/2`, `5/4`) for current EDO system using denominators up to 1000.

## Project Structure

- `PluginProcessor.h/cpp` - Audio processing and parameter management
- `PluginEditor.h/cpp` - GUI implementation with ratio display
- `RatioSynthVoice.h/cpp` - Synthesizer voice with microtonal tuning

**Build:** CMake with JUCE 8.x

## Typical EDO Applications

- **12-EDO**: Standard equal temperament
- **19-EDO**: Good just intonation approximation
- **31-EDO**: Quarter-comma meantone
- **53-EDO**: Historical Turkish/Arabic systems

The continued fractions algorithm provides musically meaningful ratio representations for understanding harmonic relationships in alternative tuning systems.

# RatioTune

**Microtonal Synth and Tuning Explorer**

---

## Overview

- **Formats**: VST3, AU, Standalone
- **Purpose**: Play and explore custom tunings with equal divisions of the octave (EDO)
- **Tuning Range**: 1 to 96 notes per octave
- **Base Frequency**: Adjustable A4 reference (20 Hz to 880 Hz)
- **Synth Type**: Mono, sine wave oscillator with ADSR envelope
- **Ratio Display**: Real-time rational approximations (e.g. 3/2, 5/4)
- **Approximation Method**: Continued fractions (max denominator: 1000)

---

## Example EDO Systems

| EDO | Description                                |
| --- | ------------------------------------------ |
| 12  | Standard Western tuning                    |
| 19  | Approximates just intervals better than 12 |
| 31  | Historical European meantone tuning        |
| 53  | Found in Turkish and Arabic traditions     |

---

## Requirements

- **MIDI Controller**: Required for input
- **Plugin Host**: Needed for VST3/AU use
- **Standalone**: Works without a DAW

---

## Usage Notes

- Select any EDO value from 1–96
- Adjust A4 tuning base between 20 Hz and 880 Hz
- Synth produces clean sine tones for clarity in pitch perception
- Visual ratio display helps understand interval relationships



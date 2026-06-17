# Magma Five

A JUCE/CMake VST3 synth project inspired by the public design language of Genki Instruments' Katla: five rotating voices, unison stacks, per-voice motion, sub oscillators, filter movement, wavefolding, saturation, stereo spread, and a plate-style reverb.

This is **not** an official Genki product and does **not** copy Katla's DSP, firmware, branding, panel, presets, or trade dress. It is a from-scratch, educational/software-synth approximation of the broad ideas: voice rotation, imperfect pitch motion, harmonic folding, and volcanic texture.

## What is implemented

- 5 independent voices
- Voice modes:
  - Round Robin Forward
  - Round Robin Backward
  - Round Robin Random
  - Unison Staccato
  - Unison Legato
  - Mono Stack
- Morphing oscillator: sine → triangle → saw → square
- Per-voice sub oscillator
- Per-voice low-pass filter
- Amp envelope and modulation envelope
- Per-voice LFO
- Drift, wow, flutter, random pitch embers, amp/filter ash events
- Phase warp
- Wavefolder
- Saturation/drive
- Stereo spread
- JUCE plate-ish reverb
- Generic JUCE editor exposing all parameters

## What is not implemented yet

- MPE
- External audio inputs per voice
- True analog modeling of Katla's signal path
- Custom graphical panel
- Preset browser
- Host-tempo sync divisions for LFO/envelope times

## Build on Windows for Waveform / VST3

Prerequisites:

1. Install CMake 3.22 or newer.
2. Install Visual Studio 2022 with the **Desktop development with C++** workload.
3. Make sure Git is installed, because the CMake file downloads JUCE automatically.

From a Developer PowerShell:

```powershell
cd path\to\MagmaFive
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

The built VST3 will land somewhere like:

```text
build\MagmaFive_artefacts\Release\VST3\Magma Five.vst3
```

Copy `Magma Five.vst3` to:

```text
C:\Program Files\Common Files\VST3\
```

Then rescan plugins in Waveform.

## First patch recipe

Try this for a broad, living pad/drone:

- Voice Mode: Round Robin Forward
- Wave Morph: 0.45
- Sub Level: 0.22
- Filter Cutoff: 1600 Hz
- Resonance: 0.35
- Attack: 0.06 s
- Decay: 0.8 s
- Sustain: 0.75
- Release: 2.5 s
- Drift: 0.25
- Wow: 0.18
- Flutter: 0.05
- Pitch Embers: 0.15
- Amp/Air Ash: 0.12
- Phase Warp: 0.20
- Wavefold: 0.18
- Drive: 0.30
- Stereo Spread: 0.85
- Plate Reverb: 0.30

Feed it slow minor chords, then run it through delay/reverb pedals or your DAW chain. It should breathe like a basalt lung.

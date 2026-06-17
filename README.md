# Magma Five v0.5 - Presets + Performance MIDI

A from-scratch JUCE/CMake VST3 synth by Murmer Labs. It is designed as a legally safe, behavior-inspired five-voice unstable hybrid synth, not an official Genki/Katla product or clone.

## v0.5 changes

- Adds factory presets selectable from the plugin panel and host program menu.
- Adds original Murmer preset names: Idle Current, Black Glass Organ, Detroit Ash Pad, Labyrinth Choir, Monolith Bass, The 95 Lead, House Lights Drone, and Ruin Bloom.
- Adds four performance macro controls: Pulse, Tremble, Ruin, and Skyline.
- Adds deeper MIDI response: pitch bend, mod wheel, aftertouch/channel pressure, sustain pedal, expression pedal CC11, brightness/filter CC74, and breath/tremble CC2.
- Keeps the custom Murmer-style visual UI from v0.4.
- Keeps the five-voice activity indicators, voice rotation/unison modes, sub oscillator, host-sync LFO, looping envelope behavior, stereo dirt, drive, spread, and plate reverb.

## Install/update

Upload/replace these files in your GitHub repo:

```text
Source/PluginEditor.cpp
Source/PluginEditor.h
Source/PluginProcessor.cpp
Source/PluginProcessor.h
CMakeLists.txt
README.md
.github/workflows/build-windows-vst3.yml
```

After the GitHub Action turns green, download the `MagmaFive-Windows-VST3` artifact. If the artifact contains a ZIP, unzip it. Copy `Magma Five.vst3` to:

```text
C:\Program Files\Common Files\VST3
```

Then rescan plugins in Waveform.

## MIDI performance map

```text
Notes: normal MIDI note input from Waveform clips or your keyboard
Pitch bend: range set by BEND RNG
CC1 Mod Wheel: vibrato + filter motion, scaled by MOD VIB and MOD FILT
CC2 Breath: extra Tremble instability
CC11 Expression: output expression pedal
CC64 Sustain: sustain pedal hold/release
CC74 Brightness: filter brightness, centered around untouched/default behavior
Aftertouch / channel pressure: filter opening, scaled by PRESSURE
```

## Legal / design boundary

This project does not include Genki branding, Katla branding, firmware, schematics, exact parameter mapping, protected UI/trade dress, presets, source code, samples, or product identity. It approximates broad public-facing synth behaviors only: five-voice rotation/unison, unstable pitch/amp/filter behavior, sub oscillator, modulation, distortion-style shaping, stereo spread, reverb, and MIDI performance response.

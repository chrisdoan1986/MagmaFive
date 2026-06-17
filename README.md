# Magma Five v0.4 - Murmer Panel UI

A from-scratch JUCE/CMake VST3 synth by Murmer Labs. It is designed as a legally safe, behavior-inspired five-voice unstable hybrid synth, not an official Genki/Katla product or clone.

## v0.4 changes

- Adds a custom Murmer-style visual UI instead of the generic JUCE parameter list.
- Groups controls into Voice Core, Filter, Envelope/Motion, Living Drift, Drive/Space, and MIDI Control sections.
- Adds five voice activity indicators across the top panel.
- Keeps MIDI clip/keyboard playback, pitch bend, mod wheel, aftertouch, and sustain pedal behavior from v0.3.
- Keeps the safer cloud build workflow: Windows 2022, Visual Studio 2022 generator, and artifact packaging.

## Install/update

Upload/replace `Source/PluginEditor.cpp`, `Source/PluginEditor.h`, `Source/PluginProcessor.cpp`, `Source/PluginProcessor.h`, `CMakeLists.txt`, and this README in your GitHub repo.

After the GitHub Action turns green, download the `MagmaFive-Windows-VST3` artifact, unzip it, and copy `Magma Five.vst3` to:

```text
C:\Program Files\Common Files\VST3
```

Then rescan plugins in Waveform.

## Legal / design boundary

This project does not include Genki branding, Katla branding, firmware, schematics, exact parameter mapping, protected UI/trade dress, presets, source code, samples, or product identity. It approximates broad public-facing synth behaviors only: five-voice rotation/unison, unstable pitch/amp/filter behavior, sub oscillator, modulation, distortion-style shaping, stereo spread, reverb, and MIDI performance response.

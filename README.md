# BASS ASCEND

JUCE audio effect plugin for multiband saturation and bass enhancement. The
plugin now has a custom section-based interface, three-band drive and level
controls, independent sub saturation, white/pink noise with level and tone
controls, one-shot transient triggering, separate clip controls, analog-style
harmonic controls, chorus, phaser, a waveform display, and output meters.

## Build

Requirements: CMake 3.22+, a C++17 compiler, Git, and the platform build tools
needed by JUCE. CMake fetches JUCE 8.0.6 on the first configure.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

The build produces VST3 and Standalone targets.

## DSP notes

- Each saturation band has its own drive and output level. Split points remain
  adjustable.
- The sub control blends a low-passed signal and has its own saturation and
  cutoff controls; it does not synthesize missing subharmonics.
- Texture supports white and filtered pink noise, level, high/low-pass EQ, and
  a semitone spectral shift. The shift changes its filter band; it is not a
  pitch-shifter.
- WAV, AIFF, FLAC, and OGG one-shots can be selected or dragged onto the
  transient page. They trigger from the input transient detector and have
  level, attack, decay, threshold, and millisecond shift controls. Loaded
  samples are not embedded in plugin presets and must be loaded again in a new
  session.
- Clipping has separate input, amount, softness, and asymmetry controls.
- 2nd/3rd harmonic controls are basic nonlinear coloration, not an emulation
  or exact circuit model of Vertigo VSM-3 or any other hardware.
- The analyzer shows a waveform and spectrum; peak/RMS are in dBFS.
  `LUFS*` is a K-weighted estimate without EBU-R128 gating or true-peak
  measurement, so it is not a broadcast-compliant LUFS meter.

The plugin has not been through commercial release QA; listen for level changes
and overs when using aggressive settings. User samples are limited to 60
seconds.

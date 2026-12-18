# BASS ASCEND

JUCE audio effect plugin for multiband saturation and bass enhancement. The
first version includes three-band drive, adjustable crossover points,
asymmetric clipping, tube-style harmonic coloration, sub enhancement,
generated texture, transient shaping, chorus, phaser, and a global dry/wet mix.

## Build

Requirements: CMake 3.22+, a C++17 compiler, Git, and the platform build tools
needed by JUCE. CMake fetches JUCE 8.0.6 on the first configure.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

The build produces VST3 and Standalone targets. The editor currently uses
JUCE's generic parameter UI; a custom production UI is not part of this first
DSP prototype.

## DSP notes

- The three bands use cascaded second-order Butterworth filters for
  Linkwitz-Riley-style crossovers.
- Clip asymmetry and tube coloration change the transfer curve's bias.
- Sub Enhance blends a low-passed signal; it is not a pitch-shifted
  subharmonic synthesizer.
- Texture is low-level generated noise. Chorus and phaser are lightweight
  modulation effects intended as a starting point for tuning.

The plugin has not been through commercial release QA; listen for level changes
and overs when using aggressive settings.

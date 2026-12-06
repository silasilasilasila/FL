# Reverse Reverb (VST3)

Reverse reverb for vocals and anything else: the reverb swells UP into each sound instead of fading after it.

Controls: Time (ms) or Tempo Sync + Division, Decay, Damping, Width, Mix.

IMPORTANT: the plugin has latency equal to Time (the swell has to be built from audio that has already played).
FL Studio compensates automatically (plugin delay compensation). Changing Time/Division while playing causes a brief glitch.

## Build on Windows (no GitHub)
1. Install Visual Studio 2022 (Desktop development with C++), CMake and Git.
2. In this folder:  cmake -B build   then   cmake --build build --config Release --target ReverseReverb_VST3
3. Copy build\ReverseReverb_artefacts\Release\VST3\Reverse Reverb.vst3 to C:\Program Files\Common Files\VST3\
4. In FL Studio: Options > Manage plugins > Find installed plugins (verify scan).

## Build with GitHub (no install)
Push this folder to a GitHub repo; Actions > Build > download the artifact, then do step 3-4 above.

tests/engine_test.cpp is an offline test of the DSP core: g++ -O2 -std=c++17 -include chrono -include string tests/engine_test.cpp

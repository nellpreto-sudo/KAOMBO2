# KAOMBO2

KAOMBO2 is an 808-focused audio effect plugin by X-Skwad Muzik, built with JUCE.

## Initial feature set
- Fixed internal 808 processing chain: subsonic high-pass, fundamental control, low-mid cleanup, parallel harmonic enhancement and final soft clipper.
- Five analysis regions: SUB (30–60 Hz), PUNCH (60–120 Hz), MUD (150–350 Hz), PRESENCE (700–1500 Hz), and ATTACK (2–5 kHz).
- Three primary traffic-light meters: SUB, PUNCH and TONE.
- 50–100 ms measurement integration target.
- Reference MATCH and preset calibration are planned for the next development stage.

## Build
Requirements: CMake 3.22+, a C++17 compiler and an internet connection on first configure (JUCE is fetched at configure time).

```powershell
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target KAOMBO2_VST3
```

The Standalone target can also be built with `--target KAOMBO2_Standalone`.

## Real-time design notes
The audio callback performs no heap allocation, file I/O, logging, mutex locking or UI work. Parameter access uses JUCE APVTS atomics. UI telemetry is published through atomics and read by the editor timer.

# 284 ROOM — nytvillian 3D room panner

Original VST3/AU plugin. Place a sound anywhere in a virtual studio room:
- **X** left ↔ right (constant-power pan + inter-ear delay)
- **Z** front ↔ back (distance gain, high-frequency rolloff, room reverb amount)
- **Y** down ↔ up (air/presence up, low weight down)
- Width + output gain. Drag the gold orb; scroll for depth. All params automatable.

## Build
```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```
Formats: VST3, AU (macOS), Standalone. JUCE 8 fetched automatically.

## Status (2026-12-26)
- DSP engine written + unit-tested (symmetric L/R, front loud/bright, back quiet/dark).
- Plugin shell + room UI written. Mac compile/install pending build route.

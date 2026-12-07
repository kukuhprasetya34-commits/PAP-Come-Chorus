# PAP Come Chorus

**Prase Audio Project** – analog-style BBD chorus inspired by the EHX Small Clone.

Not affiliated with Electro-Harmonix.

## Controls

| Control | Role |
|---------|------|
| **Rate** | LFO speed (~0.08–8 Hz) |
| **Depth** | Modulation amount (depth-pot mod) |
| **Mix** | Wet level |
| **IN / OUT** | DAW input/output trim (±24 dB) |
| **Footswitch** | Bypass |

## Presets

- **Init** – balanced starting point
- **Deep Wave** – slow + heavy depth (classic SC vibe)
- **Shimmer** – faster, lighter modulation

## Circuit basis

MN3007-style modulated delay, CD4047/LM358-inspired LFO, reconstruction filter, soft BBD character. See `Source/CircuitModel.h`.

## Build

```bash
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel
```

Windows VST3 + Standalone via GitHub Actions workflow.

## License

All rights reserved © Prase Audio Project

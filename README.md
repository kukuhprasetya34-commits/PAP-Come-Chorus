# PAP Come Chorus

**Prase Audio Project** – analog-style BBD chorus inspired by the EHX Small Clone.

## Circuit basis

From the provided schematic (Small Clone + depth pot mod):

| Block | Hardware | Model approach |
|-------|----------|----------------|
| Input | 4558 buffer | Soft drive + light pre-emphasis |
| Clock | CD4047 + Rate pot | LFO rate 0.08–8 Hz |
| LFO | LM358 triangle-ish | Triangle + soft edges |
| Delay | MN3007 (1024-stage BBD) | Modulated delay ~4–15 ms |
| Depth | Switch or B10k pot mod | Continuous depth 0–1 |
| Output | Reconstruction + mix | 2-pole LP + dry/wet |

## Controls (target UI)

- **Rate** – LFO speed (maps to CD4047 timing)
- **Depth** – modulation amount (depth pot mod; original is 2-way switch)
- **Mix** (optional) – wet level
- Footswitch + status LED

## Branding

- Name: **PAP Come Chorus**
- By: **Prase Audio Project**
- UI target: classic Small Clone layout (black chassis, purple label plate, Rate knob, Depth control, footswitch)

## Status

- [x] Circuit model v1 (BBD-style modulated delay + LFO)
- [ ] JUCE processor / editor shell
- [ ] UI matching original Small Clone proportions
- [ ] Presets (e.g. Kurt-style deep chorus)
- [ ] Build workflow

## License

All rights reserved – Prase Audio Project.

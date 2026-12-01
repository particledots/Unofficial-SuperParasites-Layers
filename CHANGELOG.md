# Changelog — Duplicatus (formerly Unofficial SuperParasites Layers)

Newest first.

## 0.6.0 — new look and new name: Duplicatus (30 Nov 2026)
- **Renamed** "Unofficial SuperParasites Layers" to **Duplicatus**. The plug-in codes (SPLy / Ptdt), the parameters, their order and ranges, and the saved state are unchanged, so saved projects and presets still load. The repo name, the download name and the default folder `~/Music/Unofficial Layers` are unchanged.
- **Restyled** in the Anamnesis "gold sections" look: black panel, gold framed sections with titles set into the line, cream knobs, blue lamps as the only colour, flow lines. Window is 1152 x 898 units. Cosmetic only: no control was renamed, moved out of the plug-in's list, re-ranged or removed. The old waveform display, layer buttons and WAV buttons keep their jobs.
- **Added a panel check program** (`check/`, built and run by the workflow on Linux, 499 checks): control list and saved state against golden files written from the unchanged plug-in, every text fits, title and text pixels at 75/100/150/200%, buttons and layers behave, drawing cost. It also writes pictures of the panel to the `panel-pictures` branch.
- **Installer** removes the old "Unofficial SuperParasites Layers.component".
- Built green on the macOS runner (run 46554350236; commit 4c1fe6d); panel check 499 checks, 0 failed; AU identity `aumf SPLy Ptdt`, name "particledots: Duplicatus".
- **Confirmed by the owner, 30 Nov 2026 (Intel Mac, macOS 12.7.8):** installed, shows and works, no issues seen. Not reported: the M4 Mac mini, old projects reopening, listening. The sound is untouched (the audio code was not changed).


## 29 Nov 2026 — commit 18fc719 (code), README and CHANGELOG after it
- **Fixed:** Beat repeat with a layer playing no longer falls into a steady 1 kHz buzz when no CAPTURE has arrived for one buffer length. Pass-through now plays the layer straight through (from its oldest sample, wrapping at the end) instead of replaying the same 32 samples at the frozen write head. Live (no layer) is unchanged.
- **Test added:** `[I3]` in `tests/layers_test.cpp` (both engine rates). Fails on the old code (4 checks), passes now; `layers_test` is 1,327 checks.
- Built green on the macOS runner (run 46356333646). Confirmed by the owner in Logic, 29 Nov 2026 (which Mac not recorded).
- Open: Dry/Wet in Beat repeat reported as seeming to have no effect with a layer playing (headless: it does change the output, same as in Live). Not changed.
- Code touched: `third_party/supercell/dsp/kammerl_player.h`, `third_party/supercell/dsp/granular_processor.cc` (one line), `tests/layers_test.cpp`.

## 0.5.0 — waveform display with a Position marker
## 0.4.0 — Pitch Snap (Off / Steps / Semitones)
## 0.3.0 — Output Limiter switch
## 0.2.0 — Output Level knob
Details for 0.2.0–0.5.0 are in the README sections of the same names.

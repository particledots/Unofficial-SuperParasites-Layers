# Changelog — Unofficial SuperParasites Layers

Newest first. The version number in CMake is still 0.5.0; the fix below has no version bump of its own, so identify the build by its commit.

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

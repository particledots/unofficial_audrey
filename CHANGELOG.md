# Changelog

Version in `CMakeLists.txt` is still 0.1.0 (never bumped). Entries are grouped by milestone; dates are commit dates.
Tested-in-Logic results were reported by Bryn without dates, so none are given here.

## Phase 2 finished (build `a64d261`, 1 Nov 2026, CI run 41344631626, tested in Logic on both Macs)
- Editor: panel-style layout following the signal flow, then larger knobs, no value-box outline, dark backing behind text (31 Oct - 1 Nov).
- Editor is resizable (fixed proportions, 612-2040 px wide), scales text and graphics, remembers its size in the saved state (1 Nov).
- Logic test: loads in a MIDI-controlled effect slot, CCs move sound and knobs, save and reopen keeps settings, resizable GUI works.

## Body Tune (31 Oct 2026)
- New 18th parameter `body_tune`: snaps Body to a whole number of the played note's periods so a comb tooth sits on the note. Default On. Off = hardware behaviour. Control layer only; no engine DSP change.
- `tools/tune_check.cpp` and `tools/tune_sweep.py` added. Measured (autocorrelation proxy): notes whose heard pitch is the played pitch roughly 0-44 % Off, 56-84 % On.
- CI: auval and CPU timing step added.
- Logic test: notes track better, nothing sounds off.

## Phase 2 (31 Oct 2026)
- Pitch check first (`tools/pitch_check.cpp`, `tools/pitch_analyze.py`): the loop locks onto a tooth of the Body comb, not the played note. Decision: keep the faithful engine; Body defaults to 1 ms.
- 17 host parameters with smoothing; Touch MIDI CC map (7, 12, 70, 72, 74, 75, 76, 77, 81, 91, 123); host value text; state save/restore with a version tag, tested in CI (saved and restored audio identical).
- Docs: README status, PHASE2-NOTES.

## Phase 1 (31 Oct 2026)
- Repo skeleton, ported Audrey engine (9 changes from the firmware, see PORTING-NOTES.md), headless test, GitHub Actions build (universal arm64 + x86_64, ad-hoc signed, install script).
- Logic test: loads and plays from MIDI keys with no glitches; notes sounded atonal (the pitch finding above).
- CI reports architectures, minimum macOS and test results as annotations.

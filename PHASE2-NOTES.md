# Phase 2 notes: parameters, MIDI CC, UI, state

## Pitch check (done before anything else, 31 Oct 2026)
Phase 1 settings, notes 16-88, 48 kHz, 6 s per note, spectrum of the last 3 s (`tools/pitch_check.cpp`, `tools/pitch_analyze.py`).
* The loop self-oscillates (input 0, only the -90 dBFS noise floor) and locks onto a tooth of the body delay's comb (multiples of 1/body), not onto the played note: at 1 ms, 69 of 73 notes have their strongest partial on a tooth (56 of 73 between 700 and 1100 Hz); at 5 ms 73 of 73; at 10 ms 71 of 73.
* The strongest partial is the fundamental for only 7 / 15 / 17 of 73 notes at 1 / 5 / 10 ms. Partials sit on the harmonic series of the note (the string is tuned), but the note is not the loudest thing, so it sounds atonal.
* Error of the strongest partial against the nearest harmonic: median 3.8 / 5.9 / 8.0 cents at 1 / 5 / 10 ms; more than 25 cents on 7 / 15 / 21 notes. At 1 ms: under 5 cents up to about note 40, about 24 cents median for notes 77-88 (inferred cause: about half a sample of loop filter delay is not compensated in the string tuning; not isolated).
* Not verified: behaviour of the real hardware, and the pitch with audio at the input (a plucked-string test was inconclusive).
* Decision (Bryn): proceed with the faithful engine; Body defaults to 1 ms.

## Parameters (17) - ranges from Phase 0, curves verified in the firmware source
Curves are DaisySP `fmap`: EXP = min + n^2 (max - min), LOG = min (max/min)^n; Reverb Decay is `ftension(n, -3)`.
| Parameter | Range | Default | Curve |
|---|---|---|---|
| Frequency Offset | -36..+36 st (added to the held note, result clamped to notes 16-88; note 40 when none played) | 0 | linear |
| Feedback Gain | -60..+12 dB | -6 | linear |
| Body | 1 ms..100 ms | 1 ms | EXP |
| Feedback LPF / HPF | 100..18000 Hz / 10..4000 Hz | 8 kHz / 250 Hz | LOG |
| Reverb Mix | 0..1 | 0.3 | linear |
| Reverb Decay | 0.2..1 | 0.85 | anti-exp (ftension -3) |
| Output Volume | 0..1 | 0.5 | EXP |
| Input Volume | 0..5 | 0 | EXP |
| Envelope Shape | 0..1 | 0 | linear |
| LFO Frequency | 0.01..7 Hz | 1 | LOG (the firmware is linear; log is easier to use) |
| LFO Distribution | 0..1 | 0.5 | linear |
| LFO On, Drone On | on/off | off | - |
| Echo Send | 0..1 | 0 | EXP |
| Echo Time | 0.05..5 s | 0.5 | EXP |
| Echo Feedback | 0..1.5 | 0 | linear |
Defaults: Frequency, Echo Time, Echo Feedback, LFO, Envelope, Output, HPF are the firmware's registered defaults; the rest are playable defaults (Phase 1 values), because the firmware overwrites them from the knobs at boot.
Smoothing: 20-50 ms one-pole per parameter, applied every 16 samples; toggles are immediate. Body also glides inside the engine (about 0.2 s, firmware behaviour). While the LFO is on it drives the body, as on the hardware.

## MIDI CC (AudreyTouch `processMIDI` and manual)
7 Output Volume, 12 Reverb Decay, 70 Frequency, 72 Envelope Shape, 74 LPF, 75 Feedback Gain, 76 Body, 77 Input Volume, 81 HPF, 91 Reverb Mix, 123 All Notes Off. 0..127 covers the full range of each parameter through its own curve.
* CC 70 sets the string pitch directly (note 16-88, no offset) until the next note-on or Frequency Offset change (as on the hardware); it has no host parameter.
* A CC moves the sound immediately (audio thread) and the matching host parameter within about 33 ms (message-thread timer, so the UI and automation recording follow). A value set by CC stays until the host or UI moves that parameter (no soft takeover, same as the hardware).
* The firmware's panel-only pad combinations and the LFO/body gesture on S37 have no CC and are not part of this map.

## State
Parameters are saved with the standard JUCE value-tree XML plus a version tag (`audreyStateVersion` = 1). Saved and restored plugins render bit-identical audio (checked in CI).

## Verified
* Tested by Bryn in Logic on both of his Macs (test dates not recorded): loads in a MIDI-controlled effect slot; CCs move the sound and the knobs; save and reopen keeps the settings; the resizable editor works.
* CI, build `a64d261` (run 41344631626): engine test and plugin state test pass (18 of 18 parameters restored, saved and restored audio identical); `auval -v aumf Audr Ptdt` passes (two warnings: "Bad Max Frames - Render should fail", "Parameter did not retain default value when set"); both slices present (arm64, x86_64), minimum macOS 11.0.
* CPU, one instance, CI runner (not a Mac in Logic): 4 s of audio rendered in 0.033 s with Body Tune on.

## Not verified
* Long-run CPU in Logic, many instances, sample rates above 96 kHz.
* Behaviour of CC-driven host parameter updates in Logic automation modes.
* Behaviour of the real hardware.

## Body Tune (18th parameter, `body_tune`, default On)

Why: the feedback loop locks onto a tooth of the Body comb (multiples of 1/Body), not onto the played note.
With Body Tune On the Body value is snapped to the nearest whole number of the note's periods (k/f0, within the
1-100 ms range), so a comb tooth sits on the note. No engine DSP changed; the snap happens in the control layer
(`Controller::effectiveBody`). Ignored while LFO is On (the LFO drives the delay then). Off = identical to the hardware behaviour. Default On since 31 Oct 2026 (tested by Bryn in Logic on both Macs: notes track better, nothing sounds off).

Measured offline with `tools/tune_sweep.py` (real control layer, 25 notes 16-88, 4 s renders, autocorrelation of 1.5-3.5 s;
Body 1/5/20 ms, gain -12..+6 dB, HPF 250/10 Hz, with and without a noise burst at the input):
share of notes whose heard pitch is the played pitch: Off roughly 0-44 %, On roughly 56-84 %.
By range (gain >= -6 dB): notes 16-36 5 % -> 94 %; 37-57 9 % -> 48 %; 58-70 21 % -> 50 %; 71-88 43 % -> 94 %.

Limits: the autocorrelation metric is a proxy for what you hear, not a listening test. Mid-range notes (37-70) stay around 50 %.
High notes (about 77-88) still sound roughly 10-25 cents flat; that is the engine's own tuning and is not corrected.
Heard in Logic by Bryn on both Macs (31 Oct 2026): notes track better, nothing sounds off. No listening test was done; the numbers above are the autocorrelation proxy.

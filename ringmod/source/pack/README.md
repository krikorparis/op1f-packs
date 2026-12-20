# ringmod ("The Ring"): the MF-102 ring modulator as an OP-1 field effect (v0.15b BETA by Krikor)
## v0.15b BETA by Krikor (2026-12-20): SOURCE under the eye as icons

- Page only (Krikor's mock-up `_work/v015_preview/input_modes_mockup_krikor.png`, rule in TRANSFER_V015.md): the
  carrier first, an arrow, then what it modulates. INPUT AS CARRIER mic -> keys; INPUT x WAVE wave -> mic; INPUT +
  SIGNAL x WAVE wave -> mic + keys; SIGNAL AS CARRIER keys -> mic; NORMAL nothing (with or without shift).
- mic = the input's icon (mic, headset, line) in RME_RING's colour; red crossed socket while the input is not open.
  keys, the carrier's wave (triangle / sine), arrow, plus: white. Krikor (after the first preview): 20 % smaller.
  Sizes: input icons 26 (were 32, same drawing grid), keys 22x16, wave 24x10 (own picture; the labels keep 30x13),
  arrow 16x10, plus 9x9, line 1.7 px, 6 px apart; centred on x 240, middle y 190 (ICON_Y 177).
- Switched off: the line drawn dimmed with the page (v0.15 hid it). Before the sound has run with the new SOURCE: the
  input the unit reports (v0.15 showed the words alone).
- gen_page.py: the five SOURCE words removed (other words renumbered by name); RMP_SRC_KEYS / ARROW / PLUS /
  WAVE_SINE / WAVE_TRI added. Masks 141,997 -> 133,266 bytes. ringmod.cpp: DIM_TEXT removed (unused).
- Sound: ringmod_process, ringmod_note, rm_chan_bfin, rm_car_bfin, rm_take_bfin, rm_udiv_bfin and every table
  compile to the same assembly as v0.15's (only the log string differs in ringmod_input's section). Card version 15
  kept; log "version 15b ready".
- Page (`frame_bench`, new `SRC=n` to bench a SOURCE with the input heard; cycles a frame, v0.15 -> v0.15b):
  NORMAL 601,396 -> 601,376, shift 685,883 -> 659,448; INPUT AS CARRIER 682,080 -> 642,768 (shift 740,151 ->
  700,840); INPUT x WAVE 668,924 -> 632,726; INPUT + SIGNAL x WAVE 693,845 -> 652,941 (shift 751,916 -> 711,013);
  SIGNAL AS CARRIER 686,370 -> 642,768.
- glue_test 134 (sanitized too): the four lines, centring, carrier wave, closed socket in every mode, not yet heard,
  off dimmed, widest line (121 px) 51 px clear of DRIVE's 30.7dB. Sheet: `page_preview_v15b_source_sheet.png`.

## v0.15 BETA by Krikor (2026-12-20): RANGE NOTE; MIX drawn horizontally

- **RANGE NOTE** (the grey click: +LO -> LO -> HI -> NOTE): the carrier follows MIDI notes of the synth (not audio
  pitch). In a chord the lowest note wins; released, the next lowest held; none held, the last note stays. Grey turns
  step the ratio a detent a step: /4 /3 /2 x1 x2 .. x8 (start x1). AMOUNT's LFO still sweeps it; AMOUNT 0 = in tune
  (equal temperament, A4 = 440 Hz, within 0.03 cent; above 16 kHz an octave down at a time). No drift and no Schmitt
  delay in NOTE. Drum notes (host 1) are ignored. The notes held are cleared when the unit's mode changes (the base
  may end notes without telling); the last note stays. Before any note: "-" and LO with FREQ plays.
  - DSP: `RmValues.note_inc` (worked out once a block in C, as every range's step); `rm_note_inc`, `RM_NOTE_TOP`
    (gen_tables.py), `RM_RATIO_N/Q/MOST`. The per-sample passes (the assembly) are unchanged.
  - Pack: a 128-bit set of held notes in `ringmod_note`; the step recomputed only when the note or ratio changes.
  - More value 10 = "ratio" 0..10 from 3; RANGE 0..3; card version 15; log "version 15 ready".
- **Page:** FREQ shows the note and ratio ("A4 x3", "-" before any note) with NOTE small by the carrier's wave, with or
  without shift. v0.14c's top left kept (LFO, its wave, quaver + phase sign).
- **MIX horizontal** (Krikor 2026-12-20, as the Gristleizer v0.1.7): the bottom row lowered 18 px (labels 140,
  values 162; were 122 / 144), its values ending 24 px above the bottom; MIX's bar is 12 upright lines (2 px, pitch
  5) in the value's rows, ending at x 456, lit from the left. Layout: gen_page.py `L` (BAR_X / BAR_TOP gone; NUM_DY,
  NUM_H added, checked against the numerals). Sheet: `page_preview_v15_mix_sheet.png`.
- **Proofs** (GNU Blackfin simulator, toolchain rebuilt from source; crush = recorded hash, v0.14c rebuilt byte for
  byte):
  - `run_sim13.sh 400 48 10000` (v0.12's settings, against v0.12's C): 2,433,328 samples, 633,600 state words, 10,000
    fuzz runs, 0 differ. `run_host13.sh 600 48 100000`: 3,651,114 samples, 0 differ.
  - `run_sim_v15old.sh 400 64` (new; v0.15 with the assembly against v0.14c's C, every setting v0.14 had):
    3,235,782 samples, 4,172,800 state words, 0 differ. `run_host_v15old.sh 600 256`: 19,417,434 samples, 0 differ.
  - `run_sim_v13.sh 400 64` (asm = C, now with RANGE NOTE, random notes and ratios): 3,235,782 samples, 4,172,800
    state words, 0 differ.
- **CPU** (simulator, `bench13.sh`, cycles a 64-frame block): every case +15 against v0.14c (the NOTE test once a
  block), e.g. stereo 14,514 (14,499), worst INPUT AS CARRIER DRIVE 100 loud 20,552 (20,537). NOTE C3 x3: 14,470
  (AMOUNT 0), 14,520 (AMOUNT 40). Page (`frame_bench`): 601,396 cycles a frame without shift (v0.14c 594,985: NOTE's
  code ~400, the horizontal bar ~6,000), shift 685,883 (685,540).
- glue_test 130 (sanitized too), test_dsp, test_clock 35 pass.
- Built: see PROGRESS.md (`_work/v015_build/`).

## v0.14c (Krikor 2026-12-20): the LFO's corner the same with or without shift

- Top left, with or without shift: "LFO" ("RATE" left out), the LFO's wave, then a quaver and a phase sign (phi),
  white while PHASE RST is MIDI NOTE (shift + blue click), dark grey while FREE; under them the rate, or the division
  while locked. The shift page's PHASE RST text is gone (`phase_text` removed).
- gen_page.py: word "LFO" appended (other words keep their numbers), RMP_SYM_NOTE 10x16, RMP_SYM_PHI 13x16.
- The sound untouched: ringmod_process's Blackfin code is the same as v0.14b's. Card version 14 kept, log "version 14c".
- glue_test 113 (sanitized too). Page in the simulator: 0.595M cycles a frame (v0.14b 0.597M), shift 0.686M (0.701M).
- Built: 181,692 bytes, sha256 dcf62d18...7fd2fd1f9. Sheet: `page_preview_v14c_sheet.png`.

## v0.14b (Krikor 2026-12-20, after v0.14's build): the carrier's wave on shift + grey turns

- Shift + grey turns: the carrier's wave, clockwise triangle, anticlockwise sine (held at the ends), as v0.12's shift
  turns of a two-way value. Shift + grey click is no longer taken (left to the unit). RANGE: the grey click only.
- With shift held, the top right shows what it shows without shift: FREQ's value, the carrier's wave and RANGE small
  (it showed RANGE alone). The page with shift costs a little more (simulator 0.70M cycles a frame, 0.64M before:
  FREQ's value is painted there too); without shift, unchanged.
- The sound is untouched (ringmod.cpp only: the controls and the page); card version 14 kept, the log says
  "version 14b ready". glue_test 111 (sanitized too). Built: 180,988 bytes, sha256 67fb360f...403a78b1.


## v0.14 BETA by Krikor (2026-12-20): after his test of v0.13

Krikor's changes, from his test of v0.13 (the rest stays v0.13's):
- The carrier's wave: triangle (the recipe's start) or sine, on shift + grey click. The square (and RM_CSQR2) is gone.
- RANGE on the grey click: +LO, LO, HI, round. Written small (the words LO / HI / +LO) left of the carrier's wave,
  over FREQ. Shift + grey turns still step it (+LO, LO, HI, held at the ends). RANGE SYNC is gone (rm_sync_base,
  rm_clock_len, the state's ck_*).
- PHASE RST: FREE or MIDI NOTE (RM_PHASES 2), on shift + blue click as v0.11-v0.12; MIDI NOTE acts locked or free
  (v0.13). The grid of the tempo is gone (rm_grid_block, the state's g_*). RmState 668 bytes (v0.13 708).
- The LFO's wave on shift + blue turns again: sine, triangle, square, held at the ends.
- More values: still 12, none moved. 10 and 11 (v0.13's SYNC division and group) are "unused 10", "unused 11", 0..1.
  Highs: range 2, phase 1, carrier wave 1 (start 1, triangle). The base holds a stored value to these, so a v0.13
  sound with SYNC opens as +LO, a grid PHASE RST as MIDI NOTE, the square carrier as triangle. A v0.12 sound (9
  values) gets the start for the carrier: triangle.

The page cost. Unit logs of 2026-12-20 (same states): ringmod's frame call least ~4.66 ms in v0.13 against ~2.19 ms
in v0.12; ours idle 5157/5845/10424 us against 2947/4598/7060. In the simulator with the helpers modelled in C
(`bfin_opt/frame_bench/`), v0.12 and v0.13 cost the same (~0.61M cycles a frame), so the difference is in something
the simulator does not model. What v0.13 added that only the unit can price: two more `op1f_more_get` a frame (4, v0.12
2) and the iris as keyed `op1f_paint_block` (key 1, 3,444 pixels; v0.12: unkeyed rows, 2,250). v0.14 takes both out:
- the more values read once a frame with `op1f_more_heard` (the header: it "waits for nothing and takes no mask");
  `op1f_more_get` only when a click or turn changes one (0 a frame when idle; v0.12 had 2);
- the iris painted as v0.12, a row a call cut to its own span, key -1 (the picture's pixels inside the span hold no
  key pixel, so the picture is the same as v0.13's).
Simulator: v0.14 ~0.60M cycles a frame (v0.13 0.61M, v0.12 0.62M); 0 gets, 12 heard, 56 unkeyed blocks. Whether that
was the unit's cost: the next log's `frame call` lines.

Proofs (2026-12-20):
- At v0.12's settings (sine carrier), v0.14 = v0.12 to the bit: simulator `run_sim13.sh 400 48 10000` 2,433,328 samples,
  633,600 state words, 10,000 fuzz runs, 0 differ; host `run_host13.sh 600 48 100000` 3,651,114 samples, 0 differ.
- v0.14's own paths, assembly against C: `run_sim_v13.sh 400 64` 3,238,686 samples, 4,172,800 state words, 0 differ.
- glue_test 111 checks (also with ASan / UBSan), test_clock 35/35, test_dsp pass.
- Simulator cycles a block (bench13.sh): stereo 14,499; triangle 14,499; +LO 14,487; LFO locked + MIDI NOTE 14,924;
  SIGNAL AS CARRIER d100 19,418 (v0.13 19,454).
- Object (Blackfin, open-field flags): text 171,636 bytes (v0.13 175,452); wants only op1f_*.

## v0.13 BETA by Krikor (2026-12-20): sources, waves, SYNC, PHASE RST grid, the eye following the audio

Card version 13. The log says `ringmod: version 13 ready (The Ring v0.13 BETA by Krikor, 708 bytes of state a place:
...)`. Krikor's brief: `../../TRANSFER_V013.md`; his answers and the previews: `../../_work/v013_preview/PREVIEW_V013.md`.

**At v0.12's settings the sound is v0.12's to the bit.** The settings are: NORMAL / INPUT AS CARRIER, sine waves,
RANGE LO / HI, PHASE RST FREE, or NOTES with the LFO locked, any DRIVE, MIX, OFFSET or lock.
- Simulator, `bfin_opt/run_sim13.sh 400 48 10000`: 2,431,108 samples, 633,600 state words, 10,000 fuzz runs, 0 differ.
- Computer, `run_host13.sh 600 48 100000`: 3,647,046 samples, 0 differ.

The new features' assembly is their C to the bit: `run_sim_v13.sh 400 64`, 3,237,058 samples and 4,428,800 state
words, 0 differ.

The page and its knobs:

| Knob | Turn | Shift + turn | Click | Shift + click |
|---|---|---|---|---|
| blue (key 54) | LFO RATE (locked: division) | PHASE RST: FREE, MIDI NOTE, 1/16, 1/8, 1/4, 1/2 bar, 1 bar, 2 bars | LFO lock | LFO wave: sine > triangle > square |
| ochre (55) | AMOUNT | OFFSET | LFO group (locked) | the unit's |
| grey (56) | FREQ (SYNC: division 8 bars .. 1/256) | RANGE: +LO, LO, HI, SYNC | carrier wave: sine > triangle > square | SYNC's group (in SYNC) |
| red (57) | MIX | DRIVE | the unit's | SOURCE: normal > input as carrier > input x wave > input + signal x wave > signal as carrier |

- **More values:** 12 (v0.12: 9). The carrier wave, SYNC's division and SYNC's group are added at the end. SOURCE,
  WAVE, RANGE and PHASE keep v0.12's values 0 and 1. RANGE: 0 LO, 1 HI, 2 +LO, 3 SYNC. WAVE (the LFO's): 0 sine,
  1 square, 2 triangle.
- **SOURCE** (`ringmod_dsp.h`, `RM_SRC_*`): the carrier pass's new mode 3 reads the unit's signal, planar (SIGNAL AS
  CARRIER). `rm_take_input` / `rm_take_bfin` puts the live input in the signal's place, or adds it with 32-bit
  saturation (INPUT + SIGNAL). With no input (not mic or line), NORMAL plays and the page shows the red crossed socket.
- **Waves:** the carrier's triangle (U10A, full scale less the leak, 0.43 dB RMS under the sine) and square (U7, ± the
  sine's RMS, edges over two table steps). Pair tables `RM_CTRI2`, `RM_CSQR2`; the carrier pass reads whichever the
  wave picks, at no cost. The LFO's triangle is U9A's.
- **+LO:** 0.05-6 Hz (`RM_INC_SLOW`, `RM_OCT_SLOW`). FREQ shows hundredths under 1 Hz.
- **SYNC** (`rm_sync_base`): the division's frequency (2^40 / its length, worked out when the division, group or tempo
  changes), raised by the LFO's sweep and the drift as the other ranges are. Free phase. With no tempo it plays LO.
- **PHASE RST** (`rm_grid_block`): the grid counts samples from the tape's start, or from the effect's start. Each
  line sets the LFO to its cycle's start, locked or free. MIDI NOTE now also resets the free LFO (Krikor: the LFO's
  sync and PHASE RST are independent).
- **The eye:** follows each side's drive-stage peak (balance), the level (up), and hits (dart and blink). The
  carrier's own blinks are gone. The inside's colour is the carrier as it plays (black > purple > red, log scale),
  with solarised bands under 6 Hz in step with its phase. The iris's corners are keyed out (op1f_paint_block's key).
- **Page cost:** only the base's name is covered (measured with op1f_paint_text on a canvas of 0), not rows 0-35
  across the screen. The iris rows that lie wholly inside the lids go as one block. Calls and pixels a frame are at
  or below v0.12's on the same scene (`_work/v013_preview`).
- **Gain:** v0.12's (Krikor dropped the +9 dB ceiling and kept v0.12's dry / ring balance).
- **Simulator cycles a block** (`bfin_opt/bench13.sh`):
  - The worst case is INPUT AS CARRIER at DRIVE 100, loud: 20,574 (v0.12: 20,451).
  - SIGNAL AS CARRIER, DRIVE 100: 19,454. INPUT + SIGNAL x WAVE: 15,194. INPUT x WAVE: 14,901 (mono mic 8,582).
  - SYNC: 14,607. Stereo at DRIVE 0: 14,537 (v0.12: 14,428).
- **Memory:** the state is 708 bytes (1,024 asked). The tables grow by 4 KB. The page's masks go 127.2 -> 138.1 KB.
  The object's text 153.9 -> 175.5 KB.
- **Tests:**
  - glue_test 114/114 (also under address and undefined-behaviour sanitizers); test_clock 35/35; test_dsp passes
    (also sanitized).
  - Blackfin build with open-field's flags: only op1f_* wanted (op1f_paint_text is new), no helper, no memcpy.
- **Not done:** built on the Mac and run on the unit. "cycles" stays 70,000 until the unit's log.

## v0.12 BETA by Krikor (2026-12-17): the sound in Blackfin assembly, about half the CPU

Card version 12; the log says `ringmod: version 12 ready (The Ring v0.12 BETA by Krikor, N bytes of state a place: ...)`.
**The sound is v0.11's to the bit** (proved in the GNU Blackfin simulator: 2,432,406 samples and 633,600 state words,
0 differ; details in `bfin_opt/README.md`). Nothing changed on the page or in the controls.

- The channel pass, the carrier pass and the clock lock's division run as hand-written Blackfin assembly
  (`ringmod_chan_bfin.h`, written by `gen_rm.py`; `ringmod.cpp` defines `RM_ASM`). The C stays as their reference
  (`rm_channel_c`, `rm_carrier_c`, `rm_udiv_c`) and is what the computer tests run.
- Simulator cycles a block (v0.11 -> v0.12): mono 17,049 -> 8,108; stereo 30,511 -> 14,428; EXT with DRIVE 100 and a
  loud input (the worst case) 37,241 -> 20,451 at most; LFO locked 31,847 -> 14,828. Not the unit's numbers: the
  unit logged v0.11 at 19.6k on average, 28.5k at most.
- `RmState` grew by 3 words (648 -> 660 bytes, 1,024 asked): which loop the next block takes. `tc` became `tu`
  (RM_AUDIO_LEAK - carrier, made once for both sides). Tables `RM_TANH2`, `RM_CARRIER2` added (gen_tables.py; the
  others regenerate identically).
- "cycles" stays 70,000 until the unit's log gives v0.12's peak (then peak + ~11 %, as docs/level-9.md says).
- Tests: `glue_test`, `test_clock` 35/35, `test_dsp` (also with the overflow sanitizers): all pass. Blackfin build with
  open-field's flags (-Wall -Werror): only op1f_* wanted, no division helper, no relocation in the assembly.


## v0.11 BETA by Krikor (2026-12-15), for the beta testers (v0.12 keeps all of it)

Card version 11; the log says `ringmod: version 11 ready (The Ring v0.11 BETA by Krikor: ...)`. The testers' sheet is
`../BETA_NOTES.md`. New on the page (all four kept with the sound as more values, after v0.10's five; a v0.10 sound
opens unlocked):

- **Blue click (key 54): the LFO locked to the unit's tempo**, or free again. Locked, the blue knob's turns are the
  pack's: a detent a division, 1/1 (a bar), 1/2, 1/4, 1/8, 1/16, 1/32, 1/64, clockwise faster (start 1/4). A division
  faster than the LFO's top (LFO RATE 1000, 24.9 Hz) plays the next slower one of its group; the page shows the one
  that plays. The period comes from the effect block's `period` (a 96th of a beat); with no tempo (0) the LFO runs
  free. Port of the Gristleizer v0.1.4's lock: the locked phase is a count of samples through the cycle (Q8), so it
  does not drift; a tempo or division change keeps the phase's share of the cycle; the lock starts from where the
  free LFO was. Unlocked, the sound is v0.10's sample for sample (`test_clock.cpp`).
- **Ochre click (key 55), only while locked: the group**, normal -> dotted (x 3/2, `1/8.`) -> triplet (x 2/3,
  `1/8T`). Unlocked, the ochre click stays the unit's.
- **Shift + blue click: PHASE RST, FREE / NOTES** (Krikor: only these two of the Gristleizer's four). NOTES sets the
  locked LFO back to its cycle's start (its lowest) at each note begun on the place's instrument (the notes heard ask,
  `ringmod_note`; the master hears both). Shown on the shift page beside the wave: white while locked, dark grey while
  free.
- **Hz on the page:** LFO RATE `0.1Hz`..`24.9Hz`, FREQ `346Hz`, `3.9kHz` from 1 kHz. Locked, LFO RATE shows the
  division.
- **DRIVE in dB** (shift + red, bottom right) in place of its bar: the drive stage's own gain, `0.0dB` .. `30.7dB`
  (table `RM_DRIVE_DB10`, gen_tables.py; not the net after the take-back, Krikor's choice). MIX keeps its bar.
- Log lines for the beta: each of the first 24 lock / group / PHASE RST changes (`ringmod: blue click: LFO lock ...
  -> 1`), so the testers' logs show whether the clicks reached the pack.
- Tests: `glue_test` 100/100, `test_clock` 35/35 (new), `test_dsp` 32/32. Preview: `page_preview_v11_sheet.png`.


An open-field pack (`ringmod`) that adds the effect `the ring` to the OP-1 field's effect lists (v0.7; `ringmod` before).
Effect names may only use lowercase a–z, 0–9, space, `-` and `_` (open-field's rule), so "The Ring" is written `the ring`. You can use it on a synth sound
(shift + T3), on a drum sound, and on the master in the mixer's list. The sound is a fixed-point model of the Moog
MF-102 ring modulator, built stage by stage from its schematic (PCB 11-330D). The circuit notes are at the top of
`ringmod_dsp.h`.

It is a level 8/10 effect with base 65 "more values". It needs open-field with base 65 or later (your unit has base 74).
It patches no firmware address. For the EXT carrier it **reads** OS 1.7.3's input block (see "The live input").

## On the unit

| Control | What it does | Page |
|---|---|---|
| **blue** knob | LFO RATE: the LFO, 0.1–25 Hz | top left |
| **ochre** knob | AMOUNT: how far the LFO sweeps the carrier, up to 3 octaves | bottom left |
| **grey** knob | FREQUENCY: the carrier, exponential. 0.6–80 Hz on LO, 30 Hz–4 kHz on HI. 0–8000, about a cent a step. On the page the pack turns it itself (v0.8): a slow turn moves 5 steps (≈5 cents) a detent, a fast one up to 200 (≈2 semitones), by the detents of the last 100 ms (`FREQ_STEP` in `ringmod.cpp`) | top right |
| **red** knob | MIX: dry → ring-modulated, with the hardware's current-steering crossfade law | bottom right (bar) |
| shift + **blue** | LFO wave: sine / square (drawn as a picture) | top left |
| shift + **ochre** | OFFSET: 0–100 = 0–90°, the right carrier's phase behind the left's (v0.8; up to 180° before, which cancels when the sides are summed to mono) | bottom left |
| shift + **grey** | RANGE: LO / HI (in the numerals' size) | top right |
| shift + **red** | DRIVE: input gain 0 to +30.7 dB, with soft clipping at the rails; the gain is taken back before the output clipper (v0.7, below). v0.11: shown in dB (the stage's gain), no bar | bottom right |
| click the **blue** knob | v0.11: the LFO locked to the tempo / free. Locked, blue turns step 1/1 .. 1/64 | top left (the division) |
| shift + click the **blue** knob | v0.11: PHASE RST, FREE / NOTES | beside the wave (shift) |
| click the **ochre** knob | v0.11, only while locked: normal / dotted / triplet. Unlocked: the unit's | |
| click the **grey** knob | CARRIER: INT (the oscillator) / EXT (the unit's mic, headset mic or line in; v0.10: radio, USB and resampling are not used, the page shows a red crossed socket). Key 56. The unit's own monitoring of the input stays audible: the pack cannot mute it | |
| T3 | Switches the effect on or off, like the built-in effects | |

**v0.9 page:** towards the top of FREQ (300 Hz-4 kHz) the eye's inside turns to blood and the eye opens wide; it blinks at
the carrier's rate up to 4 Hz, slower above, not at all from about 1 kHz. The lightning follows the sound coming in,
block by block. Switched off, the whole page is dimmed and the eye stays open and still. See PROGRESS.md (v0.9).

v0.7, v0.8 and v0.10 changed the knob order (Krikor; v0.10 is v0.7's order again). Sounds saved with an earlier version of the pack read their knob values
in the new order (the values are stored by number, not by name): a v0.8 or v0.9 sound comes back with FREQ and MIX swapped
(each at the same part of its knob's travel) and DRIVE and RANGE swapped. Sounds saved with v0.6 or before (effect named
`ringmod`) play dry: pick `the ring` again on them.

- **DRIVE's gain taken back (v0.7).** Before the output's soft clipper, the level is brought down again by a table
  (`RM_COMP`, measured on the model by `cal_drive.cpp`), so that DRIVE makes a typical signal at most 6 dB louder: a
  220 Hz sine at −12 dBFS comes out 6 dB × DRIVE / 100 louder than at DRIVE 0. Quieter signals get louder than that
  at high DRIVE (−40 dBFS: +13.9 dB at DRIVE 100), louder ones less (−3 dBFS: about −2 dB), since the drive stage's
  rails squash them. At the default DRIVE 30, the sound is about 4 dB quieter than v0.6.
- **Removed in v0.3:** the OUTPUT control. A fixed soft clipper sits at the output instead. It is linear up to 0.9 of full scale, then follows a tanh knee that never reaches full scale, so no sample is ever cut.
- **Stereo:** both sides are processed. The base no longer mixes left and right into one.
- The OP-1's LFOs can move the four knob values. From base 65, LFO layers can also move the five more values.

## The page (T3)

In the middle is an **eye**, with **lightning** growing out of it. Red, purple and dark blue only (v0.6, after
Krikor's mock-ups `ui_refs/v06_eye_ref.jpg` and `v06_lightning_ref.jpg`). Vector art drawn with cairo at the screen's
own resolution, with soft (anti-aliased) edges: one thick smooth red lid line (`#d4000c`), a flat dark blue-grey inside
(`#17141b`), and an iris of a thin violet ring (`#cb45ff`), a plum band (`#65004e`), a red centre disc (`#ff1313`) and a
thin violet slit (`#ad28db`). The eye is drawn by `gen_eye.py` and the lightning by `gen_bolt.py`; nothing is traced
from the mock-ups. v0.7 made it about 8 % bigger: it spans x 145–335, y 77–145, and leaves the values about 30 px on
each side.

What it shows (v0.7, Krikor):

| What it does | Follows |
|---|---|
| The lids blink: at the carrier's own rate up to 4 Hz, then faster on a squeezed scale, 10 blinks a second at 4 kHz (the screen draws about 60 frames a second). A blink: open 40/64 of the time, shutting 12/64, opening 12/64. Timed by the frame's clock, so it keeps its rate if the frame rate drops | FREQUENCY |
| How wide the lids open between blinks; they shut to a single line when switched off | MIX, on/off |
| The slit (the pupil) breathes: narrow at the LFO's bottom, wide at its top (8 widths). The iris stays in the middle | the LFO (LFO RATE, wave) |
| The red centre disc's size: a dot at 0, filling the ring at 100 (9 sizes) | AMOUNT |
| Lightning: none at DRIVE 0 or with the lamp off. The more DRIVE × LEVEL, the more bolts (1 to 10), the farther they reach (3 chunks to the screen's edges) and the shorter the pause before the next strike (about 1.5–2 s at the least, 0.3–0.85 s at the most). E.g. DRIVE 100 with the lamp red: all 10 to the edges; with it green: 4 bolts, 8 chunks out | DRIVE × LEVEL (the MF-102's LED) |

**The lightning.** Ten thin branching bolts, a red core (`#ff1313`) with a white halo, start at the lid line and run
out to the whole screen, edges included. A strike grows one 12-px chunk every 3 frames (about 240 px a second at the
display's 60 frames a second), holds for 30 frames with a light flicker, then fades over 32 frames. They are painted
before the eye and the values, so they pass behind both; under the value areas they are drawn at half strength so
the numerals stay readable. None comes within 7 px of the input icon's place. Switching the effect off fades a strike
out.

**The effect's name is not shown (v0.7).** The base's blank page writes the effect's name at the top centre, in its
5×7 font at scale 3, rows 12 to 32. The page paints rows 0 to 35 black first (v0.6 covered only rows 0 to 19, so the
name's lower half showed).

The corners follow the knobs (v0.7): top left LFO RATE (blue), top right FREQ (grey), bottom left AMOUNT (ochre),
bottom right the MIX bar (red); with shift held, WAVE, RANGE, OFFSET and the DRIVE bar. Labels keep their knob's
colour. The numerals are Roboto Condensed at 40 px, and their colours match the part of the eye they move:

| Value | Colour |
|---|---|
| LFO RATE | the slit's violet `#ad28db`, brighter as the slit widens |
| FREQ | the lids' red `#d4000c` |
| AMOUNT | the centre disc's red `#ff1313` |
| MIX bar | lit lines in reds by how far the lids open: dark red → middle red → the lid's red → the disc's red |
| DRIVE bar (shift) | the lightning's red `#ff1313` |
| WAVE, RANGE, OFFSET | white |

Under the eye, with **EXT** selected and the effect on, an icon shows the live input's kind, in the ring's violet (v0.7;
it stands apart from the red crossed socket): mic,
headset mic, line in (jack plug), radio, USB, resampling (a loop), or a plain socket for a value not known. If the input
is not open (the oscillator plays), a crossed socket in red. With INT, or while switched off, nothing. The icons are
drawn by `gen_page.py` in flat lines; none is copied from the unit. `OFF` appears while the effect is switched off. The
`page_preview_*.png` files show the page as the computer test paints it.

**Drawing (display thread, not audio), v0.7:** the lid line is a cover mask stored as runs a row and laid on with
`op1f_paint_mask` (its soft-edge blend), one call a run; 8 opening stages. The inside is painted flat a row at a time
with `op1f_paint_box`, from a table of where it lies for each stage. The iris's ring and band are one RGB565 picture
already mixed over the inside's colour, painted a row at a time with `op1f_paint_block`, cut to the inside; the disc
and the slit are run-coded masks laid over it, cut to the inside run by run. Each bolt is cut into chunks by how far
along it they lie (no pixel belongs to two chunks); each chunk's halo and core are cut into bands of up to 8 rows, one
`op1f_paint_mask` a band. In the computer test, the busiest frame (all ten bolts grown, plus the eye and the values)
makes 824 `op1f_paint_mask` calls over 52,262 pixels of boxes. No buffers on the stack.

## The live input (EXT)

The base offers no access to the live input. On OS 1.7.3, the pack `loopback`
(github.com/seajaysec/loopback-op1f) reads it from two places in the unit's memory, and ringmod reads the same two:

| Place | What it is (from loopback's code, not from a document) |
|---|---|
| `0x119025a0` | the input block: 64 frames, L/R interleaved, Q1.31, from the source picked on the input screen |
| `0x11902e44` | the input's route. loopback reads the block only while this is 0. ringmod does the same; otherwise it plays the oscillator and the page shows the crossed socket |
| `0x11902e48` | the input's kind, as the pack mictrig reads it (`native/device.hpp`, commit 7471f7a): 0 mic (headset mic when byte `0x8490cc92` is not 0), 1 line in, 2 radio, 3 USB, 4 resampling. Read by the frame function only (display thread), for the icon and the log |

The input is scaled like the MF-102's AUX CARRIER IN: half of full scale gives the internal carrier's swing.
Louder input squares the carrier off, and quieter input gives a quieter ring. Set the level with the input screen's gain.

**Not yet known (only the unit can tell):**
- whether the block holds this audio block's input or the previous one's (1.5 ms either way);
- what the route's other values mean;
- whether the input is also heard dry through the unit's monitoring while it is used as the carrier.

**The mic key:** its number is not in open-field's documents. While the page is up, ringmod logs any key it doesn't know:
`ringmod: key N went down on the page`. Press the mic key once on the page and send the log line; v0.4 will then use
that key for the carrier switch.

## Files

| File | |
|---|---|
| `recipe.json` | The pack's recipe: name, card, effect ask, knob values and the five more values |
| `ringmod_card.s` | The card, generated by `tools/pack_build.py card` from the recipe. Do not edit it |
| `ringmod.cpp` | The card's functions: `process` (audio thread), `shown`, `input` (shift + knob, grey click), `frame` (page) |
| `ringmod_dsp.h` | The sound: fixed point, 64-frame blocks, stereo, no float, no division, no 64-bit products |
| `ringmod_tables.h` | Generated by `gen_tables.py` from the circuit values (tanh, carrier, 2^x, DRIVE taper and its take-back, MIX law, filters) |
| `cal_drive.cpp` | Measures the DRIVE take-back table on the model (v0.7); its output is pasted into `gen_tables.py` |
| `ringmod_page.h` | Generated by `gen_page.py`: the numerals and labels (Roboto, SIL OFL), 8 input icons (32×32), the eye (`gen_eye.py`: palette, 8 opening stages, 9 disc sizes and 8 slit widths as run-coded masks, inside spans, one RGB565 iris, the blink's rate and shape tables) and the lightning (`gen_bolt.py`: 10 bolts in 52.2 KB of banded masks). About 110 KB of masks and pictures in all (v0.7) |
| `cost_estimate/` | The CPU estimate's harness: `main.cpp` runs fold, pluck and ringmod; count with `valgrind --tool=callgrind` (see the CPU section) |
| `gen_eye.py` | Draws the eye. `python3 gen_eye.py` writes `eye_preview.png` |
| `gen_bolt.py` | Draws the lightning (fixed seeds). `python3 gen_bolt.py` writes `bolt_preview.png`. Needs numpy |
| `test_dsp.cpp`, `v02_ref.cpp`, `test_ref_v02.h` | Computer test of the sound, including a comparison against v0.2 (`test_ref_v02.h` is v0.2's sound). It also renders WAV files |
| `glue_test.cpp`, `glue_prelude.h` | Computer test of `ringmod.cpp`, with stand-ins for the base's functions. It writes the page previews |

## Cost (CPU)

**v0.12:** on the unit the passes below run as hand-written Blackfin assembly, about half v0.11's cycles with the
same samples: `bfin_opt/README.md` has the proof and the simulator's numbers. The estimates below are v0.2-v0.11's.

How the work is shared between the two sides:
- **Shared:** the LFO, the drift, the carrier's frequency and phase (one table lookup a frame, two with an offset), and the ramps.
- **Per side:** the signal path (filters, DRIVE, the two OTAs, MIX, DC blocker, clipper).
- **Same audio on both sides** (and an internal carrier with no offset): the signal path runs once and is copied.

Measured on a computer (not the OP-1), relative to v0.2's mono:

| Case | Cost |
|---|---|
| Same audio on both sides | ×1.01 |
| True stereo | ×1.83 |
| True stereo + offset | ×1.86 |

The recipe declares 70,000 cycles a call. That is an estimate. The real peak is in the unit's log (`effect ... cycles`).
Base 74 switches an effect off only when 8 calls within one second exceed both 2 × 70,000 and 90,000 cycles.

**Calibrated estimate (2026-12-14, `cost_estimate/`).** Instructions executed per call were counted with valgrind on
one compiler (x86-64, -O2, no vectorising) for ringmod and for open-field's `fold` and `pluck`, whose cycles on a unit
are in `docs/level-9.md` (fold peak 22,235; pluck average ~18,000, peak 29,415). That gives 1.4 to 2.1 cycles per
counted instruction. ringmod at DRIVE 100:

| Case | Instructions a call | Estimated cycles |
|---|---|---|
| Same audio on both sides | 12,600 | 18,000 – 27,000 |
| True stereo | 22,500 | 32,000 – 48,000 |
| True stereo + offset | 23,500 | 33,000 – 50,000 |
| EXT carrier, stereo (worst) | 24,100 | 34,000 – 51,000 |
| Worst, USB audio open (+15,000 – 30,000) | | up to ~81,000 |

That is under base 74's 140,000 with about 59,000 to spare, and still under it if the estimate is off by 2×. Close
to the 84,000 most that may be declared. Only an estimate: x86 instructions are not Blackfin cycles, and the docs'
fold and pluck figures may be from earlier versions of them.

## Building

```bash
python3 -I tools/pack_build.py build3 --recipe mine/ringmod/recipe.json --profile profiles/op1f-1.7.3.json --out out/ringmod.pack
python3 -I tools/pack_build.py check --pack out/ringmod.pack
```

Run these from the root of an `open-field` checkout, with this folder at `mine/ringmod/` and the open-xy toolchain
installed (see `docs/build.md`). On a Mac, `Build ringmod pack.command`, in the folder above this one, does all of this.

To regenerate the tables and the page: `python3 gen_tables.py` and `python3 gen_page.py` (and `cal_drive.cpp`, if the drive stage changes). `gen_page.py` needs Pillow,
cairosvg, cairocffi, numpy and the Roboto variable font (it looks for it at `/usr/share/fonts/truetype/google-fonts/ofl/roboto/`).

## Installing it

On a Mac, use the install page's packs section:
1. Connect the unit and click **+**.
2. Pick `ringmod.pack` and send it.
3. Confirm on the unit with T1. The unit restarts.

Or, in disk mode, copy `ringmod.pack` into the `packs` folder.

If something goes wrong, hold the **help** key while you switch on. The unit then starts once without any packs, and you
can delete the file in disk mode.

## What has been tested (v0.7, on a computer)

| Test | Result |
|---|---|
| v0.2 checks (carrier and LFO ranges, sidebands, bleed, MIX law, extremes), same audio on both sides | all pass |
| Against v0.2, DRIVE 0 | Level within 0.01 dB; the difference is about 60 dB below the signal. With DRIVE above 0 the level changes on purpose (the v0.7 take-back): −1 dB at DRIVE 10 to −11 dB at DRIVE 100 against v0.2 for the test's mix of −12 dBFS tones |
| DRIVE take-back | A −12 dBFS sine: +0.00 / +1.50 / +3.00 / +4.50 / +6.00 dB at DRIVE 0 / 25 / 50 / 75 / 100. A −40 dBFS sine: at least as much (+13.9 dB at 100) |
| OFFSET | L/R correlation +1.000 at 0 %, 0.000 at 25 %, −1.000 at 50 %. Moving it glides over one block, with no step |
| Soft clipper | Monotonic, slope 1 at the knee. Largest output 32,765 of 32,767 |
| External carrier | Sidebands equal. Input and carrier bleed below them as with the oscillator. The level matches the waveform difference. Each side is modulated by its own side of the input |
| Mono shortcut | After 256 blocks of the same audio, L = R sample for sample, with no step at the takeover |
| Overflow | `-fsanitize=signed-integer-overflow,shift,bounds`: none, in `test_dsp` (32 checks) and `glue_test` |
| `ringmod.cpp` (`glue_test.cpp`) | 51 checks pass: stereo blocks, older blocks, no memory, EXT and its fallback, the new knob order (shift + red drive, + grey range, + blue wave, + ochre offset), the grey click (key 56), unknown keys, the name covered, the corners' order and contents, value colours, the disc by AMOUNT (dot at 0, full at 100), the slit by the LFO (narrowest at its bottom, widest at its top), the blink (6 in 3 s at 2.0 Hz, 29 in 3 s at 4 kHz), one icon per input kind, crossed socket when the input is not open, no icon with INT or when off, shut when off; the lightning: none at DRIVE 0 or with the lamp off, starting by itself, growing chunk by chunk, all 10 to the edges at DRIVE 100 × red, 4 bolts 8 chunks out at DRIVE 100 × green after a longer pause, painted before the values, none near the icon, fading, and fading when switched off |
| Syntax | Compiles warning-free with open-field's flags (`-Wall -Werror`), with clang (i386, freestanding) and gcc (`-m32`). No memcpy, memset or division helper referenced |

**Not tested:**
- **Not compiled with the Blackfin toolchain.** open-xy has no Linux release; its Mac one runs from `Build ringmod pack.command`.
- **Never run on an OP-1 field.**
- **Real CPU cost:** unknown until the unit logs it (a calibrated estimate is in the CPU section).
- **The live input on the unit.**

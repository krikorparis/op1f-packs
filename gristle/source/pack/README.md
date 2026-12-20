# gristle: the Gristleizer for the OP-1 field (v0.1.7 BETA, by Krikor, 2026-12-20)

**v0.1.7 beta** (card version 8, 2026-12-20; TRANSFER_V017.md, Krikor's page requests and answers). The sound is
v0.1.6's to the bit for FREE and NOTES (`../../test/phase_cut_check.cpp`: 4,000 cases, 96,000 blocks, 5.8 M frames
against v0.1.6's gristle_dsp.h, kept in `../../test/v016_dsp/`: 0 samples and 0 state words differ, lk_play aside;
a planted fault is caught); the assembly is unchanged (the phase reset is the block's C setup). Not built yet.
- **RATE** in SPEED's place on the page and in the docs (the stored value keeps its name, `speed`).
- **The rate on both pages**, with the LFO's wave as a small logo after the label (The Ring's size: 30 x 13 px, 1.6 px
  line, white): `RATE [WIDE] ~`, `SYNC [WIDE] ~` while locked (Krikor: this order, both pages). Shift + blue turns still
  step WAVE. The big wave pictures of the shift page are gone. The widest row (SYNC WIDE + logo) ends at x 142, the
  flag at 148 (glue_test checks it).
- **WIDE as big as the labels** (Roboto 17, white). INPUT / IN+SIG stay small tags.
- **PHASE RST only FREE and NOTES** (shift + grey: a turn right NOTES, left FREE). START and BARS are gone: the stored
  value keeps its range 0..3 (more values are raw), NOTES stays 3, and an older sound's 1 (START) or 2 (BARS) reads
  and plays FREE (Krikor's pick). The tape's place is no longer read (`op1f_tape_now` gone from the pack; GzClock
  without tape_ok / tape_place; GzState's lk_play kept unread, the state's layout is the assembly's). The medium
  glyphs are only FREE / NOTES' letters (the metronome gone).
- **The bottom row lowered** (labels 140, values 162; were 122 / 144): its values end 24 px over the screen's bottom,
  as the top labels begin 25 px under its top. **MIX a horizontal bar**: 12 upright lines (2 px, pitch 5) in the
  value's rows, right-aligned, lit from the left; INPUT's tag and icon still beside MIX and DRIVE.
- **`cycles` 60,000** (was 80,000; Krikor). v0.1.6's unit log (2026-12-20 14.24.30): 45,678 / 45,328 / 45,114 at most
  in the 3 periods printed, 34.4k on average, 0 over.
- Log line: `gristle: version 8 ready (Gristleizer v0.1.7 BETA by Krikor: RATE WIDE, ..., PHASE RST FREE / NOTES; ...)`.
- Tests: test_dsp 101/101, test_clock 14/14 (START / BARS's checks replaced by "an old 1 / 2 plays FREE"), glue_test
  126/126, ASan / UBSan clean. Previews: `preview_v017_overview.png`, `preview_page_shift_wide.png`,
  `preview_page_shift_sync_wide.png`, `preview_page_shift_notes.png` (the others redrawn).

**v0.1.6 beta** (card version 7, 2026-12-20; TRANSFER_V016.md, Krikor's decisions of 2026-12-20). Built in the cloud
with the same toolchain as open-field's (crush.pack rebuilt to its recorded hash); **not yet run on the unit**. Every
change below changes the sound on purpose; v0.1.5's sources and pack: `../../_archive/v0.1.5_beta/`.
- **SPEED's range, NORMAL / WIDE (shift + blue click).** NORMAL is today's law, 0.01 .. 39 Hz, to the bit (GZ_SPEED_UP
  etc. unchanged). WIDE (Krikor: "two modes, normal not indicated, wide in small white text"; law: ours scaled): IC3A's
  charging current x 2.5598 (`gz_wide_k()` in `ref/gz_ref.c`, solved so that SPEED 8000 is 99.00 Hz, the V3 Tabletop's
  top), the reset unchanged: 0.036 Hz (the creep) .. 2.56 Hz at 1000 .. 10.0 Hz at 4000 .. 99 Hz. Tables
  GZ_SPEED_UP_W / GZ_SPEED_AC_W / GZ_SPEED_HZ100_W; the take-back's rate axis and BIAS clean read the range's own.
  Locked, the fastest division the LFO reaches follows the range: 1/64 up to about 146 BPM (NORMAL), about 370 BPM
  (WIDE). A more value `wide` (8, at the end). The LFO stays a step every 4 samples; at 99 Hz the fall (reset) takes
  about 11.6 samples (gz_lock_step's bound is 16). Page: a small white `WIDE` beside SPEED (SYNC while locked) and
  beside WAVE on the shift page. Simulator: unchanged cost (VCA start values at WIDE's top 25,601 cycles a call).
- **DRIVE in HEADROOM's place, -12.0 .. +12.0 dB** (shift + red turn, clockwise more; Krikor's option i). 0 dB is the
  old middle (500); the more value keeps 0..1000, now 0.024 dB a step (GZ_DRIVE_DB in `ref/gz_ref.h`): a sound saved
  with v0.1.5 at the ends comes back 12 dB nearer the middle. Tables regenerated: GZ_DRIVE_VFS(15), GZ_OUT_LG_VCA/VCF,
  GZ_BACK_LG (every other table the same). Shown as `DRIVE  -12.0dB` (no '+', as before).
- **The level cap, +9 dB, VCA and VCF** (Krikor: "the effect must never bring very high levels"). After each block, its
  dry peak and its wet peak (after the take-back, the cap taken off again) move two followers (attack 10 ms, release
  200 ms, a block at a time); the next block's take-back gets `-(wet - dry - 9 dB)` when that is above 0 (the gain only
  ever down). Below -60 dBFS of dry the cap is held as it is (a tail keeps its gain). Before MIX and the soft clipper
  (unchanged). `gz_cap_after` in gristle_dsp.h; the reference has the same (`GzRefKnobs.cap`). Measured
  (`../../test/level_cap_probe.cpp`: 2 modes x 4 waves x DEPTH x BIAS x DRIVE x SPEED x 5 signals at 0 .. -30 dBFS, the
  cap's own followers on the output): before the cap (DRIVE already +-12) VCA most +10.4 dB over the dry, VCF +18.5 dB
  (VCF, BIAS high, DRIVE full, quiet inputs); with it the followers' excess is held at +9.0, and only a block's lag at a
  sharp onset passes (VCA most +9.4 dB, VCF +13.2 dB for 1 .. 3 blocks, 1.5 .. 4.5 ms; VCF 99.9 % of the time under
  +10.5 dB). Cost: the dry's peak in the frame loop and the block's followers: +741 cycles a call at the start values
  (3 %).
- **INPUT modes (shift + red click)**: NORMAL -> INPUT -> INPUT + SIGNAL -> NORMAL, a more value `input` (9). INPUT:
  the unit's live input (mic, the headset's mic or line in) goes through the pedal in place of the place's own sound
  (which is not heard); INPUT + SIGNAL: their sum, saturating. As The Ring's EXT (v0.13): OS 1.7.3's input block read
  at 0x119025a0 (64 frames, L/R interleaved, Q1.31) and its kind at 0x11902e48 (0 mic, 1 line in; radio, USB and
  resampling are not taken), read only; the pack is for OS 1.7.3 only (its catalog entry already says so). With no mic
  or line input open, the place's sound goes through as in NORMAL (The Ring's fall-back) and the page shows a red
  crossed socket. The unit's own monitoring of the input stays audible (the pack cannot mute it, as found with The
  Ring). Page: the input's icon (mic, headset, line) and a small `INPUT` / `IN+SIG` beside MIX and beside DRIVE (the
  click is made with shift held). Before the block: `gz_take_input`, in assembly on the unit (`gz_take_bfin`, The
  Ring's routine): +325 cycles a call (INPUT), +571 (INPUT + SIGNAL).
- Previews: `preview_page_wide.png`, `preview_page_input_mic.png`, `preview_page_shift_input.png`,
  `preview_page_no_input.png` (the others redrawn: HEADROOM -> DRIVE).
- Assembly regenerated (`../../opt/asm/gen_bfin.py`: the dry's peak; gz_take_bfin) and proved against the new C: see
  `../../opt/asm/README.md`, "v0.1.6". Simulator cycles a call: `../../opt/asm/README.md`.
- Tests: test_dsp 101/101 (new: 3 WIDE presets and a capped hot VCF against the reference, WIDE's rates, the cap held
  at +9.00 dB), test_clock 18/18 (WIDE's divisions and inverse), glue_test 127/127 (WIDE and INPUT clicks, tags and
  icons, the input taken and summed, no input, an older sound reads NORMAL, the cap reaches the card's blocks), ASan /
  UBSan clean. The pack wants only op1f_* names.
- Log line: `gristle: version 7 ready (Gristleizer v0.1.6 BETA by Krikor: SPEED WIDE, DRIVE +-12 dB, the level cap +9
  dB, INPUT modes (OS 1.7.3's input block); ...)`.
- Not changed: the VCF (Krikor 2026-12-20, after `../../demo_vcf_range/`: A, today's), the soft clipper, `cycles`
  (80,000 until the unit's log).

The text below is v0.1.5's and older (where it speaks of HEADROOM or DRIVE +-24 dB, v0.1.6 above replaces it).


**v0.1.5 beta** (card version 6, 2026-12-17; heading of v0.1.5: Krikor: the whole code in the OP-1's own form, optimized, the sound
unchanged). Computer-tested only; not built or run on the unit yet.
- **The sound: the same to the bit, its frames in hand-written Blackfin assembly.** On the unit each block's frames run
  in `gristle_bfin.h` (written by `../../opt/asm/gen_bfin.py`: `gz_frames_vca`, `gz_frames_vcf`, the LFO's step);
  `gristle_dsp.h`'s C (`gz_frames_c`) stays the reference and is what the computer's tests run. The block's setup
  (the clock, the take-back, the table positions: about 100 cycles) stays C.
- Proved in the GNU Blackfin simulator against the C, every sample and the whole state of every block: 4,000 musical
  cases (both modes, the four waves, DRIVE / BIAS / DEPTH / MIX / SPEED moved on the way, free and locked in every
  PHASE RST, block lengths 0..64, seven input signals); 30,000 random states of each routine (C3 at its rails, the gate
  from -8 V, MIX and DRIVE ramps, every take-back shift, the LFO free and locked from any phase); 16 faults planted one
  at a time in the rare paths, each caught. Counts and method: `../../opt/asm/README.md`.
- Simulator cycles a call (64 stereo frames), v0.1.4 -> v0.1.5: VCA 63,203 -> 28,915; VCA at the start values 68,776 ->
  24,840; VCF 77,525 -> 37,074; the most of any case 82,711 -> 48,129. The unit is not the simulator (the v0.1.4 unit
  logs were lower than the simulator): `cycles` stays 80,000 until the unit's log with this version.
- **The page holds its picture** (base 33, `op1f_page_hold`; the base's plain black page as the stand-in,
  `op1f_page_stand_in` with 0): a held frame repaints only what changed: a cell (left / right, top / bottom) cleared and
  painted again; the flag whole when the bolt's colours change, or only its band and the bolt's rows over it when only
  the LED's glow or DEPTH change. A frame the base draws whole is painted whole, to v0.1.4's pixels (the ten preview
  pages compared). Simulator cycles a frame (the base's paint code linked): whole 1,083,000; held, nothing moving
  3,700; held with the LED blinking 356,000 on average (591,000 most); the firmware's own clearing and drawing, which a
  held frame also leaves out, not counted. Needs base 33 (the unit's is newer).
- Removed (never used by the pack): gz_node's Newton steps (GZ_NEWTON_VCA was 0), gz_fet_newton, gz_recip; in
  `gristle_tables.h` GZ_RECIP, GZ_RB_VCA, GZ_LAMBDA, GZ_DEPTH_K, GZ_K_C4R6 and the Q30 forms GZ_A_HP, GZ_B_HP,
  GZ_VCA_DIV, GZ_A0, GZ_B3, GZ_B2, GZ_K_FRAC, GZ_AD_BETA, GZ_A_DC (`ref/gen_tables.c` no longer writes them; every other
  number is the same). The page's old paint helpers (paint_text, paint_slot, paint_bar ...) gave way to the cell
  painter. Kept: gz_mul24 (the FET's saturation uses it), gz_block and gz_from_v012 (the tests), gz_umod (the BARS clock).
- Tests: test_dsp 80/80, test_clock 17/17, glue_test 108/108 (new: 6,000 frames, 5,949 held, each the same pixels as
  the frame painted whole; the hold asked every frame; the stand-in asked; 3 faults planted in the held painting, each
  caught), ASan/UBSan: no error (test_dsp's own buffers leak, as in v0.1.4). The Blackfin build (-Werror) wants only
  op1f_* names; the structs' offsets the assembly uses are checked when it compiles.
- Log line: `gristle: version 6 ready (Gristleizer v0.1.5 BETA by Krikor: the sound in Blackfin assembly, the page held ...)`.

The text below is v0.1.4's and older.

**v0.1.4 beta** (card version 5; a beta by Krikor, for the beta testers). Built for the unit by Krikor on 2026-12-15
before the beta changes (that build wanted no C library or libgcc name); the beta itself is computer-tested only.

**What the owner meets** (the effect `gristleizer` in a sound's shift + T3 or the master's on the mixer):

| | Turn | Shift + turn | Click | Shift + click |
|---|---|---|---|---|
| blue | SPEED (Hz); locked: the division 1/1 .. 1/64, one a detent | WAVE | clock lock on / off | the unit's |
| ochre | DEPTH | MODE VCA / VCF | the unit's | the unit's |
| grey | BIAS (shown in volts) | PHASE RST FREE / START / BARS / NOTES | the unit's | BIAS clean |
| red | MIX | HEADROOM (dB) | locked: group normal / dotted / triplet; free: the unit's | the unit's |

- **SHAPE has no knob.** It is fixed where the triangle rises for 50.000 % of its cycle at 0.81 Hz (the build
  document's slow method 2): 1.1618 V on Q2's base, 86.26 on the old 0..100 scale (`GZ_SHAPE_EVEN_V`,
  `../../test/shape_even.cpp`). C7's lag moves the share at fast rates: 49.9 % at 3.5 Hz, 49.1 % at 25 Hz, 48.6 % at
  39 Hz. The 5.3 V step at each reset stays: it is Q2's, and no BIAS removes it. The old `shape` more value stays in the
  list (never moved), unread. The triangle's mean for the take-back moved from -0.16 V to +0.22 V (`ref/gz_ref.c`
  LFO_MEAN, tables regenerated; only that entry changed, `GZ_LFO_MAX` added). Demos re-rendered: levels within
  0.1..0.6 dB of v0.1.3's.
- **Clock lock** (blue click; again: free). SPEED's turns then step the division, slow to fast: 1/1 (a bar of 4 beats),
  1/2, 1/4, 1/8, 1/16, 1/32, 1/64; SPEED's own value is kept for when the lock is let go. A red click while locked
  steps the group: normal -> dotted (x 3/2) -> triplet (x 2/3) -> normal; the division is kept. A division faster than
  the LFO's 39 Hz plays the next slower one of its group (1/64 up to about 146 BPM, then 1/32; 1/64T at 120 BPM plays
  1/32T) and the page shows what plays. The tempo is the effect block's `period` (a 96th of a beat); with no tempo the
  LFO runs free. The ramp is set from a phase that follows the clock (exact to 1/256 of a sample a cycle;
  `gz_lock_step`); Q2, C7 and the control network run as before, so every WAVE and both MODEs lock. Page: SYNC and the
  division in SPEED's place ("1/16", "1/16." dotted, "1/16T").
- **PHASE RST** (shift + grey turn, a step a detent; heard while locked; shown on the shift page in grey, white while
  locked, dark grey while free): FREE (the phase runs on) -> START (metronome: the cycle starts where the tape starts)
  -> BARS (the cycles lie on the tape's grid from its first frame, `op1f_tape_now` each block while the tape plays
  forward at normal speed; after a jump or the loop's return too; a steady tempo assumed) -> NOTES (the cycle starts at
  each note begun on the place's instrument: a `notes` ask, `gristle_note`). A cycle starts with the ramp at its lowest
  (the triangle at its middle, going down).
- **BIAS clean** (shift + grey click, Krikor's choice a): the BIAS that puts the middle of the gate control's swing in
  the middle of the FET's working range (pinch-off -3.0 V .. fully open 0 V: -1.5 V), from the take-back's DC model, at
  the DEPTH, WAVE and rate that play (`gz_bias_clean`). Triangle: BIAS 719 (-5.14 V) at DEPTH 0 .. 870 (-6.84 V) at 100.
- **HEADROOM** (shift + red, was DRIVE; Krikor: "drive -24 dB doesn't make sense"): DRIVE's opposite, 24.0 dB (DRIVE
  0, the quietest into the pedal) .. -24.0 dB (DRIVE 1000), 0.0 at the middle; clockwise more headroom. Shown as a value
  only, in the big numerals like the other slots (no bar: Krikor); no '+' on positive values ("+24.0dB" is 2 px too
  wide for the slot, as BIAS's volts carry none). The more value is still DRIVE's number, so saved sounds sound the same.
- **Page:** SPEED with Hz ("3.53Hz"); BIAS in volts (its wiper: +2.94 V at 0 .. -8.30 V at 1000). Low values as
  outlines: the red band outlined in the rate LED's red (blinking as before), filled from black at DEPTH 0 to that red
  at 1000; the bolt filled from black at BIAS 0 to white at 1000 while its edge goes from white to black; the edge still
  turns red on clipping. Previews: `preview_page_main.png`, `preview_page_low.png` (DEPTH 0, BIAS 0),
  `preview_page_bias_100.png`, `preview_page_sync.png`, `preview_page_shift.png`, `preview_page_shift_sync.png`.
- Log line: `gristle: version 5 ready (Gristleizer v0.1.4 BETA by Krikor: ...)`.
- CPU (x86 instructions a call, valgrind): VCA free 30,300 / locked 30,600 / locked BARS 31,000; VCF 42,800 / 43,200 /
  43,500. Removing SHAPE saves nothing measurable (it was one table read a block).
- Tests: test_dsp 80/80, `../../test/test_clock.cpp` 17/17, glue_test 105/105; ASan/UBSan clean; a 32-bit freestanding
  compile wants no C library or 64-bit helper. (The text helpers count by subtraction; clang for ARM turns that into a
  divide call, the Blackfin build does not: Krikor's v0.1.4 build wanted none.)
- Changed in the beta (Krikor 2026-12-15, after the first v0.1.4): PHASE RST moved from shift + ochre click to shift +
  grey turn (fine BIAS on shift + grey removed); NOTE -> NOTES; the group from shift + red click to red click; DRIVE
  shown as HEADROOM (a value, no bar); Hz after SPEED; declared a beta by Krikor (recipe `about`, log line).

The text below is v0.1.3's and older; where it speaks of SHAPE on shift + grey, its display, BIAS 0..100, DRIVE or the
bolt's grey, v0.1.4 beta above replaces it.

**v0.1.3** (Krikor 2026-12-15, after v0.1.2 ran on the unit; **card version 4**; computer-tested only):
- DEPTH, BIAS, MIX and DRIVE are all 0..1000 (DEPTH, MIX, DRIVE were 0..100), shown as whole numbers 0..100. The pack
  turns them itself on its page (the unit turned DEPTH, BIAS, MIX in about 33 steps over their range): a slow detent
  is 5 of 1000, so 200 detents over the range and two detents a shown unit; faster turns up to 60 a detent, by the
  detents of the last 100 ms (`SPIN_STEP` in `gristle.cpp`). DRIVE on shift + red the same. Krikor: "an analog
  emulation, there are no steps on the machine". The sound reads its 101-entry DEPTH / DRIVE tables between entries
  (linear, exact at v0.1.2's values: test_dsp unchanged at 80/80), and DRIVE's input level is ramped over each block as
  MIX is. Old sounds: DEPTH, BIAS, MIX come back where they were (the unit keeps knob positions); DRIVE (a more value,
  kept as the pack's number) comes back at a tenth (50 -> 5): set it again;
- shift + a click of the grey knob (key 56): SHAPE to 86, the balanced triangle (rise = fall, shown red). A click
  without shift stays the unit's;
- the SHAPE wave is never greyed (it was, outside the triangle position). Note: as in the circuit, only the triangle
  position goes through Q2, so SHAPE is heard there only (in VCA and VCF alike);
- the bolt is drawn as in v0.1/v0.1.1 (no fold, no break-up); BIAS sets its brightness, grey (BIAS 0) to bright
  white (100). The wet level no longer brightens it. Edge red on clipping and the band (rate LED) unchanged. The
  fold / break-up files are in `../../_archive/v0.1.2_bolt_breakup/`. Previews: `preview_page_bias_0.png`,
  `preview_page_bias_100.png`.
- (2026-12-15) the v0.1.2 build was left out at boot ("1 left out"): `c % GSW_BINS` called libgcc's `___modsi3`. Fixed;
  `Build gristle pack.command` now refuses a pack that wants a libgcc / C library name.

The text below is v0.1.2's; where it speaks of the bolt's fold and break-up, of SHAPE greyed, or of the unit turning
DEPTH, BIAS and MIX, v0.1.3 above replaces it.

**v0.1.2** (the project's only working version since 2026-12-15; card version 3) = v0.1.1 plus:
- sound: the FET's gate control reaches about -5.5 V at high BIAS with DEPTH up; v0.1.1's node-X tables stopped at
  -3.5 V. Rows below it (1/8 V from -6 V) and the VCA's take-back from -6 V: VCA at BIAS 850..1000, DEPTH 100 now
  -53..-61 dB against the reference (v0.1.1 -23..-29 dB);
- sound: C3's voltage was clamped at 4 V, but it reaches about 8.8 V while IC2B is held at a rail (VCF, DRIVE 70..100):
  the held stretches ended early. Now +/-10 V: VCF at DRIVE 80..100 -30..-53 dB against the reference (v0.1.1 -1..-15
  dB, levels the same). **This changes the sound of hot VCF settings** (demo: `../../demo/vcf_tri_hot_*`,
  `vcf_tri_drive100_*`; v0.1.1's: `../../_archive/v0.1.1/demo_v0.1.1_new_presets/`);
- two clamps that could never act removed (VCA node X, output): about 4.5 % fewer instructions in VCA, 1.7 % in VCF;
- sound (2026-12-15, Krikor): no recompute while IC2B is held (VCF): the hottest VCF settings no longer follow the
  reference sample for sample (error -5..-15 dB at DRIVE 80..100, levels within 0.4 dB), judged trivial by ear; worst
  VCF 52,100 -> 43,600 x86 instructions a call. The held tables are gone (`gristle_tables.h` 585 -> 443 KB of source);
- SHAPE starts at 53 (0.53, where the step at the ramp's reset vanishes) instead of 56; saved sounds keep their value;
- page: BIAS folds and electrifies the bolt (from v0.2); from BIAS 55 the bolt itself breaks up (each 4-row segment
  folds with its own random gain). No lines drawn;
- shift page: SHAPE is drawn as the triangle it makes, the WAVE picture's size, red where it rises as long as it falls.
MIX unchanged (v0.1.1's 100 leaves the dry at -90 dB).

v0.1.1 = v0.1 (Pedal Parts circuit, same sound and page) with two changes, for comparison with v0.2 (the V3 circuit):
SPEED in finer steps (0..8000, stepped by the pack on its page as the MF-102's FREQ), and a take-back that cuts less at
high DRIVE (see "The output"). v0.1's files: `../../_archive/v0.1_original/`.

An effect in the unit's own lists, named **`gristleizer`**: an emulation of the Gristleizer (Pedal Parts / FuzzDog PCB
of 2016, after R. Gwinn's "Guitar Effects Pedal", Practical Electronics, July 1975). Stereo. Built like The Ring
(open-field base, levels 8 and 10, base 65's more values). It stands on the unit's `nitro`: a sound saved with it keeps
nitro's name and knobs, switched off, and plays dry on a unit without the pack. It changes no place of the firmware.

**Status (v0.1.2): not yet compiled for the unit, not yet run on the OP-1.** v0.1.1 ran on the unit (log lines and
cycles in `../../docs/unit_logs/`). v0.1.2's changes are checked on a computer only.

## Knobs

| Knob | Without shift | Range | With shift (page T3) | Range |
|---|---|---|---|---|
| blue | SPEED (pedal's 10kA pot) | 0..8000 (v0.1.1; eighths of v0.1's steps): 0.01 Hz (only the op amp's offset moves it) .. 39 Hz; v0.1.4 locked (blue click): the division 1/1 .. 1/64 | WAVE (S1) | rising ramp, falling ramp, triangle, square |
| ochre | DEPTH (10kB) | 0..100 | MODE (SW2) | VCA / VCF |
| grey | BIAS (100kB) | 0..1000 = the pot from 35 % to fully clockwise; v0.1.4 shown in volts | v0.1.4 beta: PHASE RST (SHAPE fixed) | FREE / START / BARS / NOTES |
| red | MIX (was LEVEL) | 0 dry .. 100 the pedal alone | DRIVE (not in the pedal); v0.1.4 beta shown as HEADROOM | 0..100 = -24..+24 dB into the pedal (HEADROOM +24..-24 dB) |

v0.1.4 beta, the clicks: blue = clock lock on / off; red (locked) = group normal / dotted / triplet; shift + grey = BIAS
clean. The other clicks stay the unit's.

- SPEED on the page (v0.1.1, as v0.2 and the MF-102 pack's FREQ): the pack turns the value itself, 5 steps a detent on a
  slow turn, up to 200 on a fast one (by the detents of the last 100 ms); the LFO tables (1001 entries) are interpolated
  between v0.1's steps. Moved by an LFO layer, SPEED uses the whole 0..8000.
- BIAS clockwise pinches the FET: louder in VCA, lower in VCF. Below 35 % of the real pot the FET's gate-source
  junction holds it fully open even with DEPTH full, so that part of the pot does nothing; the OP-1 knob covers the rest.
- The LFO's rate LED (Q3) is the flag's red band; the bolt brightens with the output level; the bolt's black edge turns
  red while an op amp of the audio path clips.
- v0.1.2: BIAS folds the bolt as a wavefolder folds a wave (gain 1 at BIAS 0, the bolt as drawn, to 2.2 at 1000); past
  gain 1 it is electrified (every 32 ms the fold and the bolt's 4-row segments jitter). From BIAS 550 (shown 55: where
  the VCA's tremolo dips most at DEPTH 100) the bolt itself breaks up (Krikor's choice B of three, 2026-12-15): every
  32 ms each 4-row segment folds with its own random gain, spread +/-0.25 at 550 .. +/-1.85 at 1000, and the common gain
  flickers up to +/-0.34 more. Drawn with the bolt's and edge's own masks only (no lines). Switched off: folded, still.
  Previews: `preview_page_fold_500.png`, `preview_page_breakup.png`, `preview_breakup_bias70.gif`,
  `preview_breakup_bias100.gif`; the three options shown before the choice: `../../_archive/v0.1.2_history/proposals_page/`.
- v0.1.2, shift page: SHAPE is shown as two cycles of the triangle it makes (the pack's own LFO, slow; drawn again
  when SHAPE changes, `gristle_shape_wave.h`), 58 x 28 px like the WAVE picture opposite and at its height; no words, no
  scale (Krikor 2026-12-15). The wave turns red where it rises as long as it falls (SHAPE 86: the build document's method
  2, depth full and rate right down, "even up and down slopes"; 86 at SPEED 100, 300 and 800, 0.1..0.8 Hz). Previews:
  `preview_page_shape_start.png` (53), `preview_page_shape_even.png` (86).
- SHAPE is greyed on the shift page when the wave is not the triangle: only the triangle uses it (as the trimmer).
- The OST trimmer is fixed where the build document sets it: the triangle centred on 0 V.

### Why SHAPE on a knob and OST fixed (the trimmers)

The model shows that Q2 cannot make a symmetric triangle: its saturated side rises at 0.42 V/V and its active side
falls at 0.75 V/V. SHAPE moves where the fold happens:
- at 53 the triangle has no step but is lopsided (one side lasts about two thirds of the cycle). v0.1.2 correction:
  v0.1 put "no step" at 56 (the reference's GZ_SHAPE_CAL, 0.5556); measured on the reference and on the pack at a slow
  rate (0.81 Hz), the step vanishes at 53 (0.533) and is 0.39 V at 56. At 39 Hz C7's lag moves it to 57. SHAPE
  starts at 53 since 2026-12-15 (Krikor);
- towards 100 it gets even up and down durations but a step of up to 5 V at each ramp reset (a saw-like jump);
- towards 0 the opposite.
That is a real change of sound, so it has a knob. OST only shifts the triangle's centre, which BIAS already does (OST is
scaled by DEPTH, BIAS is not); and off-centre it pushes the triangle into IC3C's rails. It is fixed.

## The output ("compensation")

The pedal has up to 39 dB of gain (VCA, FET off: IC2A x11, IC2B x8.25) and 48 dB at the band-pass's centre (VCF). The
pack takes it back so that the wet output sits near the dry level:
- **by DRIVE and mode:** the reference model measured, for every DRIVE value, the wet gain of a sawtooth chord (VCA: FET
  off; VCF: averaged over five BIAS settings) and the pack divides it out (tables `GZ_OUT_LG_VCA` / `GZ_OUT_LG_VCF`);
- **VCA only, by BIAS, DEPTH, WAVE and SPEED:** the gain at the most pinched gate the LFO reaches (after the control
  network's smoothing at that SPEED) is taken back (`GZ_BACK_LG`). So the top of the tremolo is at the dry level, and the
  dips go below it;
- then a fixed soft clipper (linear to 0.875 full scale, tanh above): no sample ever reaches full scale.

**v0.1.1 changes (the take-back cut too much at high DRIVE):**
- `GZ_BACK_LG` is measured through the whole VCA path (IC2A x11 and its rails, node X, IC2B x10 and its rails), the same
  way as `GZ_OUT_LG_VCA`. v0.1 used node X's ratio for one swing and left IC2B's clipping out, so at DRIVE 70..100 the
  two terms disagreed: a tremolo lost 4-6 dB more than at low DRIVE, a static VCA gained up to 8 dB.
- The calibration level is per mode (`GZ_REF_FS_VCA` / `GZ_REF_FS_VCF` in `ref/gz_ref.h`): VCA -6 dBFS peaks, VCF -3 dBFS
  (v0.1: -12 dBFS for both). At high DRIVE the pedal compresses, so a signal hotter than the calibration level comes out
  under the dry level and a quieter one over it; v0.1's -12 dBFS cut most OP-1 material (-6..0 dBFS) at high DRIVE.
- The calibration probe stays under the output clipper (it could touch it before; small effect at -12 dBFS).

Measured on the pack (`../../test/level_sweep.cpp`, `../../demo/level_sweep.txt`): inputs from -18 to 0 dBFS peaks, DRIVE
0..100, the most the level drops below its own DRIVE-0 level:

| | v0.1 | v0.1.1 | most it rises (v0.1.1) |
|---|---|---|---|
| VCA tremolo (DEPTH 60) | -8.6 dB | -3.6 dB | +7.9 dB (quiet input, DRIVE 100) |
| VCA static | -1.0 dB (but up to +9.1) | -3.9 dB (0 dBFS input, DRIVE 100) | +3.2 dB |
| VCF sweep / static | -10.1 dB | -2.1 dB | +13.5 dB (-18 dBFS input, DRIVE 100; the soft clipper still holds the peaks) |

Unchanged by design: a deep tremolo averages about 9-10 dB under the dry level (the top is at it, the dips below), and the
band-pass passes little of a kick drum (VCF on drums: -7..-12 dB at low DRIVE). The demo (`../../demo/levels.txt`) is
v0.1.2's (v0.1.1's: `../../_archive/v0.1.1/demo/`; v0.1's: `../../_archive/v0.1_original/demo/`).

There is no output LEVEL any more (the red knob became MIX): the unit's own track levels are the way to trim.

## The circuit as modelled (ref/gz_ref.c)

Every stage of the schematic, at the Pedal Parts part values:
- input C1/R1 high-pass (33.9 Hz); IC2A (4558) x11, its rails;
- node X: R4 10k, the 2N3819 (Vishay's SPICE model: Beta 1.304m, Vto -3 V, Lambda 2.25m, a soft edge at pinch-off),
  in both directions: below 0 V the drain acts as the source;
- the FET's gate: R5 1M and D1 (1N4148, 0.37 V at 8.6 uA): the gate follows the control + 0.37 V, is held at most
  0.50 V above the source (gate-source junction) and at most 0.50 V above a negative drain (gate-drain junction: the
  gate follows the drain and the channel opens on negative swings: the asymmetric "FET clipping"); R5's current also
  lifts the control node by about 0.4 V;
- VCA: R9 into IC2B (x10); VCF: the multiple-feedback band-pass (C2, C3 6n8, R10 470k) with the FET as its shunt
  (341 Hz FET off .. 3.2 kHz fully on), solved per sample (trapezoidal), with IC2B's rails inside the loop (when it
  clips, the loop opens and node X is solved with the op amp held);
- LFO: IC3A integrator (SPEED's wiper resistance included), IC3D Schmitt trigger with D2/R11's reset (0.26 ms), the
  ramp -4.17 .. +3.78 V; S1's four positions: the ramp, IC3C x -1, Q2's fold (2N3906, Ebers-Moll, solved offline into a
  table) summed by IC3C with R26 || C7, IC3C as a comparator through R28 into DEPTH; the TL074's 3 mV offset makes the
  LFO creep at SPEED 0 (a 71 s cycle);
- control: R7, C4, R6, C5, R8 and both pots' wiper resistances; its two poles (0.24 ms and 4.8 ms) round a fast square;
- supply: 9 V in, -8.3 V from the ICL7660S under load: every op amp clips lower on its negative side (4558 +8.0 / -7.3 V,
  TL074 +7.5 / -6.8 V), and IC3D's thresholds are uneven.
- Stereo (not in the pedal): the right path's FET pinches off 0.09 V lower (two parts from one bag), so a mono source
  opens slightly differently left and right.

## The pack's version of it (gristle_dsp.h)

Fixed point (volts Q24, node X of the band-pass Q27), no float, no division, no 64-bit product, no helper calls.
Differences from the reference, all measured by `test/test_dsp.cpp`:
- node X in VCA mode: 2-D tables of Vx / Vth solved by the reference (gate in 1/64 V, 1/32 V columns within +/-1 V
  where the FET bends); largest error 4.4 % of node X at one corner; v0.1.2: below a gate of -3.5 V, rows of 1/8 V down
  to -6 V (`GZ_RATIO_VCA_LO`);
- v0.1.2 (item c): while IC2B is held at a rail (VCF), node X is not solved again (the reference does): the linear
  step stands;
- C3 (VCF) within +/-10 V (v0.1.1: 4 V, too low while IC2B is held);
- VCF node X: the FET evaluated once at the linear prediction, then one Newton step without division;
- the LFO and the control network in steps of 4 samples (the ramp's resets sample-exact; C4 solved exactly over the
  step); the gate interpolated in between;
- Lambda left out of the VCF's FET (under 0.2 % at the millivolts across it).
Result against the reference on synth, pluck and drum material (v0.1.2: 20 presets x 3 sources, 7 added at high BIAS
and hot VCF): error -41 to -71 dB in VCA, -27 to -53 dB in VCF but the two hottest presets (DRIVE 80..100 with IC2B held: -5..-23 dB, item c), levels within 0.35 dB; LFO rates within 0.1 %. Plus: MIX 0 passes the input (to the last 7 bits),
silence after a loud burst stays under -80 dBFS, 20,000 blocks of random knobs and full-scale noise / sines / rails
never reach full scale; clean under the address and undefined-behaviour sanitizers.

## CPU

v0.1.2 (2026-12-15, item c in), x86-64 instructions a call (`../../cost/trials_v011/run_cost_v011.sh`, 10 settings, SHAPE
53; needs valgrind; gcc 13.3): VCA 31,300..31,600, VCF 40,700..43,600 (before item c, same compiler: VCA 35,100..35,400,
VCF 44,000..52,100; v0.1.1 VCA 36,600..37,000, VCF 44,800..53,100). The VCA's drop comes from the compiler (no VCA code
changed: the smaller VCF branch changes how the shared block loop is compiled) and may not hold on the Blackfin.
Unit (v0.1.1, 5 logs): steady 48,300..50,200 cycles average, 54,800..61,000 most; spikes up to 98,224 in periods with
knob turns on the page (cause not known). The page's frame call (v0.1.1) 4.6..5.9 ms; v0.1.2 adds the fold and
break-up (278 row paints instead of 2 masks) and the SHAPE mask (58 x 28, remade only when SHAPE changes), no lines:
**to be measured on the unit** (log line `cards: 'gristle' frame call`).

v0.1's estimate, kept for reference:

x86-64 instructions per 64-frame call (`../../cost/run_cost.sh`, as The Ring's harness): The Ring 21,700;
gristle VCA 36,600; **gristle VCF with IC2B clipping (the worst case) 47,700**. The Ring measured 21,000-27,000 cycles
on the unit (40,600 with USB audio open), so gristle should land near 46,000-59,000 cycles, plus 15,000-30,000 with USB
audio open. Declared: 80,000 (the most is 84,000). Base 74 would switch it off only above 160,000. To be settled by the
unit's log line `effect 'gristleizer' ... cycles`.

## Install

Build with `../Build gristle pack.command` (it uses the open-field checkout and toolchain The Ring's build set up), then
the install page's packs section (+, gristle.pack, send) or copy it into `packs` in disk mode. If the unit misbehaves:
hold the help key while switching on (starts without packs), then delete gristle.pack.

## Files

| File | What |
|---|---|
| `recipe.json` | name, card, the effect ask (rides nitro, 80,000 cycles, 256 bytes), 4 knobs and 4 more values |
| `gristle_card.s` | generated by `tools/pack_build.py card` from the recipe; do not edit |
| `gristle.cpp` | the card's functions: process (audio thread), shown, input (shift + knob), frame (page) |
| `gristle_dsp.h` | the sound, fixed point |
| `gristle_tables.h` | generated by `ref/gen_tables.c` from the reference model; do not edit |
| `gristle_page.h` | generated by `gen_page.py` (numerals, labels, wave pictures, the flag from `flag_source.png`) |
| `gristle_page_fx.h` | generated by `gen_page_fx.py` from `gristle_page.h`: the bolt's centre on each row (the fold, the break-up) |
| `gristle_shape_wave.h` | generated by `gen_shape_wave.cpp` from `gristle_dsp.h`'s LFO: the SHAPE display's waves and the even mark |
| `glue_test.cpp`, `glue_prelude.h`, `glue_png.py` | the card and page with stand-ins for the base; previews |
| `preview_*.png` | the page as the test paints it |

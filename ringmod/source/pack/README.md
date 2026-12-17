# ringmod ("The Ring"): the MF-102 ring modulator as an OP-1 field effect (v0.12 BETA by Krikor)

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

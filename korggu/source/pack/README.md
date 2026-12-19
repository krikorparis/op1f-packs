# Korggu: a chromatic tuner for the OP-1 field (open-field pack `korggu`)

v0.2 BETA by Krikor. A precise tuner that you insert as an effect, on a green Vectrex-style vector screen. Named for
the love of Korg's and Boss's pedal tuners.

Built for OS 1.7.3 with open-field (level 10, base 65's more values). It changes no place of the firmware; it reads
the unit's input block where OS 1.7.3 keeps it (the same place The Ring's EXT reads).

## Using it

- **On a sound**: shift + T3, pick `korggu` in the list of effects (it sorts between `grid` and `mother`). Press T3 to
  see its page. Play a note.
- **For an external instrument** (guitar, bass, voice): put `korggu` on the **master** (mixer, master effect), open
  its page, and click the **grey** knob to switch the source to INPUT. It takes the mic (built-in or headset) and
  line in, not the radio or USB (the page says NO INPUT).
- Switched on, Korggu lets the sound through (THRU, the default since v0.2). Click the **red** knob to MUTE it while
  you tune, as a Boss pedal does. T3 switches the effect off.
- It listens **only while its page is on the screen**.

| Control | What it does |
| --- | --- |
| blue knob | REF: A4, 430.0 to 450.0 Hz. A slow turn moves 0.1 Hz a detent, a fast one 1 Hz |
| shift + blue click | REF back to 440.0 |
| ochre knob | TRANSPOSE: -12 to +12 semitones added to the note shown (a Bb instrument: +2). The sound is not changed |
| shift + ochre | note names: C D E or DO RE MI |
| grey knob | GATE: how loud a sound must be to be read, -80 to -20 dBFS (40 = -56 dBFS) |
| grey click | source: SOUND (what goes through the effect) or INPUT (mic / line in) |
| red knob | SPEED: how fast the reading follows (0 calm, 100 nervous) |
| red click | THRU / MUTE (THRU by default) |

REF, TRANSPOSE, GATE, SPEED, the note names, the source and MUTE/THRU are kept with the sound.

## The screen

- The note, big, with its sharp and its octave (A4 = 440 Hz is octave 4). With no note: a turning wireframe.
- The needle over -50 to +50 cents. The left triangle lights when the note is flat (tune up), the right one when
  sharp; both when in tune.
- The strobe at the bottom: its bars run right when sharp, left when flat, and stand still in tune.
- Left: the frequency in Hz and the source. Right: the deviation in cents, to a tenth, and MUTE or THRU.
- In tune (within 1 cent for a third of a second): brackets round the note and a burst of rays.
- Colours: the note, the needle and the middle mark are green when far off, turn whiter as the note comes within
  20 cents, and red once in tune. The arrows are red while lit (flat or sharp), white in tune, dim green otherwise.
  Everything else stays Vectrex green.

## How precise

The ear (`korggu_pitch.h`) finds the period with YIN and then measures it again across up to 3400 frames (77 ms),
four times finer at each step. On a computer (`test_pitch.cpp`, 6000 notes from B0 to C#7, sine, saw, square,
a plucked string, a tone with its 2nd harmonic louder than the first, 0 to -50 dBFS): the right note every time,
worst error 0.13 cent on steady tones, mean about 0.015 cent; no note named in noise alone. A plucked string with
real stiffness reads about 0.5 cent sharp on average: its harmonics are sharp, so this is the string, not the ear.
On the unit, the limit is the unit's own sample clock (taken as 44,100 a second, as open-field's documents say):
not yet checked against a reference tuner.

## Cost

- Audio thread, a block: 415 cycles (THRU), 561 (muted), 2,522 for the one block that fades after a switch
  (GNU Blackfin simulator). The recipe declares 6,000.
- Display thread: the ear every second frame, 233k cycles on average, 414k at most (low notes); the page 0.88M
  cycles a frame on average, 0.93M at most (simulator, with a copy of the base's line routine). The unit usually
  runs slower than the simulator (The Ring's unit / simulator was about 1.2 to 1.6). The log gives the unit's
  numbers every ~10 s while the page is up and on.
- Memory: 16 bytes of working memory a place; 42 KB of the pack's own zeroed memory (the ring, the ear, the
  stroke list); 15.5 KB of code and tables.

## Files

| File | What |
| --- | --- |
| `korggu.cpp` | the card's functions: process, keys and knobs, frame, log |
| `korggu_pitch.h` | the ear (integer only, no division but by shift and subtract) |
| `korggu_dsp.h` | the audio thread's work (capture, mute fade) and its C references |
| `korggu_bfin.s` | the inner loops in Blackfin assembly, bit for bit the C references |
| `korggu_page.h` | the page: the beam (glow, then core), letters, arc, needle, strobe, wireframe |
| `korggu_font.h`, `gen_font.py` | the vector letters |
| `korggu_tables.h`, `korggu_log2.h`, `gen_tables.py` | the tables |
| `recipe.json`, `korggu_card.s` | the pack's recipe and its card (`pack_build.py card`) |
| `test_pitch.cpp` | the ear's precision on a computer |
| `glue_test.cpp`, `glue_prelude.h` | the card's functions on a computer with stand-ins for the base |
| `render_preview.cpp`, `gen_preview.py` | the page drawn on a computer: preview_sheet.png, preview_tuning.gif |
| `bfin_opt/` | the simulator's proof and cycle counts (`run_sim.sh`, `sim_page.cpp`) |
| `../release/` | the beta upload: catalog entry, notes, manual, tile picture, upload script, pull request text |

Tests on a computer:

```bash
g++ -O2 -std=gnu++11 -o test_pitch test_pitch.cpp && ./test_pitch 6000
g++ -std=gnu++11 -DOP1F_HOST -I../../../open-field-main/module -include glue_prelude.h glue_test.cpp -o glue_test && ./glue_test
g++ -O2 -std=gnu++11 -o render_preview render_preview.cpp && mkdir -p frames && ./render_preview frames && python3 gen_preview.py frames .
```

The simulator (needs the Blackfin toolchain and simulator of `MF102_RingMod/pack/ringmod/bfin_opt/build_bfin_toolchain.sh`):

```bash
bash bfin_opt/run_sim.sh
```

## If something goes wrong

Hold the help key while switching on (the unit starts without packs), then delete `korggu.pack`.

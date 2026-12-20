# ringmod: source

The source of `ringmod.pack` (the effect `the ring`), v0.15b beta (card version 15), by krikorparis.

v0.15b: the SOURCE under the eye drawn as icons, the carrier first (mic -> keys, wave -> mic, wave -> mic + keys,
keys -> mic; nothing in NORMAL). Page only: the sound code compiles to v0.15's assembly.

v0.15: RANGE NOTE (the carrier follows the lowest synth note held, times a ratio /4 .. x8); MIX drawn as a horizontal
bar. Outside NOTE the sound is v0.14c's to the bit (`run_sim_v15old.sh`). v0.14c: the LFO's corner the same with or
without shift, a quaver and phase sign for PHASE RST MIDI NOTE.

v0.14b: the carrier triangle (new sounds) or sine on shift + grey turns, RANGE +LO / LO / HI on the grey click, PHASE RST
FREE / MIDI NOTE on shift + blue click, the LFO's wave on shift + blue turns; the square carrier, RANGE SYNC and the
tempo grid are gone. With the sine carrier and v0.12's settings the sound is still v0.12's to the bit (`run_sim13.sh`).

v0.13: five sources (shift + red click), carrier and LFO waves from the circuit, RANGE +LO / LO / HI / SYNC, PHASE RST
with 8 settings, the eye following the audio. The new per-sample loops are Blackfin assembly too (`gen_rm.py`). At
v0.12's settings the sound is v0.12's to the bit, and the new features' assembly is its C's to the bit (both proved in
the GNU Blackfin simulator: `pack/bfin_opt/`, `run_sim13.sh` and `run_sim_v13.sh`).

v0.12: the sound's passes run as hand-written Blackfin assembly (`ringmod_chan_bfin.h`, written by `gen_rm.py`), at
about half v0.11's cycles, with v0.11's sound to the bit (proved in the GNU Blackfin simulator: `pack/bfin_opt/`).

An emulation of the Moog MF-102 ring modulator (moogerfooger, PCB 11-330D) for the OP-1 field, built with open-field
(card level 10, base 65's more values). It changes no place of the firmware. For its external carrier it reads OS
1.7.3's live input block and input kind word (places found by the packs `loopback` and `mictrig`).

| Folder | What |
|---|---|
| `pack/` | the pack: `ringmod.cpp` (card, controls, page, tempo-lock controls), `ringmod_dsp.h` (the sound, fixed point, and the tempo lock), `ringmod_tables.h` (made by `gen_tables.py`), `ringmod_page.h` (made by `gen_page.py`, with `gen_eye.py` and `gen_bolt.py`, from Roboto), `ringmod_card.s` (made from `recipe.json` by open-field's `tools/pack_build.py card`), `glue_test.cpp` (the card and page on a computer), `test_dsp.cpp` (the sound, against `v02_ref.cpp` / `test_ref_v02.h`), `test_clock.cpp` (the tempo lock), `cal_drive.cpp` (measures DRIVE's take-back table), `README.md` (the pack in detail); v0.12: `ringmod_chan_bfin.h` (the channel pass, the carrier pass and the lock's division in Blackfin assembly, a top-level asm included by `ringmod_dsp.h` when `ringmod.cpp` defines `RM_ASM`; the C beside it stays the reference and runs on a computer), made by `gen_rm.py` from `ringmod_tables.h` |
| `pack/bfin_opt/` | v0.13: `run_sim13.sh` / `run_host13.sh` (v0.13 at v0.12's settings against v0.12's sound, `ref_v012/`), `run_sim_v13.sh` (the new features, assembly against C), `bench13.sh`; v0.12: the assembly's proof against v0.11's sound (`ref_v011/`) in the GNU Blackfin simulator (`run_sim.sh`), the same on a computer (`run_host.sh`), cycle benchmarks (`bench.sh`, `chan_udiv.sh`), and the script that builds open-xy's compiler and the simulator on Linux; its `README.md` has the results |
| `ref/` | the floating-point reference model of the circuit (`mf102.c`, `mf102.h`), its measurements (`test.c`) and a WAV renderer (`render.c`) |
| `pictures/` | the page as the computer renders it |

`pack/README.md` was written in the project it comes from: names there such as PROGRESS.md, `cost_estimate/` and
`ui_refs/` are that project's and are not in this folder.

## Build

Put `pack/`'s files in an open-field checkout as `mine/ringmod/`, then, in that checkout (with its toolchain set up):

```
python3 -I tools/pack_build.py build3 --recipe mine/ringmod/recipe.json --profile profiles/op1f-1.7.3.json --out ringmod.pack
python3 -I tools/pack_build.py check --pack ringmod.pack
```

The pack code divides only by powers of two (the Blackfin has no divide and no pack is offered libgcc; the tempo lock
divides with shifts and subtractions, `rm_udiv`): `check`'s `wants:` must name no `___...`, `_mem...` or `_str...`.

## Test on a computer

From `pack/`:

```
c++ -O2 -std=gnu++11 -Wall -Werror test_dsp.cpp v02_ref.cpp -o test_dsp && ./test_dsp
c++ -O2 -std=gnu++11 -Wall -Werror test_clock.cpp -o test_clock && ./test_clock
c++ -std=gnu++11 -O1 -DOP1F_HOST -I<open-field>/module -include glue_prelude.h glue_test.cpp -o glue_test && ./glue_test
```

v0.12 beta: all three pass (as v0.11's: 32, 35 and 100 checks). `python3 gen_tables.py` makes `ringmod_tables.h` again,
then `python3 gen_rm.py out.s ringmod_chan_bfin.h` makes `ringmod_chan_bfin.h` again; `python3 gen_page.py`
makes `ringmod_page.h` again (needs cairocffi, cairosvg, numpy, Pillow and the Roboto variable font; the font's path is
at the top of `gen_page.py`). The reference model, from `ref/`:
`cc -O2 -std=c99 mf102.c test.c -o mf102_test -lm && ./mf102_test`.

## Credits

The circuit: Moog's MOOGERFOOGER RING MODULATOR schematic, PCB 11-330D. The live input's places: seajaysec's
`loopback` (github.com/seajaysec/loopback-op1f) and erhenius's `mictrig` (github.com/erhenius/OP-1F-Mic-Trigger). The
numerals and labels: Roboto (SIL Open Font License). Built with open-field's card levels and toolchain.

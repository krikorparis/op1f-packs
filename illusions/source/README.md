# illusions: source

The source of `illusions.pack` (the synth engine `illusions`), v0.54 beta (card version 54), by krikorparis.

An Ensoniq Mirage voice for the OP-1 field, from the Illusions plugin: two layers of 8-bit samples taken through the
Mirage's sampling path, played by its DOC (ES5503) and voice line, then the CEM3328 filter with resonance. Built with
open-field (card level 10; base 65's more values, sample drops, `op1f_read_part`). It changes no place of the firmware; since v0.53
`il2_guard.h` calls three of its file routines (size, open, close) and reads the path of the last saved preset, after checking that they are there.

| Folder | What |
|---|---|
| `pack/` | the pack: `illusions.cpp` (card, controls, drops, layer files, page), `illusions_dsp.h` (the sound, fixed point; its C is the reference and what the computer tests run), `illusions_filt_bfin.h` and `illusions_filt_tab.h` (v0.50: the sound's loops in Blackfin assembly and the filter's tables, made by `opt/asm/gen_filt50.py`), `illusions_imp_bfin.h` (v0.33h: the sampling path of a drop in Blackfin assembly, made by `opt/imp33asm/gen_imp.py`), `illusions_keys.h` (v0.33: the input function in Blackfin assembly), `illusions_rec_bfin.h` (v0.42: the listening stage at the master, which records EXT / MASTER, in Blackfin assembly), `illusions_tables.h` (made by `gen_tables.py`, which reads `opt/import33/comp33.json`), `illusions_fs.h` (the page's centre animation, made by `graphics/gen_low_data.py`), `illusions_card.s` (made from `recipe.json` by open-field's `tools/pack_build.py card`), `empty.json` and `preset_*.json` (the bundled sounds) and `illusions_presets.h` (their values and samples), made by `presets/gen_presets.py`, `il2_guard.h` (v0.53: a saved preset's name stays taken after disk mode) and its test `test_guard.cpp`, `glue_test.cpp` (the card and page on a computer), `files_test.cpp` (v0.40-v0.41: the layer files' life: drops, copies, saves, the two folders, numbers, the count note), `test_rec.cpp` (v0.42-v0.45: recording from EXT / MASTER: the same codes as the same audio dropped, the note keys, the source, the meter, the clock, the log's level), `test_held.cpp` (the held page against the page drawn whole, with the base's paint code; v0.48: also the empty instrument and its title), `README.md` (the pack in detail, version by version) |
| `opt/asm/` | v0.50: `gen_filt50.py` with `gen_line50.py` (write `pack/illusions_filt_bfin.h` and `pack/illusions_filt_tab.h`: `python3 gen_filt50.py ../../pack/illusions_tables.h out.s ../../pack/illusions_filt_tab.h ../../pack/illusions_filt_bfin.h`). v0.8 to v0.49: `gen_filt.py` and its proofs against the C in the GNU Blackfin simulator: `run_fuzz8.sh`, `run_fuzz18.sh`, `run_mod_render.sh`, `run_be13.sh`, `run_xf_render.sh`; cycles: `run_micro18.sh`, `bench18.cpp`, `bench24.cpp`, `bench25.cpp` (+ results); v0.24/v0.25 proofs on a computer: `vel_bitexact24.cpp`, `pp_bitexact25.cpp`, `trim_check.cpp`; `README.md` |
| `opt/imp33asm/` | v0.33h: `gen_imp.py` (writes `illusions_imp_bfin.h` beside the `illusions_tables.h` it reads), `run_fuzz_imp.sh` (the asm against the C in the simulator: random clips, the three paths, every DRIVE, chunks and strides), `mutants_imp.sh` (5 planted faults, each found), `README.md` (the cycles) |
| `opt/keys42/` | v0.42-v0.43: the input function's asm against its C in the simulator (`run_keys42.sh`) |
| `opt/rec42/` | v0.42: the listening stage's asm against its C in the simulator (`run_rec42.sh`: differences, cycles a block, registers kept) |
| `opt/empty48/` | v0.49: the empty instrument's pages in the simulator and `test_held` with the address checker (`run_empty48.sh <a folder with pack/'s files>`): v0.48 froze there |
| `opt/check49/`, `opt/check50/`, `opt/check51/` | v0.50 to v0.52: the same sound and the same pictures as v0.49, in the simulator: random lives of six voices (`walk50.cpp`, `walk51.cpp`: every sample and voice state), page scenes and page walks with the unit's popups, planted faults, and the cycles. The scripts are the author's as they are: they expect two versions' sources side by side in folders of his machine (`~/a49`, `~/a50`, `~/a51`) |
| `opt/check53/` | v0.53: the same sound as v0.52, on the packs' own compiled objects (`walk53.cpp`, `one.sh`; the author's paths, as above) |
| `opt/check54/` | v0.54: the guard's look at the OS by checksums, the pack's own compiled code in the simulator (`test_sum54.cpp`; `sums.py` takes the checksums from your own firmware file) |
| `opt/import33/` | `comp33.json` (the sampling path's calibration, read by `gen_tables.py`), `bench_import.cpp` (a drop's cycles in the simulator), `cmp33g_results.txt` (the pack's import against Illusions' float model), `README.md`. The calibration and comparison tools themselves need the Illusions plugin's source and are not here. |
| `presets/` | `gen_presets.py` (the bundled sounds from sounds saved on the unit + their layer files; `--set` a folder of sounds, layers and its registry of codes), `make_factory_presets.py` and `factory/` (v0.39: the twelve sounds of this version, `factory/sounds/*.json`, their samples `factory/layers/*.wav` (v0.40: WAV, read by `layerfile.py`) and the registry of codes; the script also takes the author's sounds out of the .aif files the unit saved, which are not here; to rebuild the pack's presets from this folder: `python3 gen_presets.py --set factory --pack ../pack`), `make_test_presets.py` and `test/` (the earlier test sounds, used up to v0.37), `README.md` |
| `opt/` | `build_bfin_toolchain.sh` (the compiler, binutils and simulator from open-xy's Blackfin sources and patches), `start.s` (the simulator's start) |
| `graphics/` | the centre animation: `mock_b5_line.py` (the line art: Nakagin-like capsule tower, Kyoto-ICC-like halls, six people), `make_mock.py` / `make_mock7.py` (the v0.29 drawing in parts, "roles", and its layout), `make_mock8.py` (v0.32: the same scene lower, with a sun; it wrote `mock_b8_low.py`, here as written), `gen_low_data.py` with `base_font_5x7.json` (writes `illusions_fs.h`: `python3 gen_low_data.py out.h`, the same data byte for byte after the first line; needs numpy and cairocffi), `gen_val_data.py` (v0.29's) |
| `pictures/` | v0.49's pages (v0.54's are the same) as the base's paint code draws them on a computer (2x): `pages.png` (a sheet of the menus), `page_main.png`, `page_main_shift.png`, `page_empty.png` (no sample yet: the title), `page_sampling.png` (DROP), `page_sampling_ext.png` (EXT with its meter), `page_sampling_recording.png` (recording, with the clock), `page_edit.png`, `page_sound.png`, `page_keymap.png`, `page_vel.png`, `page_vel_shift.png`; `centre_values.gif` (the centre's values one after another) |

The paths inside `pack/README.md` and the `opt/` scripts are those of the project it comes from: there `pack/illusions/` is this
`pack/`. Before running the scripts in `opt/`, make that path once, from this folder: `ln -s . pack/illusions`.
The simulator scripts expect the toolchain where `opt/build_bfin_toolchain.sh` puts it (set `BFIN`, or edit their first lines).

## Build

Put `pack/`'s files in an open-field checkout as `mine/illusions/`, then, in that checkout (with its toolchain set up):

```
python3 -I tools/pack_build.py build3 --recipe mine/illusions/recipe.json --profile profiles/op1f-1.7.3.json --out illusions.pack
python3 -I tools/pack_build.py check --pack illusions.pack
```

The pack code divides only through its own shift-and-subtract helper (the Blackfin has no divide and no pack is offered
libgcc): `check`'s `wants:` names only `op1f_...` symbols.

## Test on a computer

From `pack/`:

```
c++ -std=gnu++11 -O1 -DOP1F_HOST -I. -I<open-field>/module -include glue_prelude.h glue_test.cpp -o glue_test && ./glue_test
c++ -std=gnu++11 -O2 -DOP1F_HOST -I<open-field>/module -I. -include glue_prelude.h -c test_held.cpp -o test_held.o
c++ -std=gnu++11 -O2 -DOP1F_HOST -I. -I<open-field>/module -include glue_prelude.h -c <open-field>/module/build_r6b_paint.cpp -o paint.o
c++ test_held.o paint.o -o test_held && ./test_held
c++ -std=gnu++11 -O1 -DOP1F_HOST -I. -I<open-field>/module -include glue_prelude.h files_test.cpp -o files_test && ./files_test
c++ -std=gnu++11 -O1 -DOP1F_HOST -I. -I<open-field>/module -include glue_prelude.h -c test_rec.cpp -o test_rec.o && c++ test_rec.o paint.o -o test_rec && ./test_rec
c++ -std=gnu++11 -O1 -w -DOP1F_HOST -I. -I<open-field>/module -include glue_prelude.h test_guard.cpp -o test_guard && ./test_guard | grep -v '^  log'
```

v0.54 beta: glue_test all pass, files_test's 42 (both also with `-fsanitize=address,undefined`), test_rec's 54, test_guard's 15 (about a minute), and the held page differs from
the page drawn whole in 0 pixels over 4,499 frames. The asm proofs: `opt/imp33asm/run_fuzz_imp.sh` (600 cases, 0 differ), `opt/keys42/run_keys42.sh`
(0 differ, registers kept), `opt/rec42/run_rec42.sh` (0 differ, 962 cycles at most a recording block, registers kept), `opt/empty48/run_empty48.sh` (both parts OK). `glue_test` writes its page pictures (`page_*.ppm`) where it runs.

The generated files come back the same byte for byte: `python3 gen_tables.py` (in `pack/`, needs numpy and scipy),
`python3 gen_low_data.py out.h` (in `graphics/`, needs numpy and cairocffi; the data the same, its first comment line differs),
`python3 gen_filt50.py ../../pack/illusions_tables.h out.s tab.h bfin.h` (in `opt/asm/`), `python3 gen_imp.py <a folder holding illusions_tables.h>/illusions_imp_bfin.h` (in `opt/imp33asm/`), `python3 gen_presets.py --set factory --pack ../pack` (in `presets/`: `illusions_presets.h`, the `preset_*.json` and `recipe.json`'s sound list; only the header's first comment line differs, it names the set's path).

## Credits

The Ensoniq Mirage (1984): its DOC (ES5503), voice line, CEM3328 filter and sampling path, as modelled in Krikor's
Illusions plugin; its stereo circuit after "Stereo Mirage - The Sequel" (1987). The page's font: the base's 5 x 7
font. Built with open-field's card levels and toolchain.

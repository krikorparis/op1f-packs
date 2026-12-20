# illusions: source

The source of `illusions.pack` (the synth engine `illusions`), v0.29 beta (card version 29), by krikorparis.

An Ensoniq Mirage voice for the OP-1 field, from the Illusions plugin: two layers of 8-bit samples taken through the
Mirage's sampling path, played by its DOC (ES5503) and voice line, then the CEM3328 filter with resonance. Built with
open-field (card level 10; base 65's more values, sample drops, `op1f_read_part`). It changes no place of the firmware.

| Folder | What |
|---|---|
| `pack/` | the pack: `illusions.cpp` (card, controls, drops, layer files, page), `illusions_dsp.h` (the sound, fixed point; its C is the reference and what the computer tests run), `illusions_filt_bfin.h` (the render's loops in Blackfin assembly, made by `opt/asm/gen_filt.py`), `illusions_tables.h` (made by `gen_tables.py`), `illusions_fs.h` (the page's centre animation, made by `graphics/gen_val_data.py`), `illusions_card.s` (made from `recipe.json` by open-field's `tools/pack_build.py card`), `empty.json` and `preset_*.json` (the bundled sounds), `illusions_presets.h` (the presets' values and samples, made by `presets/gen_presets.py`), `glue_test.cpp` (the card and page on a computer), `test_held.cpp` (the held page against the page drawn whole, with the base's paint code), `README.md` (the pack in detail, version by version) |
| `opt/asm/` | `gen_filt.py` (writes `pack/illusions_filt_bfin.h`: `python3 gen_filt.py out.s ../../pack/illusions_filt_bfin.h`) and its proofs against the C in the GNU Blackfin simulator: `run_fuzz8.sh`, `run_fuzz18.sh`, `run_mod_render.sh`, `run_be13.sh`, `run_xf_render.sh`; cycles: `run_micro18.sh`, `bench18.cpp`, `bench24.cpp`, `bench25.cpp` (+ results); v0.24/v0.25 proofs on a computer: `vel_bitexact24.cpp`, `pp_bitexact25.cpp`, `trim_check.cpp`; `README.md` |
| `presets/` | `gen_presets.py` (the bundled presets from sounds saved on the unit + their layer files), `make_test_presets.py`, `test/` (the test presets' sounds, layers and registry of codes) |
| `opt/` | `build_bfin_toolchain.sh` (the compiler, binutils and simulator from open-xy's Blackfin sources and patches), `start.s` (the simulator's start) |
| `graphics/` | the centre animation: `mock_b5_line.py` (the line art: Nakagin-like capsule tower, Kyoto-ICC-like halls, six people), `make_mock.py` (writes `mock_b6_vals.py`: the same drawing in parts, "roles", plus the value details), `make_mock7.py` (writes `mock_b7_vals.py`: the v0.29 layout), `gen_val_data.py` with `base_font_5x7.json` (writes `illusions_fs.h`). Needs Python 3 with numpy and cairocffi; run here: `python3 make_mock.py && python3 make_mock7.py && python3 gen_val_data.py illusions_fs.h` (the same data byte for byte after the first line) |
| `pictures/` | the v0.29 page as the base's paint code draws it on a computer (test_held, 2x): `page_main.png`, `page_one_layer.png`, `page_keys.png`; `page_values_high.png` (every value high) and `centre_values.gif` (the values moving one after another, a caption under the page) |

The paths inside `pack/README.md` and `opt/asm/` are those of the project it comes from: there `pack/illusions/` is this
`pack/`. Before running the scripts in `opt/asm/`, make that path once, from this folder: `ln -s . pack/illusions`
(checked: `run_fuzz8.sh` and `run_fuzz18.sh` pass this way). `run_be8.sh` compares with v0.7's C, which is not here.
The simulator scripts expect the toolchain where `opt/build_bfin_toolchain.sh` puts it, `/home/claude/bfin` (set `BFIN`).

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
```

v0.19 beta: 114 checks pass (also with `-fsanitize=signed-integer-overflow`), and the held page differs from the page
drawn whole in 0 pixels over 1,136 frames. `glue_test` writes its page pictures (`page_*.ppm`) where it runs.

The generated files come back the same byte for byte: `python3 gen_tables.py` (in `pack/`), `MOCK=mock_b5_line python3
gen_line_data.py ink out.h` (in `graphics/`, needs numpy and cairocffi; the data the same, its first comment line differs), `python3 gen_filt.py out.s out.h` (in `opt/asm/`).

## Credits

The Ensoniq Mirage (1984): its DOC (ES5503), voice line, CEM3328 filter and sampling path, as modelled in Krikor's
Illusions plugin; its stereo circuit after "Stereo Mirage - The Sequel" (1987). The page's font: the base's 5 x 7
font. Built with open-field's card levels and toolchain.

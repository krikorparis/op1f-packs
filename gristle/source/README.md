# gristle: source

The source of `gristle.pack` (the effect `gristleizer`), v0.1.5 beta (card version 6), by krikorparis.

An emulation of the Gristleizer (Pedal Parts' PCB of 2016, after R. Gwinn's "Guitar Effects Pedal", Practical
Electronics, July 1975) for the OP-1 field, built with open-field (card level 10, base 65's more values). It changes no
place of the firmware.

| Folder | What |
|---|---|
| `pack/` | the pack: `gristle.cpp` (card, controls, page), `gristle_dsp.h` (the sound, fixed point; its C is the reference), `gristle_bfin.h` (v0.1.5: the frames in Blackfin assembly, made by `opt/asm/gen_bfin.py`), `gristle_tables.h` (made by `ref/gen_tables.c`), `gristle_page.h` (made by `gen_page.py` from `flag_source.png` and Roboto), `gristle_card.s` (made from `recipe.json` by open-field's `tools/pack_build.py card`), `glue_test.cpp` (the card and page on a computer), `README.md` (the pack in detail) |
| `ref/` | the floating-point reference model of the circuit (`gz_ref.c`), the table generator (`gen_tables.c`), Q2's fold solver (`gen_q2_table.py`, `q2.py` -> `gz_q2_table.h`), test signals, `render.c` |
| `test/` | `test_dsp.cpp` (the pack against the reference), `test_clock.cpp` (tempo lock, fixed SHAPE, BIAS clean), `shape_even.cpp`, `render_fixed.cpp` (demos), `level_sweep.cpp` |
| `opt/asm/` | v0.1.5: `gen_bfin.py` (writes `pack/gristle_bfin.h`: `python3 gen_bfin.py out.s ../../pack/gristle_bfin.h`), its proofs against the C in the GNU Blackfin simulator (`bitexact.cpp`, `fuzz.cpp`, `run_be.sh`, `run_fuzz.sh`, `check_loops.py`; the simulator from open-xy's Blackfin sources), `README.md` |
| `pictures/` | the page as the computer renders it |

The paths in `pack/README.md` are those of the project it comes from (`../../test` there is `../test` here).

## Build

Put `pack/`'s files in an open-field checkout as `mine/gristle/`, then, in that checkout (with its toolchain set up):

```
python3 -I tools/pack_build.py build3 --recipe mine/gristle/recipe.json --profile profiles/op1f-1.7.3.json --out gristle.pack
python3 -I tools/pack_build.py check --pack gristle.pack
```

The pack code divides only by powers of two (the Blackfin has no divide and no pack is offered libgcc): `check`'s
`wants:` must name no `___...`, `_mem...` or `_str...`.

## Test on a computer

From this folder:

```
c++ -O2 -Ipack -Iref test/test_dsp.cpp -x c ref/gz_ref.c -o test_dsp -lm && ./test_dsp
c++ -O2 -Ipack test/test_clock.cpp -o test_clock && ./test_clock
cd pack && c++ -std=gnu++11 -O1 -DOP1F_HOST -I<open-field>/module -include glue_prelude.h glue_test.cpp -o glue_test && ./glue_test
```

v0.1.5 beta: 80, 17 and 108 checks pass (the computer runs the C; the unit the assembly, proved the same). `cc -O2 ref/gen_tables.c -o gen_tables -lm && ./gen_tables t.h` makes
`gristle_tables.h` again from the reference model (about 20 s).

## Credits

The circuit: R. Gwinn, "Guitar Effects Pedal", Practical Electronics, July 1975; the Pedal Parts Gristleizer PCB and
its build document (2016); the 2N3819 after Vishay's SPICE model. The numerals and labels: Roboto (SIL Open Font
License). Built with open-field's card levels and toolchain.

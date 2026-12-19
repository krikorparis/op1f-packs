# korggu: source

The source of `korggu.pack` (Korggu v0.2 BETA, by Krikor), built with
[open-field](https://github.com/LaP0573/open-field) for OS 1.7.3.

- `pack/`: the pack: put its files in open-field's `mine/korggu/` and build with
  `python3 -I tools/pack_build.py build3 --recipe mine/korggu/recipe.json --profile profiles/op1f-1.7.3.json --out korggu.pack`.
  `pack/README.md` tells what each file is, how the tuner hears, what it costs and how to run the tests.
- `pack/bfin_opt/`: the proof, in the GNU Blackfin simulator, that the assembly (`korggu_bfin.s`) gives the same
  answers as its C reference, and the cycle counts.
- `pack/test_pitch.cpp`, `pack/glue_test.cpp`, `pack/render_preview.cpp`: the tests and the page's preview on a
  computer.

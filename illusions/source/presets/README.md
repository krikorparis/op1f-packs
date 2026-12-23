# illusions factory presets (v0.20, option A; the set of v0.39)

## The factory set of v0.39 (Krikor, 2026-12-23)
presets/factory/ is filled by make_factory_presets.py, then gen_presets.py writes it into the pack:
  python3 presets/make_factory_presets.py presets/factory ../../PRESETS/ILL presets/test pack/illusions/recipe.json pack/illusions/init.json
  python3 presets/gen_presets.py --set presets/factory --pack pack/illusions
- Krikor's sounds: each .aif in PRESETS/ILL (the JSON of its APPL "op-1" chunk, unchanged) and the .ilm files they name.
- fmizer / ringo / siner: the test set's fm keys / ring bell / sine renamed (same values and layers).
- subzero, sparks, xcross: made by the script (layers f201-f204). factory/audition/*.wav: each new preset's engine output
  (no OP-1 envelope or effect), three notes, 88.2 kHz.
Codes 32001-32012 and layer ids 0xffc1-0xffd0 are in factory/registry.json (kept for good).


How a factory preset works: see ../pack/illusions/README.md (v0.20) and ../PROGRESS.md (2026-12-18: v0.20).

## Krikor's six sounds: what to send
1. On the unit, make each sound with illusions and save it (it lands in user/audio/preset_synth/..., e.g. snapshot/).
   Name it as it should appear in the Illusions folder: 1-23 characters of a-z 0-9 space - _ (not "empty").
2. In disk mode copy:
   - the 6 saved sound files (.json) -> presets/factory/sounds/
   - the layer files they use, from user/pf/illusions/ (xxxx.ilm, xxxx = the sound's "file 1" / "file 2" value in hex;
     if unsure, copy the whole folder: only the ones named are used) -> presets/factory/layers/
3. Then (Claude, or by hand from Illusions_OP1/):
   python3 presets/gen_presets.py --set presets/factory --pack pack/illusions
   then rewrite the card (pack_build.py card, from open-field-main) and build with "Build illusions pack.command".
   gen_presets.py prints each preset and the bytes its layers add to the pack.

## Trimming (2026-12-19, Krikor)
gen_presets.py cuts each layer before it goes into the pack, and prints what it saved for each layer:
- exact (always): after END, keeping a BWD loop's crossfade past the loop end and the layer's loudest frame: the sound is
  the same to the sample. So setting END on a sound before saving it makes its preset smaller.
- the silent tail (unless --keep-tails): with END left at the end and PLAY MODE fwd (v0.39: or fwdbwd with the loop on), the silence after the last frame
  more than 1 code from 128 goes (64 frames kept). Not for bwd / fwdbwd.
- A sound saved later from a factory preset cannot move END past the trimmed length (the frames are not in the pack).

## Limits
- A bundled sound may hold only the unit's own members: a sound whose own LFO moves a more value (the LFO page's
  choice) loses that choice; a pack effect cannot be kept. gen_presets.py warns.
- Codes and layer ids in registry.json are kept for good: a factory sound the unit holds is never written again, so a
  code must always mean the same preset. Do not edit registry.json by hand.
- The base writes the sounds once a pack version, only those missing, and all or none (20 free user slots needed).
  Test sounds written by v0.20 (t ...) stay in the folder after later versions: their codes then mean nothing (they load
  as empty sounds); delete them in disk mode (user/synth_presets/illusions/).
- Each preset's layers are in the pack: about 1 byte a sample, ~29 KB a second at 34 us, in RAM while the pack is loaded.

## The test set (presets/test/, back in v0.34, Krikor 2026-12-23)
make_test_presets.py writes its sounds and layers (python3 presets/make_test_presets.py presets/test <pack>/recipe.json
<pack>/init.json), then gen_presets.py --set presets/test --pack <pack>. Sounds: sine, fade pad, ring pan, saw loop (codes
32704-32707) and the wavetable examples wt ring bell, wt fm keys, wt am hollow, wt sync lead (32708-32711). While the factory
set is empty, the pack's presets come from this set; gen_presets.py takes one set a run.

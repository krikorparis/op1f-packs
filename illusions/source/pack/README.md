# illusions v0.56: an Ensoniq Mirage voice as an OP-1 Field synth engine

From the Illusions plugin. Open-field level 9/10 engine, base 65 or later (more values, sample drops, `op1f_read_part`).

## v0.56 (Krikor, 2026-12-27: "take the next"): the voices turn note by note: each new note takes the next of the 8 (cutoff, resonance, gain, start of oscillator 2), skipping those still sounding; before, single notes all sounded the same. WIDTH: a chord let go no longer keeps its places.
- A note's character is the place WIDTH gives it. A voice the OP-1 has let go holds no place. Same cost. Recipe version 56. v0.55: archive/v0.55_2026-12-27/. Bench: OP1_FIELD/docs/voices_bench_2026-12-27/. On the unit 2026-12-27 (Krikor's log and recording): no error in the log; 13 single notes recorded, their levels follow the 8 in turn.

## v0.55 (2026-12-27, Krikor: "modify all three versions to a new build", the plugin being "the right way"): the voices are no longer copies of each other.
- each voice has its own filter cutoff, resonance and gain (after the filter), and its own series of oscillator 2 starts, as the voices of Krikor's Illusions plugin (values of its unit 30302, Claude's choice: Krikor's own serial could not be read). OSC2 DETUNE itself is unchanged. New file illusions_voices.h, made by Illusions_OP1/opt/voices55/gen_voices.py. Every preset sounds slightly different from voice to voice. With IL_SAME_VOICES the code gives the build before, bit for bit. Cost: about 1,240 to 1,270 cycles a voice in the simulator (7 to 8 %), under 100 with WIDTH on. NOT tested on the unit.
- Recipe version 55. v0.54: archive/v0.54_2026-12-27/.

## v0.54 (2026-12-27, Krikor: "fix it an do version v0.54"): no firmware bytes in the pack. The guard, the sound and the pages are v0.53's.
- Before it calls three routines of the firmware, the guard looks whether they are those of OS 1.7.3. v0.53 compared their first 16 bytes with a copy (48 firmware bytes in the pack, refused by open-field's leak check).
  It compares a checksum of them now (gd_code_ok in `il2_guard.h`). On another OS: off, and it says so in the log, as before.
- Checks: opt/check54/, and v0.53's again. Recipe version 54. v0.53: archive/v0.53_2026-12-27/. NOT tested on the unit.

## v0.53 (2026-12-27, Krikor: "add the guard that protects saved presets from being overwritten"): the guard. Same sound, same pages.
- The unit names a saved preset DATE#NN, the first number without a marker file (.raw); the disk mode removes the markers of the pack engines' presets, so a later save of the same day
  took the same name and wrote over the first preset. The guard notes the name of each preset saved with illusions, and after the disk mode and at the start puts the missing marker back.
- `il2_guard.h` = Illusions2 v0.4's file (it works on Krikor's unit) with this pack's name in its texts. Hooks in illusions.cpp: files_told (a save), files_frame (after the folders' scan; a name a frame).
- One new file on the unit: illusionstemp/guard_names.txt, the names noted for the day of the last save. Presets saved before v0.53, or with other engines, are not covered.
- Checks: test_guard.cpp, opt/checks42.sh, opt/check53/. Recipe version 53. v0.52: archive/v0.52_2026-12-26/. NOT tested on the unit.

## v0.52 (2026-12-26, Krikor: "ok build version v0.52, stop trying to use the same ref for builds"): v0.51's code, under a number of its own.
- v0.51's number had been given to two builds (the test one and the diagnostic one). From now on every build gets a new number, diagnostics included.
- The log lines about the layer files still said "v0.41": they now say this build's number (IL_BUILD in illusions.cpp). The build script stops if it is not the recipe's version.
- Against v0.51: 61 bytes differ (the number, the checksum, the log's line numbers, those two lines). Recipe version 52. Pack 772,796 B, sha256 4c01817e.... Not tested on the
  unit; its code ran there inside the diagnostic (docs/OPTIMIZE_v051_2026-12-26.md, 5). v0.50: archive/v0.50_2026-12-26/.

## v0.51, a test build (2026-12-26, Krikor: "only changes that don't affect the sound", points 2, 3 and 4 of Claude's list): less CPU, the same sound.
- The block's set-up: a sound's two layers (spans, PLAY MODE, crossfades) and a voice's steps, levels and filter coefficients are kept, and worked out again only when a
  value they come from is another one (layers_of, LayPrep, IlPre). A voice: 550 to 1,650 cycles less (simulator).
- Rest: with RESO 34 to 40, at a few FREQ and notes, a sound without a loop never went to rest after its end: a murmur of -77 dB or less. It rests now once 0.5 s in a row stayed
  under -76 dB of full scale, counted after OUTPUT. A few other FREQ + note combinations whistle loud (about -17 to -24 dB): that is heard, so it is NOT touched.
- The page under a popup of the unit: put back from a kept copy (215,040 bytes more of the pack's memory: 6,670,336) and only what moved painted; it was painted whole each frame.
Checks: opt/check51/. Recipe version 51. Pack 772,796 B, sha256 8f2d5ddf.... NOT tested on the unit. v0.50: pack/ and archive/v0.50_2026-12-26/.

## v0.50 (2026-12-26, Krikor: "just do it all", after docs/ASM_CHECK_v049_2026-12-26.md): less CPU, the same sound and the same picture.
By hand in Blackfin assembly now (illusions_filt_bfin.h, written by opt/asm/gen_filt50.py + gen_line50.py): the voice line in passes (one oscillator, then the
other, then the levels and the node: il_osc_m, il_node_m, il_lvl_m, il_nodeb_m, il_ring_m, il_am_m, il_fm_m, in place of il_line_m / _x / _b / _bf / _mod), a Drop's
and a recording's fade (il_fade_m, IllusionsDrums'), WIDTH, OUTPUT, the division, a layer's peak and the wave's columns (il_minmax_m), the panes' fills and
columns. The filter: bigger tables (illusions_filt_tab.h, new file), fewer waits. The note's search only when the pitch moves.
A voice (simulator, v0.49 -> v0.50): two layers 19,293 -> 16,713; fwdbwd + crossfade 27,380 -> 21,677; everything on 36,878 -> 26,282; the fade block 60,159 -> 19,376
(six voices with everything on 467,332 -> 177,201). A 12 s layer put in place 6.2M -> 0.5M; a Drop's last frame 6.6M -> 4.2M; EDIT turning 1.37M -> 1.12M.
Checks: opt/check50/ (random lives of six voices, every sample and voice state = v0.49), all the older ones passed. Recipe version 50. Pack 768,460 B,
sha256 2d5a1052.... NOT tested on the unit. v0.49: archive/v0.49_2026-12-26/.

## v0.49 (2026-12-26, Krikor's report on v0.48: "many problems due to graphic redrawing", "controls are broken"): the page no longer freezes on
an empty instrument. Cause (Claude's mistake in v0.48's title, copied from the drums): the letters' last row was one past the title's box, written past
pane_buf over pg_quiet, so nothing on the page counted as changed. Fix: TL_Y 16 -> 17, and a static_assert keeps the letters in their box (as in
the drums). Same picture, plus the letters' last row. Checks: v0.48's, all passed; new: opt/empty48/ (simulator + address checker: v0.48 fails,
v0.49 OK) and opt/walk49/ (random clicks and turns in the simulator, 0 / 1 / 2 layers with a sample: 1,920 steps the same as v0.47). CPU as v0.48.
Recipe version 49. Pack 769,412 B, sha256 c0c164b3.... Not tested on the unit. v0.48 (do not use): archive/v0.48_2026-12-26/.

## v0.48 (2026-12-26, Krikor): the centre's glow out (its CPU), every colour of v0.47 kept; the title ILLUSIONS on the empty instrument:
while neither layer has a sample a beam draws it on the wave box in ~1.5 s, then a letter dims or goes off now and then; gone when a
Drop or a recording is in (from IllusionsDrums v0.14: docs/HANDOFF_2026-12-26_no_glow_title.md). Page only: no sound change.
test_held: the empty instrument added (title on every page, popup, status line, recording, Drop, the 12 presets loading): 0 px (4,499
frames). Glue all passed (+ sanitizers), files 42/42 (+ sanitizers), dsp ok, test_rec 54/54, keys42 0 differences, rec42 0 differences
(962 / 38 cycles). CPU (simulator, opt/bench48/): whole centre 278,640 cycles = v0.46 (v0.47 1,786,128); sounding 44,820 avg; title drawn
78,459 avg, flickering 11,743 avg. Recipe version 48. Pack 769,412 B, sha256 a9b7d6bf.... Not tested on the unit. v0.47:
archive/v0.47_2026-12-26/.

## v0.47 (2026-12-26, Krikor): the centre in Vectrex style, one colour (green phosphor), same drawing and size; the sampling meter in
the Mirage display's colours (LED yellow on display green, red past 0 dB); the wave and the fades in the scene's greens. Page only: no
sound change. A black pixel of the centre glows from its 8 neighbours (fs_glow). Checks: glue all passed (+ sanitizers), files 42/42
(+ sanitizers), test_held 0 px (1,469 frames), dsp ok, test_rec 54/54, keys42 0 differences, rec42 0 differences (962 / 38 cycles).
CPU of the page (simulator, opt/bench47/): the whole centre alone 0.28M -> 1.79M cycles; sounding 44k -> 221k avg, 150k -> 784k most.
Recipe version 47. Pack 758,292 B, sha256 3787f5b3.... Not tested on the unit. v0.46: archive/v0.46_2026-12-25/.

## v0.46 (2026-12-25, Krikor): on EDIT, holding shift zooms at once on the point of the knob last touched (START, END, LOOP START,
LOOP END), without turning it again. The input function (il_input_c and its assembly in illusions_keys.h) sets zoom_knob on
every turn off MAIN, with or without shift (before: only with shift); a page change still clears it; the zoom is drawn only on
EDIT with shift held. glue_test: 3 new checks. Checks: glue all passed (+ sanitizers), files 42/42, test_held 0 px (1,469 frames),
dsp ok, test_rec 54/54, keys42 0 differences, rec42 unchanged. Recipe version 46. v0.45: archive/v0.45_2026-12-25/.

## v0.45 (2026-12-25, Krikor): each recording's "ended" log line gives its level: the largest |sample| of 32767 and in dB
(0 full scale, -60 silence or under), to see which recordings got sound with the input mute button on. test_rec 54/54, other
checks as v0.44. Pack 757524 B, version 45, sha256 c5cb46a2.... Not tested on the unit. v0.44: archive/v0.44_2026-12-25/.

## v0.44 (2026-12-25, Krikor): on SAMPLING with EXT or MASTER (and during a Drop's import there) the clock and its time
take VEL L D M's place, the time in VEL L D M's 6x9 face (the face gets 0, 3-9, '.', '%'; seconds shown "0.6S"); the meter
alone in the middle. Checks: glue, files 42, test_held 0 px, dsp, test_rec 53/53, keys42 / rec42 0 differences. Pack 756,888 B,
version 44, sha256 33145d77.... Pictures ../../graphics/v044/. Not tested on the unit. v0.43: archive/v0.43_2026-12-25/.

## v0.43 (2026-12-25, Krikor, PLAN_v042 round 6 and his message of 2026-12-25)
- Only the 24 note keys start a recording (v0.42 took every key 13..53 but shift: Claude's error); other keys go to the unit.
- SAMPLING's strip: the source in VEL L D M's 6x9 face, uppercase, at the left (red while recording), no box; the face
  gets X T I C N A U S B; the meter centred on the screen (x 150..330), the clock after it.
- Checks: glue, files 42, test_held 0 px (1,469 frames), dsp, test_rec 53/53 (new: no other key records, each note key does),
  keys42 0 differences in the simulator, rec42 unchanged. Pack 756,824 B, version 43, sha256 663ee5ff...8fe5. Pictures
  ../../graphics/v043/. Not tested on the unit. v0.42: archive/v0.42_2026-12-24/.

## v0.42 (2026-12-24): sampling from DROP / EXT / MASTER while a key is held (Krikor, docs/PLAN_v042_sampling_input.md rounds 2-5)
Krikor's decisions (his words are quoted in the plan): SAMPLING's grey click turns the source DROP -> EXT -> MASTER, DROP the
start, back to DROP when SAMPLING is left; EXT = whatever the unit's input menu picks, the page shows it; MASTER = what is
heard, after the master effect; recording only on SAMPLING with EXT or MASTER, as long as the key is held, stopped by its
release (as the OP-1's sampler); imported while recording (buffer B); then the layer is as after a Drop (STEREO CUT, path,
DRIVE, SAMPLE RATE; C4 plays it at its own pitch, no root); a meter M1, approximate, mainly to see digital clipping; a little
clock while sampling, also during a Drop's import.
How it is built (Claude's proposals and choices, not Krikor's decisions):
- A listening stage at master_out (recipe ask 5, 2000 cycles declared; measured in the GNU Blackfin simulator: 962 cycles
  at most a recording block, 38 idle). DROP: returns at once. EXT / MASTER: each block's peak for the meter; recording: the
  block folded by STEREO CUT ((L + R) / 2, L, R, 16 bits) into a ring of 16,384 samples (32 KB, added to the memory ask:
  6,455,296 B). MASTER: the stage's block. EXT: OS 1.7.3's input block at 0x119025a0 (kind at 0x11902e48), from the pack
  loopback as korggu.cpp / ringmod.cpp read it (not a document); read through a word (rec_in) so the simulator can point it.
  All kinds are read (Krikor: "anything"); Korggu / The Ring take only mic and line, The Ring's EXT stopped with the radio
  (MF102 PROGRESS 440, cause not found): radio / USB / resampling not tested.
- The stage by hand in Blackfin assembly (illusions_rec_bfin.h; proof opt/rec42: 6,000 trials 0 differences, registers kept,
  5 planted faults all seen); il_listen_c is its C.
- Keys 13..53 but shift (38): on SAMPLING with EXT / MASTER, a down starts the recording into the drop layer and is taken
  (it plays no note); other keys while recording are taken and ignored; only the ups of downs taken are taken (rec_taken),
  also with the page gone. The held key's up stops it. The input function's assembly (illusions_keys.h) changed with its C;
  proof opt/keys42 (172,064 trials 0 differences, registers kept, 4 planted faults seen). opt/keys33 no longer builds (since
  v0.40: op1f_read / op1f_list / op1f_remove not stubbed; found now).
- Refused: a Drop while recording (taken, nothing asked); a recording while a Drop is asked or imported (the key plays as
  usual); the grey click does not turn the source while recording.
- The slot's voices fade while recording, as during a Drop (quiet): with MASTER, the recording does not hold this slot's
  own illusions sound.
- The frame imports the ring as it fills (FEED_FRAME 2048 at most a frame; ~735 a frame at 60 frames a second): the same
  chain as a Drop's (il_imp_feed, then il_imp_finish), then finish_import (a temporary WAV file, the sound told). The ring
  full (the frame fell behind): the recording stops there, the part taken is kept, logged. The layer's region full (400,128
  codes: 12.0 s at the fastest SAMPLE RATE, 39.6 s at the slowest): stops there, the key still held. A key tapped with no
  block recorded: nothing kept, the sound's layer reloads. Each recording logs its length, codes and the ring's fullest.
- The page (Claude's layout): on SAMPLING with EXT / MASTER, and during a Drop's or a recording's import there, the strip under
  the waves shows the source ("drop", "ext mic/line/radio/usb/resamp", "master"; on red while recording), the meter (-36..+9
  dB, 4 px a dB: the peak in dB of full scale + DRIVE, red past 0 = LINE 0's analog clip point, a white tick there; the same
  scale for MIC / COMP / LINE) and a clock (its hand turns once a second with the seconds held, or shows a Drop's import with
  the percent). The status line says "recording". Help lines: "sampling from drop  grey: source ...", "hold a key to record
  grey: source ...". Pictures: ../../graphics/v042/.
- Recipe version 42 (about: a v0.42 sentence); card rewritten (5 asks, the stage, memory 6,455,296). Render and the sound of
  existing sounds unchanged. Build command: illusions_rec_bfin.h added to its file list.
Checks (VM ~/of40: open-field-main 0.58 + BLACKFIN/tc; crush ok; v0.41 rebuilt byte for byte first, 7aebe8b0...): glue ok +
sanitizers; files_test 42/42 (+ sanitizers); test_held 0 px (1,469 frames, v0.42 states added: sources, meter, recording,
a Drop's clock); dsp_test_v4 ok; test_rec 51/51 (+ sanitizers): EXT mono and MASTER stereo (L + R, L, R) give the same
codes as the same audio dropped, keys, source click, back to DROP, Drop refused, ring full, region full, tap, no recording
during a Drop's import, the meter; keys42, rec42 in the simulator; Blackfin -Wall -Werror clean; same wants as v0.41.
Pack 756,784 B (+9,968), version 42, sha256 339e022340a64223f1032233a7a1b37bb20c802fd3714649df33773422e6fa33. Not tested on the
unit. The frame's import cost while recording is worked out from v0.33h's measure (3.1-3.56 M simulator cycles per 2048
samples: ~1.1-1.3 M a frame), not measured again.

## v0.41 (2026-12-24): two layer folders, a count note, numbers never given twice (Krikor, PLAN_v040 round 12)
- Folders (Krikor): 3 in the card, all shown: 0 illusions, 1 illusions_2, 2 illusionstemp (v0.40's illusions_3..illusions_7
  left out: empty on his unit; their directories stay on the disk, he deletes them). A saved sound's files go into the first
  of illusions / illusions_2 showing fewer than 64 files (counted at the start and after each disk mode: as v0.40), and when
  both show 64 into illusions_2 past 64, with a log line. Loads look in illusionstemp, illusions, illusions_2. Sounds keep
  no folder (file id + kind only), so v0.40's saved sounds (ill_00001..09 in illusions_2) load as before.
- illusions_2/READ_ME_file_count.txt (Krikor's Q3): each layer folder's real count, how many the computer does not show,
  and his steps to see them (back up, remove from the unit, unmount and mount again); Claude added: "leave disk mode and enter
  it again: the unit makes its list of files when disk mode opens" (base.md "Static snapshot") and "a layer file removed from
  the unit is no longer played by the sounds that use it, until it is copied back". Written again at each start, after each
  disk mode and after a save that moves files (one small write, not on the audio thread). It is one of illusions_2's files.
- A file number is never given twice (Krikor's Q4): illusionstemp/temp_list.txt gets a line "last number given: NNNNN",
  read back at the start; the number in memory is never lowered (v0.40 restarted after the highest file on the disk, so the
  numbers of erased temporary files came again). temp_list.txt deleted on the computer: numbering goes on after the highest
  file on the disk. Numbers end at 65471 (the sound's value is 0..65535; 0xffc0 and up are the factory layers').
- Log: a factory layer copied is named "factory layer ffc1 (in the pack)" (v0.40 wrote "ffc1.ilm").
- Recipe version 41 (about: a v0.41 sentence), card rewritten (folder count and entries, version word). Sound, render,
  import and their CPU unchanged.
Checks: VM ~/of40 (open-field 0.58 zip + open-xy + BLACKFIN/tc): crush hash ok, v0.40 rebuilt byte for byte first (358a443b...).
glue 265 ok + address/undefined sanitizers; files_test 42/42 (+ sanitizers; new: both folders full -> illusions_2 past 64 with
its log line, three folders, the highest number erased then a restart: not given again, temp_list.txt gone: after the disk's
highest, the note's counts = the folders' real ones, the note deleted on the computer: written again, the factory log line);
test_held 0 px (1,315 frames); dsp_test_v4 ok; Blackfin -Wall -Werror clean; same wants as v0.40.
Pack 746,816 B (v0.40 742,780: +4,036, the note's text buffer and code; Claude had said "a little smaller": wrong),
sha256 7aebe8b087f345f2817e09d8e0d0a0229db83289d59504dae310e2ad0416adf9, version 41. Not tested on the unit.

## v0.40 (2026-12-24): layer files as WAV, temporary copies, sorted out at each save (Krikor: "build it")

Plan: docs/PLAN_v040_layer_files.md rounds 1-11 (round 11 OK'd by Krikor; ENGINE = like a load). Facts: PROGRESS (ec)-(ed).
Official open-field 0.58 base only; no base.pack / firmware change.

What changed (illusions.cpp, recipe.json, tools):
- Recipe version 40; 8 folders, all shown: illusions (as before), illusions_2..illusions_7, illusionstemp; 2 more values
  "file kind 1/2" (0 old xxxx.ilm, 1 ill_NNNNN.wav), 60 in all; the keeps ask of v0.40a (no value of ours kept: option B).
- A layer's region = its WAV file (HEAD 16 -> 44). Old .ilm read 28 bytes in (codes at HEAD), header rewritten as WAV.
  Codes unchanged: the sound is v0.39's.
- Drop -> illusionstemp/ill_N.wav (N = highest number in any folder + 1, never a name a file has), kind 1, temporary.
- LOADED / ENGINE on a slot -> temporary files no riding slot uses erased (op1f_remove).
- Sound stays (screen != 45, the sound list, and no factory code pending) -> each layer copied from its region as a new
  illusionstemp/ill_N.wav; the slot's file / kind set; no reload.
- SAVED of a slot riding illusions -> its temporary files written into the first of folders 1..7 showing < 64 files
  (illusions_7 past 64 if all full, with a log line), removed from illusionstemp; then unused temporaries erased.
- START / DROPPED / disk mode closed -> folders listed again, unused temporaries erased. Nothing done while disk mode is open.
- illusionstemp/temp_list.txt: each temporary file and the slots using it (written for reading on the computer; the logic
  itself uses the folder's own listing).
- Erase (shift + red twice) also sets the kind to 0; its temporary file goes at the next load / save / start.
- Factory layers: presets/factory/layers/*.wav (old .ilm moved to archive/cleanup_v040_layers/); gen_presets.py reads WAV
  (layerfile.py) and writes WAV bytes into illusions_presets.h; registry ids unchanged; codes identical to v0.39's (checked).

Checks (VM ~/of40: open-field 0.58 zip + open-xy + BLACKFIN/tc; crush hash ok; v0.39 and v0.40a rebuilt byte for byte first)
- glue_test all passed (265 ok) + address/undefined sanitizers; files_test.cpp 28/28 (+ sanitizers): drop -> temp, save ->
  illusions_2 when illusions shows 64, restart reload, preview erases the slot's unsaved drop, nothing copied while the
  list is shown, copies on close (old .ilm -> WAV of its codes; factory -> the pack's WAV to the byte), originals untouched,
  load on slot 1 keeps slot 2's drop, ENGINE erases, save of a non-illusions slot moves nothing, disk mode waits and the
  folders are read again, illusions_2 full -> illusions_3, numbers taken elsewhere skipped, start erases unused.
- test_held 0 px differ (1,315 frames); dsp_test_v4 ok; bfin -Wall -Werror clean; no ___ wants (new: op1f_list, op1f_remove).
- Pack 742,780 B (v0.39 728,064), sha256 358a443b68809128c137b4fe2ed097fb30f43ed1dce562385e6c2978f9906d8b, version 40.
Not done: the unit test; the time of a 200 KB write on the unit (only the base's "frame call ... most" line shows it);
simulator cycles (render code unchanged).

## v0.39 (2026-12-23): a new factory preset set (Krikor). Engine and page = v0.37 (illusions.cpp unchanged)
- The Illusions folder: empty; fmizer, ringo, siner (fm keys, ring bell, sine renamed: the same values and layers, new codes);
  Krikor's darkcrystal, darkwoods, hardsub, kingdom, lifestrings, loadsofun (from his .aif saved on the unit, values unchanged);
  and three new ones: subzero (sub bass, a sine four octaves up ringing it), sparks (fire and thunder by FM, percussive),
  xcross (two 32-cycle wavetables, a cycle = 256 frames = one coarse step of LOOP END, so LOOP END changes the timbre and never
  the pitch; option A: no LFO in the sound, the user can point the LFO at "lend 1"). Out: fade pad, ring pan, saw loop,
  am hollow, sync lead.
- Codes 32001-32012 (factory set, presets/factory/), layer ids 0xffc1-0xffd0. The old test codes (32704-32711) mean nothing now.
- Layers cut of their silent tails (presets/gen_presets.py; v0.39: also fwdbwd with the loop on): 491,000 -> 450,270 frames for
  Krikor's; the same output to the bit (12 presets x 4 pitches x 17 s with release: ../../archive/v0.39_2026-12-23/trim_proof/).
  lifestrings layer 1's 273 silent frames inside its loop kept (cutting them would change the sound).
- Left out of the bundled copies (a factory sound cannot hold them): hardsub's pack effect (korggu, off), the veffgranular_set member.
- Recipe 39 (v0.38's number is taken by the abandoned sound-audio build), card rewritten. 16 layers, 494,204 B in the pack.
Checks: glue 264/264 (+ address and undefined sanitizers), each preset given and sounding. Pack 728,064 B, sha256 f905f274...62a1,
built in the VM against open-field 0.56 (crush hash checked; v0.37 rebuilt byte for byte first).

## v0.37 (2026-12-23): drops never write over an older sound's layer (Krikor's report)
- Krikor: older sounds of his had a layer replaced by the last cut grabbed from the tape. Found in finish_import:
  1. a drop's file took a random 16-bit name (xxxx.ilm) and was written over any file of that name: a layer of an older sound
     with the same id got the new drop. Now each name is looked at first (op1f_read with no room: OP1F_NO_FILE = free; up to 64
     names), the seed also takes the clip's first codes, and if no free name is found nothing is written.
  2. the new id was set on whatever sound was on the slot when the import ended: a sound loaded meanwhile got the drop. Now the
     slot's two layer ids are noted when the import starts; if they differ at its end, the drop is kept as a file only and the
     sound is left alone (its own layers reload).
- The pack now also wants op1f_read (level 3). Recipe 37, card rewritten. Sound and page = v0.36.
Checks: glue 260/260 (+ sanitizers; new: 3 taken names skipped, none written; a sound loaded during the import untouched; both
fail on v0.36's illusions.cpp), test_held 0 px.

## v0.36 (2026-12-23): the wavetable sounds renamed (Krikor)
- "wt ring bell", "wt fm keys", "wt am hollow", "wt sync lead" are now ring bell, fm keys, am hollow, sync lead: the same presets,
  their codes kept (32708-32711), so a copy already on a unit under the old name still loads them. Recipe 36 (so the base writes
  the renamed sounds), card rewritten. Engine and page = v0.35 final.

## v0.35 (2026-12-23): VEL page (Krikor)
- blue SPLIT (click: vel mix off / 1>2 / 2>1, as before), ochre XFADE, grey OSC2 DET (was "detune"), red OSC1 MOD (was "mod amt", on
  shift + grey); with shift:
  blue vel mix's RETURN, ochre the fade's OFFSET from the split (new value 58 "vel offset", -64..+64, one for the three curves),
  grey vel det's RETURN, red vel mod's RETURN. Each page keeps its own return (v0.33: one shared, on red; the render always had three).
- vel mix's blue value reads grey while vel mix is off, even with vel det / vel mod on (kept, PROGRESS cj).
- Sound: only the offset is new (il_vel_t at a note's start); offset 0 = v0.34. Recipe 35 (58 more values), presets regenerated, card rewritten.
Checks: glue 257/257 (+ sanitizers; new: returns, offset, grey mix), test_held 0 px, run_keys33 0 differ (input function unchanged).

## v0.34 (2026-12-23): the test sounds back, four wavetable examples (Krikor)
- Back in the Illusions folder: sine, fade pad, ring pan, saw loop (codes 32704-32707 as before, so the copies already on a unit
  load them again), remade against v0.33's recipe by ../../presets/make_test_presets.py (the same layers, the same values by name).
- New, one for each modulation type, each layer a single cycle of 112 frames (C4 at 34 us) looped alone, oscillator 2 on layer 2
  modulating oscillator 1, LAYER MIX 0: wt ring bell (organ x sine +350 cents, RING 100, decaying), wt fm keys (sine, sine +1200
  cents, FM 30), wt am hollow (saw, sine -1200 cents, AM 100, OUTPUT +6 dB), wt sync lead (saw slave, sine master, SYNC 55, RESO 20).
  Codes 32708-32711.
- illusions_presets.h from presets/test (8 presets, 8 layers, 34,096 bytes); recipe 34 (so the base writes the sounds; it needs
  20 free user sound slots), card rewritten. Engine code = v0.33h. Pack 261,828 B (v0.33h 219,900).
Checks: glue 251/251 (+ sanitizers; new: each preset's note sounds, and with its modulation at 0 comes out otherwise), test_held 0 px.

## v0.33 (2026-12-23): the menus by the one-click rule (Krikor's rework 4), the input function in Blackfin assembly
- MAIN, played live: FREQ, RESO, OSC2 DETUNE, LAYER MIX (red); with shift: MOD amount, MOD TYPE, WIDTH (was AUTO PAN), OUTPUT.
- shift + blue click: SAMPLING (SAMPLE RATE, set by the page with op1f_param_set; STEREO CUT; DRIVE). shift + ochre click: EDIT WS for the drop layer,
  EDIT (START, END, LOOP START, LOOP END; markers in these knobs' colours) and SOUND (VOLUME, TUNE with shift: cents, the loop's FADE, PLAY MODE), the
  ochre click turns them. shift + grey click: EDIT MAP, KEYMAP (ochre click: the modulation) and VEL (one page, one curve; blue click: MIX off /
  1>2 / 2>1; DETUNE, shift MOD AMT, 0 = off). The same shift + click back to MAIN. Red click on every page: the drop layer; shift + red twice: erase.
- SAMPLING's grey knob: the input path, mic (NE570 at unity, v0.3-v0.32's) / comp (NE570 compressor, v0.1's) / line; the red knob
  DRIVE -12..+18 dB of input gain on every path (v0.33e/f, white under 0, red from 0; LINE past about +12 also clips at the jack node, CR9 / CR10), no compensation: LINE's 0 (+8 dB) is where a 0 dBFS clip starts to clip in the analog stages, MIC's 0 (-25.6 dB at the jack) gives LINE 0's level, COMP's (-27.5 dB) is 6 dB hotter than its match; a sound starts at 0 on LINE; one fixed gain into the A/D (a 0 dBFS drum at LINE 0 peaks at -3 dBFS) and a soft clip from -3 dBFS up to 126 codes, so nothing clips digitally
  (tables from Illusions' float model: ../../opt/import33/). Against the float model: -31..-52 dB, no code at the rails.
- illusions_keys.h: illusions_input by hand in Blackfin assembly, proved against il_input_c (../../opt/keys33/). Sound = v0.32's.
- illusions_imp_bfin.h (v0.33h): the import's chain (resampler, sampling path, S/H, A/D: il_imp_feed) by hand in Blackfin assembly,
  one loop per path, bit for bit il_imp_feed_c (../../opt/imp33asm/: gen_imp.py writes it, run_fuzz_imp.sh proves it, mutants_imp.sh
  checks the proof). Simulator, cycles a clip sample: MIC 1,604 -> 789, COMP 1,761 -> 925, LINE 1,583 -> 749 (the busiest frame of a
  Drop about half). Same codes as the C to the bit: no change to the sound.
Checks: glue 230/230 (address + undefined sanitizers), test_held 0 px differ (1,315 frames). Pictures: ../../graphics/menus/v033/.

## v0.32 (2026-12-22): the centre scene lower, a sun shows OUTPUT (page only)
- The same scene with floors taken away, nothing scaled: tallest building about 58 -> 38 rows (Krikor: the proportions of
  IllusionsDrums). Every value keeps its place; MOD has 4 rows of marks (was 7), OSC2 DETUNE its 3 steps with fewer windows.
- The sun (IllusionsDrums'): OUTPUT, grey at 0 dB, gold to red at 24, rays growing. A note repaints only the rows it can light.
- illusions.cpp: fs_colours + the note's rectangle; illusions_fs.h from ../../graphics/v032/src/ (make_mock8.py, gen_low_data.py; page patch:
  patch_v032.py). Recipe 32, card: version word only. Sound = v0.31's (render output equal in 192 cases). v0.31's sources: ../../archive/v0.31_2026-12-20/.
- Pack 212,332 B (v0.31 232,148); page while sounding 56.6k -> 43.8k cycles a frame on average (simulator). Not run on the unit yet.
Checks: glue 212/212 (address + undefined sanitizers), test_held 0 px differ. Pictures: ../../graphics/v032/.

## v0.31 (2026-12-20): the test sounds out of the pack (Krikor: factory presets next, for v1)
- The Illusions folder of the sound list holds only "empty": the test sounds (sine, fade pad, ring pan, saw loop) and
  their samples are no longer in the pack (illusions_presets.h from presets/gen_presets.py --set presets/factory, still
  empty: no preset, no layer; the pack ~28 KB smaller). The preset mechanism is unchanged. Test sounds a unit already
  holds stay in its folder; their codes now mean nothing: a sound with one gets its code set back to 0 and loads empty.
  Delete them in disk mode (user/synth_presets/illusions/).
- init.json back in this folder: gen_presets.py makes "empty" from it (v0.29's cleanup had moved it out).
- glue_test: with no preset in the pack, the preset checks become one: a test sound's code (32704) set back to 0,
  nothing given; the two-layer checks run again once the factory presets are in.
- Advanced page (Krikor, cosmetic): the modulation at 0 reads "0", no longer "off" (AUTO PAN at 0 still reads "off").
- Recipe 31, card rewritten with pack_build.py card (version word 31, one bundled sound). Sound = v0.30's. Pack 232,148 B
  (v0.30 269,992; the first v0.31 build, with "off", 232,132: archive/v0.31_2026-12-20/illusions-first-build-mod-off.pack). v0.30's changed files in `_v30_backup/`.
Checks (computer): glue 212/212 (also with -fsanitize=signed-integer-overflow,shift; new: the modulation's "0"),
test_held 0 px differ. Picture: ../../graphics/v030/v031_advanced_mod0.png (the advanced page at 0 and 40).

## v0.30 (2026-12-20): which velocity pages are on, on the main page; DROP larger (page only)
- The mini keyboard's keys a pixel narrower (7 px a white key: 343 px); "off" at its right gone. In its place
  "VEL L D M" (a 6x9 face): all grey with no vel page on; VEL white when one is; L (vel mix) light lilac, D (vel det)
  oscillator 2's lilac, M (vel mod) red when their page is on; a small dot after a letter whose return time is set; a
  white bar under VEL, the held note's velocity (0..127 over its 20 px), only while a key is down and a vel page on.
  On the VEL/KEYS pages too (the "off" there gone as well); their velocity strip follows the keyboard (2-3 px a velocity).
- The drop layer's number in a 10x11 box with "DROP" upright under it (6x9 capitals, white); with layer 2 empty,
  "2 DROP" left of the keyboard in the same face. The other layer's grey number unchanged.
- How: `ptext69()` (the face: only "12DROPVELM"), `paint_vlabel()` with an item of its own (IT_VEL: a change repaints
  only its corner); `ptext_up()` removed (unused). Generators / pictures: `../../graphics/v030/` (patch30.py,
  patch30b.py, resolve30.py made this illusions.cpp from v0.29's; glue30.py the checks).
- Measured (Blackfin simulator): held, sounding 56,653 cycles avg / 228,876 most (v0.29 56,402 / 228,344); idle 6,585
  (6,494); the three vel pages on with notes 148,762 / 410,092 (149,351 / 386,784); a vel page turned on 75k + 197k
  (26k + 149k); a velocity shown 137k + 130k (67k + 59k); text +292 B, RAM -132 B.
- Sound unchanged. Recipe 30, card rewritten (version word only). v0.29's changed files in `_v29_backup/`.
Checks (computer): test_held 0 px differ (1,357 frames), the v0.30 pictures 0 px differ (217 frames), glue 224/224
(also with -fsanitize=signed-integer-overflow,shift).

## v0.29 (2026-12-20): the centre shows the sound's values (final beta)
The centre animation now reflects the sound's values, as set (an LFO does not touch it); it still moves only while the
sound plays, its colours change at once when a value is turned.
- FREQ: the neon sign イリュージョン standing on the bridge slab: tubes dark at 0, full pink at 99 (the ジ's dakuten
  flickers now and then while the sound plays).
- RESO: up to three ochre rings from the beacon on the taller tower (from 0, 13, 26), rising until they go under the keyboard.
- OSC2 DETUNE: windows on the hall under the sign and more rings on the pyramid, in oscillator 2's lilac (3 steps: from
  9, 36, 72; they dim with LAYER MIX toward layer 1, as the column does).
- LAYER MIX: the capsule columns are the layers (rising = layer 1, light lilac; sinking = layer 2, deeper lilac); the
  column of the layer the mix leans away from dims (50: both full).
- AUTO PAN: the podium's line lit from the middle outwards (8 steps).
- MOD (advanced page): red marks on the ribs of the hall right of the tower, x ring, - fm, | am, / sync, brighter with
  the amount.
- Layout (Krikor's sketch): the low block and the pyramid at the far left, the sign hall and the tower, the modulation
  hall at the right; the sinking capsules come out of a housing on the taller tower.
- How: the drawing's data holds parts ("roles", 43) instead of colours (`illusions_fs.h`, 49 palette entries, box x
  152-327, y 141-211: 4 rows higher than v0.28, up to the keyboard); `fs_colours()` works out each role's colour from
  the values (no division), and a role whose colour changes repaints only its own box. Generators:
  `../../graphics/v029/src/` (make_mock.py, make_mock7.py, gen_val_data.py; patch_v029.py made this illusions.cpp from
  v0.28's).
- Measured (Blackfin simulator): a held frame while sounding 56,402 cycles avg / 228,344 most (v0.28 45,380 / 183,425),
  idle 6,494 (4,979); a value turned one step 48k-246k for two frames; text +16.1 KB, RAM +988 bytes.
- Sound unchanged. Recipe 29, card rewritten (version word only). v0.28's changed files in `_v28_backup/`.
Checks (computer): test_held 0 px differ (1,357 frames), the values test 0 px differ (1,882 frames), glue 218/218.
Pictures: `../../graphics/v029/`.

## v0.28 (2026-12-19): page layout (Krikor's fixes)
- The layer numbers are flat at the left, at the top of each pane. The drop layer's number sits in a small box (white, or
  its zone's colour with keys on) with "drop" upright under it; the other layer's number is grey (its zone's colour with
  keys on).
- The mini keyboard is on every main page. While layer 2 has no sample of its own it is dimmed (as with keys off), with
  "2", or "2 drop" when layer 2 is the drop layer, at its left; the single wave stays tall above it.
- The keyboard's hint reads "key/vel map: shift+red click, then red click". Keyboard still at y 130-140.
- The centre box moved up one row (y 145-211): 4 empty rows above the drawing and 4 above the help text.
  `illusions_fs.h` changed only in `FS_Y` (generator `../../graphics/line/gen_line_data.py`, Y0 145).
- Sound unchanged. Recipe 28, card rewritten (version word only). v0.27's changed files in `_v27_backup/`.
Checks (computer): test_held 0 px differ (1,357 frames), glue 218/218 (+ sanitizers). Pictures:
`../../graphics/v028/`.

## v0.27 (2026-12-19): the page's centre redrawn as line art (candidate for the final beta)
The middle of the page (box x 152-327, y 146-212; v0.28: y 145-211) redrawn in the pack thumbnail's style: 1-pixel outlines on black, in
the same colours as before, no shading, no halo. A capsule tower after the Nakagin Capsule Tower (two cores of different
heights with machine rooms, capsules with round portholes; the column by the lower core rises forever, the one by the
taller core sinks forever), on the left two halls of stacked trapezoids after the Kyoto International Conference Center
(flipping in and out one at a time), a bridge slab with an endless stair, a low block with an endless roof stair, the
A-frame, six little people, a turning capsule and a beacon. Notes light the portholes row by row. It moves only while
the sound plays, as before. Only `illusions_fs.h` changed (from `../../graphics/line/gen_line_data.py` with
`mock_b5_line.py`); the sound and the rest of the page are v0.26's. Recipe 27.
Measured: simulator, a held frame while sounding 45,315 cycles avg / 183,214 most (v0.26 80,514 / 387,025), idle the
same (4,966); test_held 0 px differ (1,357 frames); glue 217/217 (+ sanitizers). Pack 253,228 bytes (v0.26 261,984).

## v0.26 (2026-12-19): the test sounds renamed without "t "
"fade pad", "ring pan", "saw loop" (codes 32705-32707; 32701-32703, the "t ..." names, are kept unused). The sound and the
page are v0.25's. Recipe 26, so that the base writes the renamed sounds. A unit that held the "t ..." sounds keeps them
(they load empty): delete them in disk mode (user/synth_presets/illusions/).

## v0.25 (2026-12-19): fwdbwd turn crossfade, snapped loop points, "sine" preset
- fwdbwd: the loop crossfade (fade 1 / fade 2, LOOP's fade page) also acts at the two turns: each turn mixes the frame
  with its mirror across the turn over n = loop x fade / 200 frames each side (100 %: half the loop each turn, the two
  turns together the whole loop), held to the frames outside the loop. fade 0 = v0.24 to the bit. In C and Blackfin asm
  (il_line_x: a loop of its own when a layer has one; il_line_b / il_line_mod test it). Drawn in LOOP as a tent of half
  the pane's height at each turn; "fade 1 NNms" gives the longer turn's length.
- LOOP: a loop point turned a page at a time lands on the nearest peak / trough within 128 frames (every PLAY MODE);
  zoomed (shift) never snaps.
- Presets: "sine" (code 32704, layer 0xfff5); "t fade pad"'s loop points snapped (2001 / 11009).
- Measured (simulator, a voice): ~+100 cycles without a turn crossfade; with one, up to ~+45 a frame and oscillator in
  a zone (+3.8k a render when always in one). Pack 261,996 bytes (v0.24 250,380).
**v0.24 (2026-12-19, Krikor): the return at key-up.** v0.23's "vel return" (a velocity band) is dropped. Each vel page's **red knob "return"** is now a time: **0 off**, 1..127 from **10 ms to 9.5 s** (even steps on a log scale; a fast turn 4 a detent, shift 1), shown "off", "10ms".."95ms", ".10s"..".99s", "1.0s".."9.5s". When the key is let go (the unit keeps rendering through its release envelope), the note glides over that time: **vel mix** to the other layer (layer 2's share s -> 1 - s, equal power kept: a note on layer 2 ends on layer 1 and the other way; a note half and half stays so), **vel det / vel mod** back to the knob's own OSC2 DETUNE / modulation amount (the velocity's offset -> 0; negative amounts too). The engine cannot read the sound's release: the return has its own time, and the OP-1's release still fades the note (a return longer than the release is cut short by it). A time turned during a return acts at once (0: the return stops where it is). With the key held, or a return of 0, the sound is v0.23's to the sample (150,000 random blocks). Older sounds with "return on" (1) now have a 10 ms return. Cost (simulator, a voice's render): key held with the three vel pages on +138 cycles (+0.7 %), during a return +257 (+1.3 %), pages off -35. Recipe 24 (the three return values 0..127). Also (no change to the sound): 22 left shifts of values that can be negative (the render's C parts, the import, the page's wave) written as il_shl() (a multiply), as C++ before C++20 leaves a negative value shifted left undefined; the Blackfin code of the render and the import is the same to the instruction, the page's frames the same to the byte. Cloud build 250,380 B, only op1f_* wanted. To build and test.

**v0.23 (2026-12-18, Krikor): KEYS becomes VEL/KEYS.** The KEYS view (shift + red click to EDIT, then a red click) holds four pages: **keymap** (v0.22's KEYS, unchanged; the blue knob is now named "keys"), **vel mix**, **vel det**, **vel mod**. Shift + blue click: the next page; a blue click: the page shown on or off. Each page keeps its values and all can be on together; a heading under the strip at the left (keys mix det mod) shows them: the page shown underlined, a page that is on in light lilac. On a vel page the strip is a velocity bar 0..127: blue SPLIT (a velocity), ochre XFADE (0..127 velocities, equal power as keymap), red knob **return** on / off ("vel return": a band, the second layer / the whole amount at the split, ramping down over the fade above it as it ramps up over the fade below it, the first layer / nothing past it; fade 0 with return: the split's velocity only). vel mix: grey **way** 1>2 (soft notes layer 1, hard layer 2) or 2>1; only with a layer 2 of its own, as keymap; with keymap on the two weights multiply (LAYER MIX stays a trim on top). vel det: grey a signed amount -99..+99 added to OSC2 DETUNE at the top of the curve (held to 0..99). vel mod: grey -100..+100 added to the modulation's amount (held to 0..100: it can switch the modulation on for hard notes). vel det and vel mod work with layer 2 empty (the bar shows then too). Everything is worked out once, from the block's velocity at the note's start: a value turned during a note acts from the next note. With the page on, the held notes' velocities are lit on the bar. The log says the lowest and highest velocity every ~10 s with notes ("illusions: velocity lowest L highest H (N notes)"). 15 more values (41 -> 56), recipe 23; all vel pages off = v0.22's sound.

**v0.22 (2026-12-18, Krikor, after the v0.21 test): KEYS fixed and extended.** (1) **A note's zone from the note itself:** v0.21 read it from the pitch of the note's first block, which still carries the glide from the voice's previous pitch, so a scale going up kept layer 1 past the split and going down kept layer 2 under it. illusions now hears the notes the synth is asked to play (keyboard, MIDI, sequencer: open-field's "notes" ask) and each voice takes the heard note nearest its pitch; once its glide is over it checks again (a chord whose notes the glide mixed up is put right; the sound's own octave is learned). Notes nobody asked through the synth (an extra sound) still go by the pitch. (2) **OCT 1 / OCT 2 -4..+4.** (3) **Played keys lit** on the mini keyboard, keys on only: dark grey on the light zone, light grey on the dark zone and on black keys. (4) **Layer 2's wave in the darker lilac** of its zone (always; layer 1 as before); no more "1 | 2" at the right of the keyboard. (5) The keyboard centred under the panes (not drawn while layer 2 has no sample of its own, as in v0.21). 3 more words a voice; recipe 22 (a third ask: notes). Not measured on the simulator. To build and test.
**v0.21 (2026-12-18, Krikor): KEYS, the two layers across the keyboard.** Shift + red click opens EDIT, then a **red click** opens KEYS (a red click goes back to EDIT, shift + red click on to LOOP). **Blue knob SPLIT** (a note, c-1..g9, from c4; faster turns 4 a detent), **ochre XFADE** 0..48 semitones (from 12; 0 = a hard split), **shift + ochre OFFSET** -24..+24 semitones (the fade's centre moved from the split), **grey OCT 1** and **red OCT 2** (-2..+2 octaves, each layer's). **Blue click** keys on / off; **grey click** the modulation: on (as without keys) / off (no modulation on any note while keys are on) / follows the fade (none under it, rising to full at 65 % of it, full above). The fade is equal-power (layer 1 cos, layer 2 sin), centred on SPLIT + OFFSET. A note's place is taken when it begins (a bend or a glide never moves it across the zones). LAYER MIX stays as a trim on top. Layer 2 without a sample of its own: keys change nothing (KEYS says so). OSC2 DETUNE's halving under note 52 goes by the note layer 2 sounds at (with OCT 2). **The page:** panes of 61 rows (y 2-62, 66-126; layer 1 alone 2-126), under layer 2 a mini keyboard (7 octaves C1..B7): zone 1 light lilac, zone 2 deeper, the fade drawn as a ramp over its keys, the keys under it in negative tinted olive (Krikor's choice C), the split in blue, "1 | 2" in the zones' colours; with keys on the layers' upright numbers take their zone's colour. Keys off: the keyboard dimmed with "keys: shift+red click, then red click". 7 more values (keys, split, xfade, xfade offset, oct 1, oct 2, keys mod; older sounds: keys off), recipe 21. Keys off = v0.20's sound to the bit. The assembly is unchanged (the zones only change the layers' gains, the octave the steps and the modulation's amount, once a block). Cost (simulator, a voice's render, RESO 40, bench21.cpp): v0.20 18,769 / fm 19,470; v0.21 keys off 18,935 (+0.9 %) / fm 19,602; keys on 19,074; fm following the fade 19,737; both layers +2 octaves 19,048. Pack 236,492 B in the cloud build (v0.20 229,100). To build and test.
**v0.20 (2026-12-18, Krikor: factory presets, option A):** the Illusions folder of the sound list holds "empty" ("init" renamed, OSC2 DETUNE 0) and the factory presets. A factory sound carries a code in the hidden value 6 "preset"; when it is loaded and has no illusions values of its own, illusions gives it the preset's more values (layers, loops, VOLUME, TUNE, MODE, fades, OUTPUT, AUTO PAN, the modulation...) and its layers from the pack (not from files: ids 0xffc1..0xfffe, never written to the disk), then puts the code back to 0 after about half a second, so a sound saved from it is an ordinary sound. A sound with values of its own is never changed. For now three **test** presets (t fade pad, t ring pan, t saw loop); Krikor's six replace them (presets/README.md). The LFO page lists "preset" among the destinations: an LFO on it does nothing. The sound and the render are v0.19's. To build and test.
**v0.19 (2026-12-18, Krikor, after the v0.18 test):** (1) **the modulation stronger** (the sound changes when it is on; at 0 as before): oscillator 2 is taken at its layer's full scale as the modulator (the layer's peak found once when it is loaded), so a quiet sample no longer weakens ring (v0.18 measured 22 dB under the dry voice), am (its volume byte stayed near half) and fm; **fm** swings oscillator 1 by up to 8 x oscillator 2's own frequency at 100 (an index of 8; v0.18: +-1 x oscillator 1's own, hardly heard on a low note). Cost (simulator, a voice's render, both layers 0 dB): off 18,889, ring 19,614, fm 19,590, am 19,779, sync 19,427 (v0.18: ring +367, am +368, fm +112). (2) **The page:** the panes on a grey slab (180,181,183), the wave in the building's tones (its mass a light lavender 200,196,220, the building's purple for its outline and hatching; the loop's span 146,144,158); the loop's span and the part outside start..end worked out again over the grey. (3) **The building moves only while the shown sound plays** (from a note's start to the end of its release); it stays on its step otherwise. (4) **Values at one size:** STEREO CUT shows "l+r" (was "l + r"), DRIVE and OUTPUT "30db" / "24db" without "+" (0 and up only), so the advanced page and the main view keep the 3x size. (5) **The shift page at 3x always** (Krikor): every value 4 characters at most, the units on the name lines: SAMPLE RATE "25.0" named "srate khz"; TUNE the semitones ("-12") named "semi 1" with the cents after ("semi 1 -15c"; fine mode "fine 1 -15c", was "tune 1 fine"); VOLUME "+24" / "-inf" named "volume 1 db"; PLAY MODE "fbwd" (was "fwdbwd", also in the panes' info line). To build and test.
**v0.18 (2026-12-18, Krikor):** **oscillator 2 modulates oscillator 1.** INPUT (shift + blue click) is now the advanced page: the **red knob** sets the amount (0 off .. 100, 5 a detent when turned fast), **shift + red click** the type: **ring** (from oscillator 1 to oscillator 1 x oscillator 2), **fm** (oscillator 2 moves oscillator 1's step, up to +-1 x it), **am** (the DOC's own sync/AM mode: oscillator 2's byte as oscillator 1's volume, oscillator 2 itself faded out by the amount, silent at 100 as on the chip), **sync** (oscillator 2's loop wrap or ping-pong turn restarts oscillator 1; the amount raises oscillator 1 0..+24 semitones). Layer 2 without its own sample: oscillator 2 plays layer 1's (as always). Two more values: "mod" 0..100 and "mod type" 0..3, both from 0 (older sounds: off). At 0 the sound is v0.17's to the bit. On the unit all in Blackfin assembly (`il_line_mod`, 16 loops: type x fast / general oscillators x boost or not; proved to the bit against its C in the simulator). Cost (simulator, a voice's render, RESO 40): both layers 0 dB: off 18,872, with the modulation +375 (ring) .. +606 (fm); a layer boosted: the modulation costs less than v0.17's boosted voice did. **Also (no change to the sound):** a voice with a VOLUME boost, both layers fwd / trig and no crossfade now takes a faster line (`il_line_bf`): 25,932 -> 23,478 cycles a render on the simulator's bench (layer 2 +3 dB). Code +13 KB (text 175,916 B), static memory +188 B. To build and test.
**v0.17 (2026-12-18, Krikor):** (1) **AUTO PAN** in INPUT (shift + blue click), grey knob, 0..100 (a step a detent, 5 when turned fast): from the Illusions plugin's PAN ROTATE, Ensoniq's 1987 stereo circuit ("Stereo Mirage - The Sequel"): each note that begins takes the next of its 8 places, skipping a place still held by a sounding note (its release too), so a chord with a long decay never shares one. 0 = off (mono, the output the same to the bit as v0.16); 100 = the circuit's places (the nominal unit's resistors, equal power: a voice as loud on every place; the widest about +2.6 / -7.1 dB a side); in between from mono to the place. After OUTPUT, held at full scale as OUTPUT. Cost (simulator): +2.26k cycles a sounding voice's render at 100 (25.8k -> 28.0k), nothing at 0. (2) **The red clicks swapped:** shift + red click goes main -> EDIT -> LOOP -> main; a red click on the main view switches the red knob between OUTPUT (the start) and LAYER MIX, in LOOP between the loops' starts and the fades (in EDIT: nothing). To build and test.
**v0.16 (2026-12-18), the freespace page (Krikor, graphics/freespace, direction B, rebalanced after his test.png):** a plain page instead of skin H. Panes of 66 rows (y 2-67, 71-136; layer 1 alone: y 2-136, drawn in two bands of a 68-row buffer), the waves in the Illusions plugin's greys; the loop's span tinted (192,190,205: the building's face at 60 %), the crossfade zone light ochre (232,200,150), past full scale red. Layer labels upright at the left ("N drop here" white for the drop layer; the other layer's number grey, at the far end of its pane; layer 1 alone: "2 drop here" / "2" flat at y 141). Each layer's rate (after its VOLUME / TUNE / PLAY MODE when set) inside its pane's top right on a light backing. Values in the band y 160-180 at the biggest size (3x / 2x / 1x the font) at which all four fit 72 px; names y 188; columns 38 / 113 / 367 / 442. LOOP / EDIT positions as times ("191ms", "1.18s"), in samples while shift is held and in the zoom. The status line takes the help band while it shows. In the middle (box x 152-327, y 146-212) the pixel-art metabolist building at 1.25x (mock_b4.py) moving like an Escher model with six little people: 96 steps of 60 ms; notes light the ports, the turning capsule's window and the halo (7 levels, ~0.4 s). Data `illusions_fs.h` (from `../../graphics/freespace/gen_fs_data.py`). Sound code unchanged.
**v0.15 (2026-12-17), after the v0.14 test (Krikor):** (1) **SAMPLE RATE turned the other way**: clockwise now raises the rate (value 99 = 30 us = 33.3 kHz, 30 = 99 us = 10.1 kHz; the value is kept, the sample time is 129 - value). A sound saved before v0.15 comes back with the other rate for its *next* drop (its layers keep their own rate). The bundled `init` starts at 34 us as before. (2) **OUTPUT**, 0..+24 dB a dB a detent, after the coupling capacitor, held at full scale (a hard limit, no soft knee): on the main view **shift + red click** turns the red knob to OUTPUT ("output +6db", help line "output: red knob  shift + red click: layer mix"); shift + red click again, or a red click, gives LAYER MIX back. 0 dB (the start, and every older sound) is the sound as before. Cost (simulator): +1.3k cycles a render with OUTPUT above 0 dB (18.5k -> 19.8k), nothing at 0 dB. (3) **In LOOP, the loop end zoomed (shift + ochre or red turn) shows the loop's join**, as the Illusions plugin's LOOP FINE view: the frames up to the loop end on the left half, the frames from the loop start on the right, the loop start's position written on the right; the other points zoom as before. The page's graphics are otherwise v0.14's. To build and test. **v0.14 (2026-12-17): the page in skin H "Shibuya, impossible" (graphics/GRAPHICS_NOTES.md, graphics/Illusions_skin_H_v014.psd), the sound unchanged. An impossible scramble crossing in greys behind the page: the panes show it darkened, a Penrose "crystal" floats between RESO and OSC2 DETUNE, people walk both ways on the crossings, climb the round tower and walk sideways on the walls, screens flash with the notes. The crystal turns (a loop of 64 pictures, 4 s a turn) while a voice of the shown sound plays from its sample, then turns on to its resting picture; its glow and the screens follow the notes. Text off the panes has a dark edge; the help line moved to the bottom (y 215) on a dark band; the status line has a dark box. Everything v0.13 showed is kept. The waves are drawn as the Illusions plugin draws them (Krikor): a white slab with an ink outline and a hard shadow, a dotted centre line, the wave as a light grey mass outlined in ink and hatched with diagonal lines, the loop as a dimension line marked "loop" (dotted leaders at its points in the knobs' lighter colours, start / end markers in the knobs' colours, the crossfade shaded light grey under ink ramps; outside start..end the mass paler; past full scale amber). The texts under a pane sit on dark boxes. The page holds its picture (base 33): each frame only what changed is repainted, the scene put back underneath first. Render counts the blocks that sound from a sample and the notes begun, for the page (two stores; the audio is not changed). Pack about 325 KB (v0.13: 113 KB): the background (8-bit grey, 107,520 bytes), the crystal's 64 pictures (88,704), the people's table, the glow and the screens. Static memory +124 KB (a pane's drawing buffer, shared with the scene's strip). To build and test.** **v0.13 (2026-12-17): oscillator 2 rebuilt as the Mirage's, from Illusions (its OS 3.2 code, DOC and voice line), at Krikor's request (the sound changes). OSC2 DETUNE is now 0-99, the Mirage's [33]: added to oscillator 2's DOC frequency word (+128 to the 16.16 step a DOC frame a unit), so a fixed offset in Hz, not cents; halved under note 52 unless 1. v0.1-v0.12 had -50..+50 cents, a ratio, which was never the Mirage's and was not flagged. Oscillator 2 starts 4 or 5 DOC frames after oscillator 1 (5 on 41 % of the notes), as the Mirage's OS starts pair 2 about 300 CPU cycles after pair 1 (measured on Illusions' machine over 400 notes: 4 or 5 frames): the phasing heard with no detune. On the voice line oscillator 2 is strobed 2 us after oscillator 1 (DOC slots 4v and 4v + 2; it was half a frame). LAYER MIX unchanged (0 oscillator 1 alone, 50 both full, 100 oscillator 2 alone, the Mirage's shape) without the Mirage's +7 floor (Krikor). OSC2 DETUNE starts at 0 (Krikor). Sounds saved before v0.13 keep their knob position: OSC2 DETUNE comes back at a different value (v0.12's 7 cents = 56 now): set it again. To build and test.** **v0.12 (2026-12-17): the crossfade's zone shaded in the shape of its ramp (a triangle: full where that part of the mix is full, nothing where it has faded), with a thin ramp line on top, behind the wave. To build and test.** **v0.11 (2026-12-17): the controls rearranged after v0.10's test (the sound is v0.10's, to the byte): shift page ochre TUNE (shift + ochre click: fine, a cent a detent), grey VOLUME, red PLAY MODE; the red click goes main -> EDIT -> LOOP -> main; in LOOP shift + red click: the fades (blue / grey); the crossfade drawn as ramps with its length in ms. To build and test.** **v0.10 (2026-12-17): after v0.9's test: PLAY MODE fwd / bwd / fwdbwd (sampler style), layer 2 without its sample plays layer 1's way (reverse now works on both oscillators), each loop's crossfade (LOOP: ochre click), TUNE a semitone a detent and a cent with the grey knob pressed, markers in the knobs' colours with the loop always shown dotted, layer 2 empty drawn as a line, SAMPLE RATE shown as set. To build and test.** **v0.9 (2026-12-17): page fixes after v0.8's test (the sound and the render are v0.8's, to the byte): the wave drawn at the layer's VOLUME, the loop's points shown in LOOP even with the loop off, shift + red switches LOOP / EDIT, TUNE's acceleration by speed. PLAY MODE reported not working: cause not found yet, the log is needed.** **v0.8 (2026-12-17): the same sound to the bit, the render's sample loop by hand in Blackfin assembly: about a third of v0.7's cycles in the simulator (see Measured). Built and proved on the computer only; to build, install and read the unit's cycles in the log.** **Status (2026-12-17): v0.3 runs on the unit (base 81, open-field 0.53): drops into both layers work (log 12.26.16). v0.4 ran on the unit (log 13.12.52): a stereo cut came in stereo and five stereo voices filled the audio block: illusions was switched off. v0.5 (every layer mono: a stereo cut as L + R, L or R; erase resets the layer's values; the shift page's turns logged, VOLUME reported not moving) is checked on the computer only; to build and test.**

## What it plays
Each voice plays two layers of 8-bit wavesamples. The chain is the Mirage's DOC reading without interpolation at 29.4 kHz, then the voice line's RC node, then the CEM3328 filter G. Filter G has resonance with full compensation, the Mirage's cutoff range and its resonance range (40 = 0.87 of oscillation). Key tracking is fixed at 2, the middle of the Mirage's 0-4. After the filter comes the coupling capacitor. A stereo layer runs a second chain for the right channel. The OP-1's envelope, velocity, play modes, effects and LFOs come after the engine. Sample pitch: C4 plays a layer at its own pitch.

## Controls (T1 page)
| knob | | with shift | |
|---|---|---|---|
| blue | FREQ 0-99 | blue | SAMPLE RATE (v0.15: clockwise a higher rate, 10.1-33.3 kHz = 99-30 us): the Mirage's sample time for the **next** drop |
| ochre | RESO 0-40 | ochre | TUNE of the drop layer (v0.11): a semitone a detent, -12..+12; after shift + ochre click a cent a detent ("tune 1 fine"; again: semitones); shown "+2st -15c" |
| grey | OSC2 DETUNE 0-99 (v0.13): the Mirage's [33], an offset on oscillator 2's frequency word (a fixed beat rate in Hz, halved under note 52 unless 1) | grey | VOLUME of the drop layer (v0.11): -inf, -48..+24 dB a dB a step, before the voice line; drawn on the wave (v0.9) |
| red | v0.17: OUTPUT 0..+24 dB (the start); a red click: LAYER MIX (0 layer 1, 50 both, 100 layer 2), again: OUTPUT | red | PLAY MODE of the drop layer: fwd, bwd, fwdbwd (v0.10) |

- **Drop** on the page puts the clip lifted from tape into the **drop layer**. A **grey click** switches the drop layer between 1 and 2; the page marks it (its number boxed in grey, "drop here" under it). The sound fades out while the unit writes, and the clip then goes through the Mirage's sampling path at SAMPLE RATE. The page shows the progress; it runs at about real time.
- **Layer 2** without a drop of its own plays layer 1's sample and loop (OSC2 DETUNE still applies), with layer 2's own VOLUME, TUNE and PLAY MODE.
- **The shift page (v0.4)** edits the drop layer (the one the grey click chose, boxed on the page): the value names say which ("volume 2"). VOLUME boosts or cuts the layer before the voice line and the filter, so a boost drives the filter harder; past 1.5 x full scale a soft knee holds it under 2.5 x. TUNE adds to the key's pitch. OSC2 DETUNE stays on the main page.
- **PLAY MODE (v0.4):** **fwd** as before. **bwd**: from the end backwards; with LOOP on, it loops backwards inside the loop. **pp fwd / pp bwd**: back and forth inside the loop, or inside start..end when LOOP is off, starting forwards from start / backwards from end. **trig**: forwards from start to end, LOOP left aside. The unit's release envelope still applies to every mode, trig too: after key-up the sound fades with the sound's release, so for a one-shot give the sound a long release.
- **EDIT and LOOP (v0.11):** red clicks go main -> EDIT -> LOOP -> main. **In LOOP** shift + red click turns the blue and grey knobs to each loop's crossfade (0..100 % of the loop, its length in ms under the value); again: the loop starts. The crossfade is drawn as two shaded ramps (v0.12: each zone shaded as a triangle under a thin ramp line, behind the wave): the loop's sound fading out over its end, the frames before its start fading in (bwd: mirrored at the loop's start); in the zoom too.
- **Erase (v0.4, v0.5):** shift + grey click arms (the bottom line turns red: "shift + grey click again: erase layer N"), a second shift + grey click within about 3 s erases the drop layer: the sound forgets its file and the layer shows "empty" (layer 2: "plays layer 1"). The file `xxxx.ilm` stays in the folder. v0.5: all the layer's values go back to their starts (loop off, loop points, start, end, VOLUME 0 dB, TUNE 0, fwd).
- **The wave (v0.4):** the parts before start and after end are drawn in grey, in the full view and in the zoom.
- **Lift on this page copies the sound** (the unit's own behaviour on an engine page), and that copy replaces the tape cut on the clipboard: the next Drop is then refused ("no tape cut on the clipboard"). Lift the cut on the tape again.
- **INPUT** (shift + blue click; a blue click closes it), for the next drop: blue DRIVE, 0..+30 dB into the Mirage's input; ochre (v0.5) STEREO CUT, l + r / l / r: the channel a stereo cut comes in by. Every layer is mono since v0.5. A stereo layer file of v0.3 / v0.4 loads as mono (L + R). v0.17: grey AUTO PAN (0 mono .. 100). v0.18: red the modulation's amount (oscillator 2 on oscillator 1, 0 off .. 100), shift + red click its type (ring, fm, am, sync).
- **EDIT** (shift + red click): the knobs set START 1, END 1, START 2 and END 2, where a note starts in each layer and where it stops without a loop. **LOOP** (red click): the knobs set each layer's loop start and loop end. A blue click turns layer 1's loop on or off, and a grey click does the same for layer 2's. In both views:
  - without shift, a step is one page of 256 frames (the Mirage's);
  - with shift, a step is one frame, and the layer's waveform zooms to 448 frames around that point;
  - turning faster takes steps of 4 or 16;
  - a red click closes the view.
- In LOOP, EDIT and DRIVE the knobs move the view's values, not FREQ, RESO, OSC2 DETUNE and LAYER MIX: close the view to get them back. The page's bottom line says which view is up.
- The sound keeps its points and the ids of its layer files: ten more values a layer (loop, loop start/end, start/end as page + fine, file). The imported layers are kept as files `xxxx.ilm` in the pack's folder `illusions`. Old files are not deleted.
- **Removed in v0.3:** KEY TRACK (fixed at 2) and LAYER 1 / 2 SOURCE (another synth sound's sample).
- **Stereo cuts:** the unit renders a Drop at the sound's channel count, which depends on the slot's history: mono once a dsynth sound (init) is loaded, stereo for a slot kept on illusions over a start (log 13.12.52: "stereo 1"). A stereo voice cost 88-91k cycles a render on the unit (mono 44k): five filled the audio block and the base switched illusions off. v0.5 imports every cut as a mono layer (STEREO CUT in INPUT). See ../../CPU_OPTIONS.md for what could be cut to save CPU.

## Drops: what the log says (v0.3)
Each Drop writes a line: `drop into synth N layer L asked (ticket T)`, or `not taken by the unit: <why>`. Two watchdogs: a Drop whose key-up never arrives no longer leaves the sound faded out (after about 10 s), and a drop the unit never finishes is given up after about 10 s ("drop: the unit did not answer") so the next Drop works.

## The sampling path (import)
Your choice "4" (2026-12-17): the MIC input with the filter and the NE570 at unity gain, with no compression.
- **Level:** the clip comes in at its own level, with no normalising. A full-scale OP-1 clip reaches the jack at 2 V x 10^((-26 + DRIVE) / 20). v0.3: DRIVE 0 = v0.2's +12 (a clip comes out 9.4 dB over its own level; v0.2's DRIVE 0 was 2.6 dB under). DRIVE +30 = v0.2's +42.
- **The chain:**
  1. the clip resampled from 44.1 kHz to 117.6 kHz (Illusions' own analog rate)
  2. jack coupling
  3. voice 8's CEM3328 as the input filter, following SAMPLE RATE as in the plugin, its stages over +-4 for driven input
  4. coupling into the summer, with its rails
  5. the NE570 at unity: C80, the cell's tanh, the op amp's swing
  6. C70 and the level shifter with CR6 / CR7
  7. S/H at the sample time
  8. 8-bit code, with 0 stored as 1
- **Not modelled:** the jack's 5 V diodes (not reached even at DRIVE +30: 3.2 V), the OS's threshold wait, and the A/D's conversion delay.

## Measured
- **v0.18 (the modulation, in assembly):** `../../opt/asm/run_fuzz18.sh` (il_line_mod against il_frame_mod's C, 24,000 random trials: 0 differ; a break in each type and in both SYNC tests is caught), `run_mod_render.sh` (whole renders C against assembly, 1,024 cases: 4 types, amounts 100 / moving / 1 / 0, every PLAY MODE on each oscillator, VOLUME 0 / +12 / -6 dB and 0 dB on both, crossfades, RESO 0 / 40, blocks 128 / 37 / 101, a fade and held silence, a retrigger: 24,207,360 samples, 0 differ, voice states equal), `run_fuzz8.sh` (the other routines and il_line_bf: 0 failures), `run_be13.sh 700` (216 cases, 64,512,000 samples, 0 differ). `run_micro18.sh`, cycles a DOC frame: il_line_m 70.4, mod fast 74.8-83.9; il_line_b with a boost 235.0, il_line_bf 176.6, mod fast + boost 182.4-191.5; ping-pong il_line_x 142.8, mod 152.5-173.4. Glue 113/113, test_held 0 pixels differ (1,106 frames). The recipe still declares 40,000 cycles.
- **v0.14 (the page, skin H):** `test_held.cpp`, 1,028 frames (drops, both layouts, idle, sounding, after the sound, EDIT, zoom, LOOP, fades, the shift page, erase, the status line, popups): the held picture equals the page drawn whole, 0 pixels differ. Glue 80/80. Blackfin build -Werror, only op1f_* wanted. GNU Blackfin simulator (`../../opt/bench_page.cpp`, the base's paint code linked; not the unit: no memory waits): v0.13's frame function 1,508,029 cycles every frame (the unit: 2.27 ms at least); v0.14 (plugin-style waves) held frames idle 443k on average (1.02M at most), sounding 608k (1.87M at most); a loop point turned every frame (one pane drawn again) 1.86M (v0.13 1.45M), most 3.14M; a frame drawn whole 5.55M (three after the page comes up or a popup). Pixels stored a held frame (computer): idle 7.8k, sounding 10.1k (28.7k at most); v0.13 50-67k every frame. Besides, held frames leave out the firmware's own drawing of the page (1.85-2.06 ms a frame in log 19.04.00).
- **Import** against Illusions' float classes at 117.6 kHz, v0.3 range (DRIVE 0 / +8 / +18 / +30 = v0.2's +12 / +20 / +30 / +42), 34 and 99 us: -35 to -55 dB, levels within 0.02 dB (`test_import_results.txt`). At DRIVE 0 a loud clip (peak -0.4 dBFS) puts about 5 % of the codes at the rails (the Mirage's own input clipping).
- **Render** against a float model of the same voice: -45 to -70 dB. A few notes at resonance 40 come out at -20 to -31 dB (close to oscillation). Levels within 0.01 dB. Pitch within 0.04 cents (`test_render_results.txt`). v0.3's render gives the same output to the bit as v0.2's (72 cases, 12.9 M samples).
- **v0.4:** at VOLUME 0 dB, TUNE 0 and fwd the render is v0.3's to the bit (`../../opt/bitexact4.cpp`: 72 cases, 12.9 M samples, voice state too). `dsp_test_v4.cpp`: TUNE's split exact over -1200..1200 and within half a unit of the step; VOLUME -6/+6/+12 dB within 0.01 dB; +24 dB on full-scale squares, stereo and mono, every mode and resonance, without a 32-bit overflow (built with -fsanitize=signed-integer-overflow); the modes' positions. x86 instructions a render (callgrind, v0.3 -> v0.4): mono 26,511 -> 26,499, stereo 49,261 -> 49,248 at the defaults; with a boost or a ping-pong about 29,800 (+12 %).
- **v0.11 (Krikor's test of v0.10, logs 16.19.41, 16.40.02, 17.28.13):**
  - TUNE turned with the knob pressed did nothing: the unit sends no turns while a knob is pressed (no "grey pressed" line in the log). Now: ochre TUNE, a semitone a detent; shift + ochre click switches it to a cent a detent ("tune 1 fine") and back. Grey: VOLUME. The erase stays shift + grey click twice.
  - Red click: main -> EDIT -> LOOP -> main (shift + red no longer opens EDIT). In LOOP, shift + red click: the fades, as the OP-XY puts the loop crossfade beside the loop points.
  - The crossfade drawn as a sampler draws it: a falling ramp over the end of the loop and a rising one over the frames it mixes in, white with a dark edge; under the fade's value its length in ms ("fade 1 85ms", "off" without a loop).
  - CPU on the unit (v0.9 / v0.10 logs): 25-31k cycles a render on average (the simulator says ~18k: the unit costs ~1.5x), peaks over the 40,000 declared in 10 of 96 periods (39.1k-62.8k), never switched off. 40,000 is the most an engine can declare.
  - Glue 80/80.
- **v0.10 (Krikor's test of v0.9):**
  - **PLAY MODE: fwd, bwd, fwdbwd**, sampler style: with a loop on, fwd plays from start then repeats the loop; bwd from end backwards, then the loop backwards; fwdbwd from start, then back and forth in the loop (without a loop: between start and end). An older sound's pp bwd plays fwdbwd, its trig fwd.
  - **Layer 2 without a sample of its own** (osc 2 plays the same wavesample, as designed) now plays it layer 1's way too: its PLAY MODE and crossfade, as it already took layer 1's start, end and loop. It keeps its own VOLUME, TUNE and OSC2 DETUNE. Why reverse "did not work": layer 1 went backwards while layer 2, on its own PLAY MODE (fwd), played the same sample forwards on top. The shift page shows layer 2's PLAY MODE as "as 1" then.
  - **Loop crossfade** (new values fade 1 / fade 2, 0..100 % of the loop): in LOOP an ochre click turns the blue and grey knobs (the loop starts) to the fades; ochre click again: back to the loop starts. fwd: over the end of the loop the sound is mixed toward the frames before the loop start, so the jump back joins; bwd the same at the loop start with the frames after the loop end; fwdbwd needs none. Held to the frames there are before the loop (fwd) or after it (bwd). In C and in the assembly; at 0 % the output is v0.8's to the bit. A sine looped off its period: the jump at the loop point 56 codes without, 4 with (its own step).
  - **TUNE:** a semitone a detent, no acceleration; turned with the grey knob pressed, a cent a detent. A press of shift + grey with no turn stays the erase click (counted when the knob comes up).
  - **The page:** start and end markers in the colours of the knobs that move them (layer 1 blue / ochre, layer 2 grey / red), in every view; the loop's start and end in lighter tones of the same, dotted, always shown (main view too, loop on or off); the loop's span filled when on, the crossfade zone lighter. Layer 2 without its sample: a line with its number dimmed (and "drop here" beside it when it is the drop layer), layer 1 taller. SAMPLE RATE on the shift page shown as set (it showed the heard value, which something on the unit, an LFO most likely, moves during notes; the drop always used the set value).
  - Checks: v0.10 against v0.7 at 0 % fade to the bit (216 cases), the fades C against the assembly (xf_render: 144 cases, 13.3 M samples; fuzz8), glue 76/76. Recipe version 10: PLAY MODE 0..2, two more values (30), card rewritten.
- **v0.9 (the page, Krikor's test of v0.8):**
  - **The wave at the layer's VOLUME:** each code drawn as render takes it (il_lvl: a cut smaller, a boost bigger with its soft knee, -inf flat); where it passes full scale (driving the filter harder) the column is pale amber, held to the box. Under the wave, left of the rate: the layer's VOLUME (ochre), TUNE (grey) and PLAY MODE (red) when not at their starts.
  - **LOOP:** the loop's points are drawn also while the loop is off (dashed, and "loop off" in the box); in LOOP each point is drawn in the colour of the knob that moves it (layer 1: blue start, ochre end; layer 2: grey, red), in EDIT the start and end likewise; every marker 2 columns wide with a dark edge. The loop's span is a lighter blue (the old one hardly showed on the dark box).
  - **shift + red click:** in LOOP it goes to EDIT, in EDIT to LOOP (it used to close LOOP); a red click still opens LOOP and closes LOOP or EDIT.
  - **TUNE:** the speed is counted over the last 8 frames (~130 ms) instead of one frame (two detents in one frame used to jump a semitone at any speed). Slow: a cent a detent. Fast (5 detents in the window), and for 15 frames after: a semitone a detent landing on whole semitones (185 -> 200 going up, -> 100 going down). Turned slowly again: cents.
  - Glue test 70/70 (8 new checks; also with the overflow sanitizer). Recipe version 9, card rewritten.
- **v0.8 (CPU, Krikor's 2 and 11, no change to the sound):** a mono block without a fade runs in two passes: the DOC and the voice line a DOC frame (3 samples) a turn, then the filter, C182 and the output a sample a turn; both by hand in Blackfin assembly on the unit (`illusions_filt_bfin.h`, written by `../../opt/asm/gen_filt.py`; the C of illusions_dsp.h is its reference and what the computer tests run). Proof in the GNU Blackfin simulator against v0.7's C (`../../opt/asm/run_be8.sh`): 216 cases (the 72 bitexact cases, the same with the PLAY MODEs, VOLUME cuts and boosts and TUNE, notes that rest and play again; fades and held silences in each), 64,512,000 samples, 0 differ, voice states equal; each routine also against its C on random states (`run_fuzz8.sh`, stage clamps included): 0 differ. Simulator cycles a mono render (two layers, average / peak): fwd at RESO 40 17,679 / 17,814 (v0.7 52,489 / 52,623), pp fwd 20,771 / 20,949 (v0.7 56,946 / 57,117), VOLUME +24 dB with pp fwd 26,981 / 27,321 (v0.7 60,418 / 60,800). The simulator is not the unit (no memory waits, interrupts or USB audio): the recipe still declares 40,000 until the unit's log gives v0.8's peak. The fade block and the (unused) stereo chain stay in C.
- **v0.7 (CPU, Krikor's 8 and 9):** the voice filter's four stages truncate instead of rounding (difference from v0.6 69-112 dB under the signal), and the resonance feedback is skipped at RESO 0 (no change). x86 instructions a sounding mono render: 26,081 -> 25,148 at RESO 40, 26,065 -> 24,365 at RESO 0. The import keeps its rounding.
- **v0.6 (CPU, Krikor's 1 and 3 of CPU_OPTIONS.md):** a voice is put to rest once both oscillators have stopped (or play nothing) and its output and states are under -78 dB, and render skips it until its next note; the fade's test is out of the sample loop when no fade runs. x86 instructions a render: a sounding mono voice 26,499 -> 26,081; a voice whose sample ended 23,396 -> 0 after about 0.2 s; a voice with no sample at all -> 0. Against v0.5 (`../../opt/rest_v6.cpp`, 72 cases, 46 M samples): identical while voices sound; after a rest v0.5 still put out a fixed-point idle residue (DC, up to -60 dBFS at resonance) that v0.6 silences, so the next note on that voice starts as on a fresh voice (at resonance its ringing then differs in detail from v0.5's, the character the same).
- **v0.5 glue test**: 62 checks (stereo cut folded L + R / L / R into a mono layer, L + R = L at -6.00 dB; a stereo file loads mono; INPUT view; erase resets the layer's values). The DSP is v0.4's unchanged.
- **Glue test (v0.4)**: 53 checks pass (v0.4: shift page, erase, bwd and trig through the card, the grey wave); also built with -fsanitize=signed-integer-overflow (`glue_test.cpp`): drops into both layers (grey click), the import over frames, files, reload after a restart, auto, LOOP and EDIT (coarse, fine, zoom, start of a note), DRIVE (shift + blue click), the refused drop, the two drop watchdogs, and the page.
- **CPU per voice render on the unit** (v0.2, log 2026-12-17 10.54.59): 46-47k cycles with no sample, 54-57k with a mono layer (peaks 64-72k), against 40,000 declared. Base 76 and later switch an engine off only when one render passes 120,000 cycles (or the whole sound runs out of time). Blackfin simulator, instructions a render (v0.2 -> v0.3): no sample 40,636 -> 39,351; mono 46,417 -> 45,430; stereo 93,297 -> 85,874; the unit runs about 1.2 cycles an instruction. A stereo layer would be close to the 120,000 limit; drops from tape have been mono so far, and v0.3 has no SOURCE any more.
- **Import** costs about 1,050 x86 instructions per clip sample, about 2.2 M per frame.

- **v0.13 (oscillator 2 as the Mirage's)**: checked against Illusions' own classes. Detune and start: il_render's oscillator positions against Illusions' ES5503 accumulators (word w and w + [33], oscillator 2 started 4 or 5 frames late), 420 notes (notes 30-90, detune 0 / 1 / 2 / 3 / 37 / 98 / 99, sample times 30 / 34 / 50 / 99): 20,982 of 21,000 comparisons equal to the bit; the 18 others all at the wrap of the 4,096-byte test table, where Illusions' DOC loops one byte early in free-run (it takes table - 1 off its accumulator): a matter of the loop's length, not of this change. Voice line: IL_NODE with oscillator 2 at tick 4 against Illusions' VoiceNode (slots on ticks 2n + 1), voice 0: -56.8 dB (v0.12's tick 34: -36.3 dB). The float model (`test_render.cpp`, updated for v0.13; it had not set VOLUME since v0.4, so it heard nothing: fixed; stand-in layers, the original u8 files were not kept): -45..-71 dB, the same resonance-40 notes lower as in v0.1, levels within 0.01 dB, pitch within 0.04 cents. The first bin of the voice line now takes oscillator 2's term and could pass 32 bits with both layers in the soft knee (found by dsp_test_v4's overflow sanitizer): summed by halves, exactly (C and il_line_b). Simulator: assembly against v0.13's C, `../../opt/asm/run_be13.sh 700` (bitexact8's 216 cases: 64,512,000 samples, 0 differ, 0 voice states differ), `run_fuzz8.sh` (0 failures), `run_xf_render.sh` (144 cases, 13,271,040 samples, 0 differ). Cycles a mono render (simulator, average / peak): fwd 17,829 / 17,933, RESO 40 17,854, pp fwd 21,360, held silent 18,370, +12 dB 27,017, +24 dB pp 28,798 (+1.1k: the exact sum), crossfade fwd 18,514, bwd 24,034. Glue 80/80 (sanitizer too), dsp_test_v4 passes (sanitizer), Blackfin build -Werror, only op1f_* wanted.

## Build and install
Run `../Build illusions pack.command`. It needs the open-field checkout and its toolchain (`OP1_FIELD/open-field-main`). Install with the install page or by disk mode, the same way as ringmod. Base 65 or later is needed. After an install with a new version the base writes the sound `init` only if the unit has none: an `init` from v0.2 stays, and plays OSC2 DETUNE 0 instead of 7.

## Files
- `illusions.cpp`: the card's functions
- `illusions_dsp.h`: the render and the import
- `illusions_fs.h` (v0.32: written by `../../graphics/v032/src/gen_low_data.py`; before, v0.27): the centre animation's data (line art), written by `../../graphics/line/gen_line_data.py` with `mock_b5_line.py` (do not edit by hand; v0.16-v0.26: `../../graphics/freespace/gen_fs_data.py`). `illusions_skin.h` (v0.14, skin H) is no longer used or copied by the build script (kept in `_v15_backup/`).
- `illusions_filt_bfin.h`, `illusions_filt_tab.h` (v0.50): the sound's loops in Blackfin assembly and the filter's tables, written by `../../opt/asm/gen_filt50.py` (do not edit by hand; v0.8 to v0.49: gen_filt.py)
- `il2_guard.h` (v0.53): the saved presets' names kept taken after the disk mode; its computer test: `test_guard.cpp`
- `illusions_tables.h`: generated by `gen_tables.py`
- `recipe.json`, `init.json` (the bundled sound)
- `illusions_card.s`: generated by `tools/pack_build.py card` (rewrite it after any recipe change)
- tests: `test_render.cpp`, `test_import.cpp`, `cost_render.cpp`, `glue_test.cpp` (+ `glue_prelude.h`); v0.14: `test_held.cpp` (+ `held_stubs.inc`, `mock_paint_r1.h`): the held page against the page drawn whole, frame by frame, with the base's own paint code

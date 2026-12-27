# illusions

An Ensoniq Mirage voice, from the Illusions plugin: two layers of 8-bit samples taken through the Mirage's sampling path, played by its DOC chip and its voice line, then its CEM3328 filter with resonance. The OP-1's envelope, play modes, effects and LFOs come after it. This is a beta by Krikor: it may change.
A drum oriented single layer (keeping two oscillators) and a 16 wavesamples / two layers versions are coming. This is based on my ILLUSIONS plugin coming for most platform in 2027

## Put it on a sound

`shift` + `T1`

Pick `illusions` in the engine list, or load a sound from the Illusions folder of the sound list. `T1` shows its page.

## The sounds

The Illusions folder of the sound list holds:
- `empty`: no sample, ready for a drop.
- `darkcrystal`, `darkwoods`, `hardsub`, `kingdom`, `lifestrings`, `loadsofun`: the author's sounds.
- `subzero`: a sine sub bass with a sine four octaves higher ring-modulating it on top (legato).
- `sparks`: fire and thunder by FM: a low sine whose pitch a crackle on layer 2 throws about; percussive.
- `xcross`: two wavetables of 32 cycles, gaining harmonics cycle by cycle, oscillator 2 ringing oscillator 1. Each step of LOOP END (EDIT WS) is one whole cycle: turning it changes the timbre, never the pitch. For a slow sweep point the LFO (value) at `lend 1`.
- `fmizer`, `ringo`, `siner`: wavetable examples (FM, ring, a plain looped sine).
A factory sound's samples are carried in the pack. Loading one copies them as temporary sample files, like any sound (see The sample files).

## Give it a sample

Drop a cut from the tape:

1. Lift a cut on the tape.
2. Go to illusions' page (`T1`).
3. Drop. The cut goes through the Mirage's sampling path (as set on SAMPLING) into the drop layer; the page shows the progress.

Or record it (see Record from the input or the master):

1. On SAMPLING, press `grey` to pick EXT or MASTER.
2. Hold a note key: illusions records into the drop layer until you let go, like the OP-1's sampler.

press `orange` (any page): the drop layer, 1 or 2. Its number is boxed with DROP under it (2 DROP left of the keyboard while layer 2 has no sample).

- Layer 2 without a sample of its own plays layer 1's.
- Lift on illusions' page copies the sound, not a cut: lift on the tape.
- The layers' samples are kept as files (see The sample files) and come back with the sound.

## The main page

- `blue`: FREQ, the filter's cutoff
- `ochre`: RESO, up to just under oscillation
- `grey`: OSC2 DETUNE, the Mirage's own: a slow beat between the two oscillators
- `orange`: LAYER MIX (0 layer 1, 50 both, 100 layer 2)
- `shift` `blue`: MOD, how much oscillator 2 modulates oscillator 1 (0: none)
- `shift` `ochre`: MOD TYPE: ring, fm, am or sync
- `shift` `grey`: WIDTH: each note takes the next place of the Mirage's stereo circuit (0: mono)
- `shift` `orange`: OUTPUT, 0 to 24 dB

The voices differ slightly, as on the plugin: each new note takes the next of 8 (cutoff, resonance, level, start of oscillator 2), also when the same key is played again.

## The menus

- `shift` + press `blue`: SAMPLING
- `shift` + press `ochre`: EDIT WS (the drop layer's sample)
- `shift` + press `grey`: EDIT MAP (keys and velocity)

The same again goes back to the main page. On every page, press `orange` picks the drop layer, and `shift` + press `orange` twice erases it (see below).

## SAMPLING

For the next drop:

- `blue`: SAMPLE RATE in kHz
- `ochre`: STEREO CUT, which side of a stereo cut comes in: l+r, l or r
- `grey`: PATH: mic (the Mirage's MIC input, its NE570 at unity), comp (the same with the NE570 as a compressor) or line (the LINE input)
- `orange`: DRIVE, -12 to +18 dB of input gain, white under 0, red from 0. On line, 0 is where a full-scale cut starts to clip in the Mirage's analog stages; on mic, 0 gives line's level at 0; comp's 0 is 6 dB hotter. A new sound starts on line at 0. A soft clip before the 8-bit converter keeps the sample from clipping digitally.

press `grey`: the SOURCE of the next sample: DROP (the start: a cut dropped from the tape), EXT (whatever the OP-1's input menu picks: mic, line, radio, USB or resampling; the page names it) or MASTER (what you hear, after the master effect). Leaving SAMPLING puts it back on DROP.

## Record from the input or the master

On SAMPLING with EXT or MASTER:

- Hold a note key: the recording runs while the key is held and stops when you let go. The key plays no note; the unit's other keys work as usual.
- It goes into the drop layer through the same path as a drop (STEREO CUT, PATH, DRIVE, SAMPLE RATE); the layer is then as after a drop: C4 plays it at its own pitch.
- A layer holds up to 12 seconds at the fastest SAMPLE RATE, about 40 seconds at the slowest; a longer recording stops there.
- The strip under the waves shows the source (red while recording), a meter in the middle (the input's level plus DRIVE, yellow; red past the point where the Mirage's analog stages start to clip) and, in place of VEL L D M, a little clock with the time held. The clock also shows a drop's progress.
- To record EXT without hearing it (no feedback from the mic): set the input up with `shift` + the mic button, then go to illusions (or any instrument): the OP-1 mutes the monitoring. On SAMPLING with EXT, record. The mic button pressed there turns the monitoring back on; pressed again it turns off the monitoring and also the input to the sampling.

## EDIT WS

Two pages for the drop layer; press `ochre` goes from one to the other.

EDIT:

- `blue` START, `ochre` END, `grey` LOOP START, `orange` LOOP END
- press `blue`: the loop on or off
- Turned without `shift`, a loop point lands on the nearest peak or trough of the wave, where a loop joins or turns more smoothly. Hold `shift`: the wave zooms on the point of the knob last turned (at the loop end: the loop's join), and turning moves it one sample a step, with no snapping. Turn fast for bigger steps.

SOUND:

- `blue`: VOLUME in dB, before the filter: past 0 it drives the filter
- `ochre`: TUNE in semitones; with `shift`, in cents
- `grey`: FADE, the loop's crossfade, 0 to 100 %. In fbwd it smooths each turn of the loop: at 100 % each turn takes half the loop. The crossfade reads the sample outside the loop, so a loop that starts at the very start or ends at the very end gets less there.
- `orange`: PLAY MODE: fwd, bwd or fbwd (back and forth in the loop)
- press `blue`: the loop on or off

## EDIT MAP

Two pages; press `grey` goes from one to the other.

KEYMAP, the two layers across the keyboard (needs a sample of its own in layer 2):

- `blue`: SPLIT; press `blue`: the keymap on or off
- `ochre`: XFADE, an equal-power crossfade in semitones; with `shift`: its OFFSET from the split
- `grey` and `orange`: each layer's octave (-4..+4)
- press `ochre`: oscillator 2's modulation on, off, or following the crossfade

VEL, one velocity curve for three things:

- `blue`: SPLIT; press `blue`: vel mix off, 1>2 or 2>1 (the layers by velocity: which layer the soft notes get; needs a sample in layer 2). Its value is grey while vel mix is off.
- `ochre`: XFADE; with `shift`: the fade's OFFSET from the split (-64..+64)
- `grey`: OSC2 DET: velocity adds to OSC2 DETUNE (-99..+99, 0: off)
- `orange`: OSC1 MOD: velocity adds to the modulation's amount (-100..+100, 0: off)
- With `shift`, `blue`, `grey` and `orange` set each one's RETURN: off, or a time from 10 ms to 9.5 s. When the key is let go, the note glides over that time to the other layer (vel mix) or back to the knob's own value (osc2 det, osc1 mod), during the OP-1's release.

A note takes its place on the keys and its velocity when it starts.

On the main page, VEL L D M right of the keyboard shows which velocity uses are on: VEL lights when any is; L (vel mix), D (osc2 det) and M (osc1 mod) take their colours when theirs is on, with a dot after a letter whose RETURN is set. While a key is down, a bar under VEL shows its velocity.

## Erase a layer

`shift` + press `orange`, then again within 3 seconds. The drop layer forgets its sample and its settings go back to their starts. A sample already kept by a saved sound stays in its folder; an unsaved one is erased with the other temporary files.

## The sample files

Each layer's sample is a WAV file (8-bit, mono, at the layer's own rate: a computer plays it at its pitch), named `ill_00001.wav`, `ill_00002.wav` ... in the order they are made. A number is never given twice.

- A drop, and the layers of a sound you load (once the sound list is closed), are temporary files in the folder `illusionstemp`, listed in its `temp_list.txt`.
- Saving the sound keeps them: they move into `illusions`, or into `illusions_2` once `illusions` shows 64 files.
- Loading or previewing another sound on that synth, changing its engine, or a restart erases the temporary files no sound uses: an unsaved drop is lost with the sound, as the OP-1 loses an unsaved sound.
- `illusionstemp/guard_names.txt` lists the presets saved with illusions that day. With it, a preset saved after disk mode no longer takes the name of an earlier one of the same day and no longer writes over it.
- Disk mode shows only the first 64 files of a folder. `illusions_2/READ_ME_file_count.txt` gives each folder's real count and how to see the other files. When both folders show 64, new files go into `illusions_2` past 64: kept and played, but not shown on the computer.
- Sounds made before version 40 use files named `xxxx.ilm` in `illusions`; they still load, and illusions never deletes them. Load and save such a sound again to give it WAV files; once every sound you want is saved again, the `.ilm` files can be deleted on the computer.

## The screen

Both layers' waves at their VOLUME, the loop tinted, its crossfade in green, anything past full scale in red. While neither layer has a sample, the title ILLUSIONS is drawn there instead, a letter flickering now and then.

In the middle, drawn in green lines: a capsule tower after Tokyo's Nakagin Capsule Tower and halls after the Kyoto International Conference Center, with little people. It moves only while the sound plays, and the capsules' portholes light up with the notes.

The drawing also shows the sound's values, by what is lit and how brightly:

- OUTPUT: the sun, dim at 0 dB, then bright, its rays growing up to 24 dB
- FREQ: the neon sign イリュージョン on the bridge, dim when closed, bright when open
- RESO: up to three waves from the antenna on the tall tower
- OSC2 DETUNE: windows on the hall under the sign and rings on the pyramid
- LAYER MIX: the rising capsule column is layer 1, the sinking one layer 2; the one the mix leans away from dims
- WIDTH: the podium's line lights up from the middle outwards
- MOD: marks on the ribs of the hall on the right: x ring, - fm, | am, / sync

> illusions takes a good share of the unit's sound time: a long chord with many other packs playing may be too much.

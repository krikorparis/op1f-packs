# illusions

An Ensoniq Mirage voice, from the Illusions plugin: two layers of 8-bit samples taken through the Mirage's sampling path, played by its DOC chip and its voice line, then its CEM3328 filter with resonance. The OP-1's envelope, play modes, effects and LFOs come after it. This is a beta by Krikor: it may change.

## Put it on a sound

`shift` + `T1`

Pick `illusions` in the engine list, or load a sound from the Illusions folder of the sound list: `empty` (no sample yet) or a test sound (`fade pad`, `ring pan`, `saw loop`, `sine`), which comes with its own samples. `T1` shows its page.

## Give it a sample

1. Lift a cut on the tape.
2. Go to illusions' page (`T1`).
3. Drop. The cut goes through the Mirage's sampling path into the drop layer; the page shows the progress.

press `grey`: the drop layer, 1 or 2. Its number is boxed and "drop here" stands beside it.

- Layer 2 without a sample of its own plays layer 1's.
- Lift on illusions' page copies the sound, not a cut: lift on the tape.
- The layers' samples are kept as files in the `illusions` folder (disk mode) and come back with the sound.

## The knobs

- `blue`: FREQ, the filter's cutoff
- `ochre`: RESO, up to just under oscillation
- `grey`: OSC2 DETUNE, the Mirage's own: a slow beat between the two oscillators
- `orange`: OUTPUT, 0 to 24 dB

press `orange`: the orange knob sets LAYER MIX (0 layer 1, 50 both, 100 layer 2); press again for OUTPUT.

## With shift: the drop layer

- `blue`: SAMPLE RATE in kHz, for the next drop
- `ochre`: TUNE in semitones; `shift` + press `ochre` for cents. The cents show on the name line.
- `grey`: VOLUME in dB, before the filter: past 0 it drives the filter
- `orange`: PLAY MODE: fwd, bwd or fbwd (back and forth in the loop)

## Edit and loop

`shift` + press `orange`: EDIT, then LOOP, then back. In EDIT, press `orange`: KEYS (see below).

- EDIT: where each layer starts and ends. Layer 1 on `blue` and `ochre`, layer 2 on `grey` and `orange`.
- LOOP: each layer's loop start and end, on the same knobs. press `blue` or `grey`: layer 1's or layer 2's loop on or off. Turned without `shift`, a loop point lands on the nearest peak or trough of the wave, where a loop joins or turns more smoothly.
- In LOOP, press `orange`: `blue` and `grey` set each loop's crossfade. In fbwd it smooths each turn of the loop: at 100 % each turn takes half the loop. The crossfade reads the sample outside the loop, so a loop that starts at the very start or ends at the very end gets less there.
- Hold `shift` while turning: one sample a step, with the wave zoomed, and no snapping. Turn fast for bigger steps.

## Keys and velocity

In EDIT, press `orange`: four pages, `shift` + press `blue` for the next one; press `blue`: the page shown on or off. They can all be on together.

- keys: the two layers across the keyboard. `blue` SPLIT, `ochre` XFADE (an equal-power crossfade, in semitones; `shift` + `ochre`: its OFFSET), `grey` and `orange` each layer's octave (-4..+4). press `grey`: oscillator 2's modulation on, off, or following the crossfade. Needs a sample of its own in layer 2.
- vel mix: the layers by velocity (`blue` split, `ochre` crossfade, `grey` which layer the soft notes get). Needs a sample in layer 2.
- vel det: velocity adds to OSC2 DETUNE (`grey`: -99..+99).
- vel mod: velocity adds to the modulation's amount (`grey`: -100..+100).
- On each vel page, `orange` is RETURN: off, or a time from 10 ms to 9.5 s. When the key is let go, the note glides over that time to the other layer (vel mix) or back to the knob's own value (vel det, vel mod), during the OP-1's release.

A note takes its place on the keys and its velocity when it starts.

## The advanced page

`shift` + press `blue` (press `blue` to go back)

- `blue`: DRIVE, 0 to 30 dB into the sampling path, for the next drop
- `ochre`: STEREO CUT, which side of a stereo cut comes in: l+r, l or r
- `grey`: AUTO PAN: each note takes the next place of the Mirage's stereo circuit
- `orange`: how much oscillator 2 modulates oscillator 1 (0 off)

`shift` + press `orange`: the modulation's type: ring, fm, am or sync.

## Erase a layer

`shift` + press `grey`, then again within 3 seconds. The layer forgets its sample and its settings go back to their starts. The file stays in the folder.

## The screen

Both layers' waves at their VOLUME, the loop tinted, its crossfade in light ochre, anything past full scale in red. In the middle, drawn in lines: a capsule tower after Tokyo's Nakagin Capsule Tower and halls after the Kyoto International Conference Center, with little people. It moves only while the sound plays, and the capsules' portholes light up with the notes.

The drawing also shows the sound's values:

- FREQ: the neon sign イリュージョン on the bridge, dark when closed, bright pink when open
- RESO: up to three waves from the antenna on the tall tower
- OSC2 DETUNE: windows on the hall under the sign and rings on the pyramid, in oscillator 2's lilac
- LAYER MIX: the rising capsule column is layer 1, the sinking one layer 2; the one the mix leans away from dims
- AUTO PAN: the podium's line lights up from the middle outwards
- the advanced page's modulation: red marks on the ribs of the hall on the right: x ring, - fm, | am, / sync

> illusions takes a good share of the unit's sound time: a long chord with many other packs playing may be too much.

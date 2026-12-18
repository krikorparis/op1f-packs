# illusions

An Ensoniq Mirage voice, from the Illusions plugin: two layers of 8-bit samples taken through the Mirage's sampling path, played by its DOC chip and its voice line, then its CEM3328 filter with resonance. The OP-1's envelope, play modes, effects and LFOs come after it. This is a beta by Krikor: it may change.

## Put it on a sound

`shift` + `T1`

Pick `illusions` in the engine list, or load `init` from the Illusions folder of the sound list. `T1` shows its page.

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

`shift` + press `orange`: EDIT, then LOOP, then back.

- EDIT: where each layer starts and ends. Layer 1 on `blue` and `ochre`, layer 2 on `grey` and `orange`.
- LOOP: each layer's loop start and end, on the same knobs. press `blue` or `grey`: layer 1's or layer 2's loop on or off.
- In LOOP, press `orange`: `blue` and `grey` set each loop's crossfade.
- Hold `shift` while turning: one sample a step, with the wave zoomed. Turn fast for bigger steps.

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

Both layers' waves at their VOLUME, the loop tinted, its crossfade in light ochre, anything past full scale in red. The building in the middle moves while the sound plays, and its windows light up with the notes.

> illusions takes a good share of the unit's sound time: a long chord with many other packs playing may be too much.

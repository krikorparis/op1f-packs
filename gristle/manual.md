# gristleizer

An emulation of the Gristleizer tremolo / filter pedal (Pedal Parts PCB, after R. Gwinn's "Guitar Effects Pedal", Practical Electronics, 1975): a FET as a VCA (tremolo) or in a band-pass VCF, moved by the pedal's own LFO. Stereo. This is a beta by Krikor: it may change.

## Put it on a sound

`shift` + `T3`

Pick `gristleizer` in the sound's effects, or on the master in the mixer. A sound saved with it plays dry on a unit without the pack.

## The knobs

- `blue`: SPEED, the LFO's rate in Hz
- `ochre`: DEPTH, how much of the LFO reaches the FET
- `grey`: BIAS, where the FET sits, shown in volts
- `orange`: MIX, dry to the pedal alone

## With shift

- `blue`: WAVE, rising ramp, falling ramp, triangle or square
- `ochre`: MODE, VCA (tremolo) or VCF (filter)
- `grey`: PHASE RST, see Tempo lock
- `orange`: HEADROOM in dB, how far the input stays below the pedal's clipping

## Tempo lock

press `blue`

SPEED's turns now step divisions of the tempo, from 1 bar to 1/64. Press `blue` again to let the LFO run free.

- press `orange`: normal, dotted or triplet
- A division faster than the LFO can go plays the next slower one.

Set PHASE RST with `shift` and `grey`:

- FREE: the LFO runs on
- START: it starts again when the tape starts
- BARS: it follows the tape's bars from the tape's start, at a steady tempo
- NOTES: it starts again at each note

> PHASE RST is heard while the LFO is locked.

## BIAS clean

`shift` + press `grey`

BIAS goes where the LFO's swing sits in the middle of the FET's working range, for the DEPTH and rate you have.

## The screen

The red band blinks at the LFO's rate and fills with DEPTH. The bolt fills with BIAS. At low DEPTH or BIAS they are outlines. The bolt's edge turns red when the circuit clips.

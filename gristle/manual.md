# gristleizer

An emulation of the Gristleizer tremolo / filter pedal (Pedal Parts PCB, after R. Gwinn's "Guitar Effects Pedal", Practical Electronics, 1975): a FET as a VCA (tremolo) or in a band-pass VCF, moved by the pedal's own LFO. Stereo. This is a beta by Krikor: it may change.

## Put it on a sound

`shift` + `T3`

Pick `gristleizer` in the sound's effects, or on the master in the mixer. A sound saved with it plays dry on a unit without the pack.

## The knobs

- `blue`: RATE, the LFO's rate in Hz
- `ochre`: DEPTH, how much of the LFO reaches the FET
- `grey`: BIAS, where the FET sits, shown in volts
- `orange`: MIX, dry to the pedal alone

## With shift

- `blue`: WAVE, rising ramp, falling ramp, triangle or square (the small logo beside RATE)
- `ochre`: MODE, VCA (tremolo) or VCF (filter)
- `grey`: PHASE RST, see Tempo lock
- `orange`: DRIVE, the level into the pedal, -12 to +12 dB

## RATE's range

`shift` + press `blue`

NORMAL runs from 0.01 to 39 Hz. WIDE (shown beside RATE) uses the same curve about 2.5 times faster, up to 99 Hz.

## Tempo lock

press `blue`

RATE's turns now step divisions of the tempo, from 1 bar to 1/64. Press `blue` again to let the LFO run free.

- press `orange`: normal, dotted or triplet
- A division faster than the LFO can go plays the next slower one.

Set PHASE RST with `shift` and `grey`:

- FREE: the LFO runs on
- NOTES: it starts again at each note

> PHASE RST is heard while the LFO is locked.

## Input

`shift` + press `orange`

- INPUT: the mic or line input goes through the effect instead of the sound it sits on
- INPUT + SIGNAL: the input and the sound together
- NORMAL: the sound only

Pick the source and its level on the unit's input screen. A red crossed socket on the screen means no mic or line input is open: the sound plays as normal. The unit's own monitoring of the input is still heard.

> INPUT needs OS 1.7.3.

## BIAS clean

`shift` + press `grey`

BIAS goes where the LFO's swing sits in the middle of the FET's working range, for the DEPTH and rate you have.

## Level

The effect never gets much louder than what goes in: at most about 9 dB over the dry signal.

## The screen

The red band blinks at the LFO's rate and fills with DEPTH. The bolt fills with BIAS. At low DEPTH or BIAS they are outlines. The bolt's edge turns red when the circuit clips. MIX is the bar at the bottom right.

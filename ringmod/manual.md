# the ring

An emulation of the Moog MF-102 ring modulator (moogerfooger, PCB 11-330D), built stage by stage from its schematic: the drive stage and its clipping, the OTA ring modulator, the carrier oscillator, the LFO and the MIX crossfade. Stereo. This is a beta by Krikor: it may change.

## Put it on a sound

`shift` + `T3`

Pick `the ring` in the sound's effects, on a drum sound, or on the master in the mixer. A sound saved with it plays dry on a unit without the pack.

## The knobs

- `blue`: LFO, its rate 0.1 to 25 Hz (written small beside it: its wave, and a quaver and phase sign, lit in MIDI NOTE)
- `ochre`: AMOUNT, how far the LFO sweeps the carrier, up to 3 octaves
- `grey`: FREQ, the carrier in Hz: fine when turned slowly, coarse when turned fast
- `orange`: MIX, dry to ring-modulated (a horizontal bar, lit from the left)

## With shift

- `blue`: the LFO's wave, sine, triangle or square
- `ochre`: OFFSET, the right carrier 0 to 90 degrees behind the left
- `grey`: the carrier's wave, triangle (turn right) or sine (turn left), as the circuit makes them. A new sound starts with the triangle
- `orange`: DRIVE, the input gain, 0 to 30.7 dB, with the circuit's clipping

> DRIVE's gain is taken back before the output: a typical signal gets at most about 6 dB louder.

## Range

press `grey`

RANGE: +LO (0.05 to 6 Hz), LO (0.6 to 80 Hz), HI (30 Hz to 4 kHz), NOTE, then round again. It is written small beside the carrier's wave, over FREQ, with or without shift.

## Note

In RANGE NOTE the carrier follows the notes you play on the synth: the lowest note held in a chord, then the next lowest when it is released. With no note held it keeps the last one. FREQ shows the note and the ratio, for example `A4 x3`, or `-` before any note.

- turn `grey`: the ratio, /4, /3, /2, x1, x2 up to x8
- AMOUNT still sweeps the carrier; at 0 it is in tune
- Notes on drum sounds are not followed

## Phase reset

`shift` and a press of `blue`

PHASE RST: FREE, or MIDI NOTE: the LFO starts its cycle again at each note played, locked or free. In MIDI NOTE the quaver and phase sign beside LFO light up; the rate stays shown, with or without shift.

## Source

`shift` and a press of `orange`

- NORMAL: the sound, modulated by the carrier
- INPUT AS CARRIER: the sound, modulated by the mic or line in
- INPUT x WAVE: the mic or line in, modulated by the carrier
- INPUT + SIGNAL x WAVE: the mic or line in plus the sound, modulated by the carrier
- SIGNAL AS CARRIER: the mic or line in, modulated by the sound

The mic, headset mic and line in are used; set their level with the input screen's gain. MIX's dry side is what is modulated.

Under the eye the source is drawn as pictures, the carrier first, an arrow, then what it modulates: the input's icon (mic, headset or line in), a small keyboard for the sound, the carrier's wave. INPUT AS CARRIER mic → keys; INPUT x WAVE wave → mic; INPUT + SIGNAL x WAVE wave → mic + keys; SIGNAL AS CARRIER keys → mic. NORMAL shows nothing.

- The radio, USB and resampling are not used: the screen shows a red crossed socket and NORMAL plays.
- The unit's own monitoring of the input stays audible.

## Tempo lock

press `blue`

LFO's turns now step divisions of the tempo, from 1 bar to 1/64. Press `blue` again to let the LFO run free.

- press `ochre`: normal, dotted or triplet
- A division faster than the LFO can go plays the next slower one.

> PHASE RST works with the LFO locked or free.

## The screen

The eye follows the sound: it looks left and right with the stereo balance, up as it gets louder, and blinks and darts on hits. Its inside goes from black through purple to red as the carrier rises, and ripples at slow carriers. Its pupil breathes with the LFO and the red disc grows with AMOUNT. Lightning follows the input's level and DRIVE.

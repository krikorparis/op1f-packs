# the ring

An emulation of the Moog MF-102 ring modulator (moogerfooger, PCB 11-330D), built stage by stage from its schematic: the drive stage and its clipping, the OTA ring modulator, the carrier oscillator, the LFO and the MIX crossfade. Stereo. This is a beta by Krikor: it may change.

## Put it on a sound

`shift` + `T3`

Pick `the ring` in the sound's effects, on a drum sound, or on the master in the mixer. A sound saved with it plays dry on a unit without the pack.

## The knobs

- `blue`: LFO RATE, 0.1 to 25 Hz
- `ochre`: AMOUNT, how far the LFO sweeps the carrier, up to 3 octaves
- `grey`: FREQ, the carrier in Hz: fine when turned slowly, coarse when turned fast
- `orange`: MIX, dry to ring-modulated

## With shift

- `blue`: WAVE, sine or square
- `ochre`: OFFSET, the right carrier 0 to 90 degrees behind the left
- `grey`: RANGE, LO (0.6 to 80 Hz) or HI (30 Hz to 4 kHz)
- `orange`: DRIVE, the input gain, 0 to 30.7 dB, with the circuit's clipping

> DRIVE's gain is taken back before the output: a typical signal gets at most about 6 dB louder.

## External carrier

press `grey`

The carrier comes from the unit's mic, headset mic or line in (EXT), or from the oscillator (INT). Set its level with the input screen's gain.

- The radio, USB and resampling are not used: the screen shows a red crossed socket.
- The unit's own monitoring of the input stays audible.

## Tempo lock

press `blue`

LFO RATE's turns now step divisions of the tempo, from 1 bar to 1/64. Press `blue` again to let the LFO run free.

- press `ochre`: normal, dotted or triplet
- A division faster than the LFO can go plays the next slower one.

Set PHASE RST with `shift` and a press of `blue`:

- FREE: the LFO runs on
- NOTES: it starts again at each note

> PHASE RST is heard while the LFO is locked.

## The screen

The eye blinks with the carrier, its pupil breathes with the LFO and the red disc grows with AMOUNT. Lightning follows the input's level and DRIVE. At high FREQ the eye turns red inside and stops blinking.

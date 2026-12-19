# korggu

A precise chromatic tuner that you put on a sound or on the master as an effect, drawn as a green vector screen. Named for the love of Korg's and Boss's pedal tuners. This is a beta by Krikor: it may change.

![The tuner](pictures/page.png)

## Put it on a sound

`shift` + `T3`

Pick `korggu` in the sound's effects, then press `T3` to see its page and play a note. The sound goes through as it is. A sound saved with it plays dry on a unit without the pack.

> It listens only while its page is on the screen.

## Tune a guitar, a bass or a voice

On the mixer, pick `korggu` as the master's effect and open its page.

press `grey`

The source switches from SOUND to the unit's mic, headset mic or line in (MIC or LINE on the screen). Set the level with the input screen's gain.

- The radio, USB and resampling are not used: the screen says NO INPUT.
- The unit's own monitoring of the input stays audible, even muted.

## Mute while you tune

press `orange`

MUTE silences the sound going through the effect, as a pedal tuner does. Press `orange` again for THRU. `T3` switches the tuner off.

## The knobs

- `blue`: A4, 430.0 to 450.0 Hz: 0.1 Hz a slow turn, 1 Hz a fast one
- `ochre`: TRSP, -12 to +12 semitones added to the note shown (a Bb instrument: +2); the sound is not changed
- `grey`: GATE, how loud a sound must be to be read
- `orange`: SPEED, how fast the reading follows: low is calm, high is nervous

## With shift

- `shift` + press `blue`: A4 back to 440.0
- `shift` + turn `ochre`: C D E or DO RE MI

## The screen

- The note, with its sharp and its octave (A4 is 440 Hz), and the needle over -50 to +50 cents.
- The left arrow lights red when the note is flat (tune up), the right one when sharp.
- The strobe's bars run right when sharp, left when flat, and stand still in tune.
- Left: the frequency in Hz. Right: the deviation in cents, to a tenth.
- The note, the needle and the middle mark are green when far off, turn white as you close in, and red once in tune (within 1 cent for a third of a second): brackets frame the note, a burst of rays leaves it and the arrows turn white.
- With no note, a wireframe turns in the middle.

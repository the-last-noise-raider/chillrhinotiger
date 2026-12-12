# ChillRhinoTiger（癒犀虎）

![ChillRhinoTiger](app/docs/img/screen-logo.png)

A chill version of [RhinoTiger](https://github.com/hacha/rhinotiger), the generative psytrance firmware for the M-VAVE
FM-1 by hacha, changed by the-last-noise-raider. It is unofficial: not made or endorsed by hacha. PSY plays
RhinoTiger's eight worlds, its effects and its echo as they were; the changes are in CHILL, and in how it starts
(and a MIDI clock is followed down to 75 BPM in both modes, RhinoTiger's down to 97).

## What is different from RhinoTiger

- **A chill mode.** GLOBAL's MODE turns between PSY and CHILL. CHILL has nine psy-chill worlds of its own (MOSS TEMPLE,
  SLOW TIDE, AMBER ORBIT, STILL WATER, FERN CAVE, NIGHT BLOOM, SLOW COMET, CLAY DRUMS, DUST LANTERN), down to 75 BPM, the
  bass in half time or dub. AUTO PLAY plays them too, between 75 and 125 BPM.
- **TEMPO's ring** shows only the range a world can reach (from the slowest it may go to 20 above its own).
- **It starts in CHILL, paused.** After the logo it waits for PLAY (or MIDI start). A mode saved before is kept.
- **A light screen in CHILL**, each colour chosen again to read well on it. PSY keeps RhinoTiger's dark one.
- **Effects of its own in CHILL.** On the ECHO page five keys play other effects: 3/16 instead of 1/8T, PHASER instead
  of FLANGE, PAN instead of WASH, SPRING instead of RISER, SLOW instead of STAIRS. AUTO PLAY uses them there.
- **SAVE held glides back.** On GLOBAL, the knobs go back to their defaults over one or two bars while it plays,
  landing on a one, instead of all at once.
- **A longer echo in CHILL.** TIME also 1/4 and 3/8, FEEDBACK up to 95; the echo is kept at half the rate there, so it
  holds twice as long and sounds a little warmer.
- **Its own name.** The logo puts 癒 (to heal, at ease) over RhinoTiger's 犀虎, with CHILL and RHINOTIGER between
  them; the package is `chillrhinotiger.fwsc`, and it shows over USB-MIDI as ChillRhinoTiger FM-1.

The manual, [app/docs/MANUAL.md](app/docs/MANUAL.md), describes all of it (the Japanese manual is RhinoTiger's).

## Getting it

There is no release yet. Build the device package from source (see Build below: the JieLi toolchain and the AC79 SDK)
and install it from a terminal with `python3 base/tools/fm1_install.py chillrhinotiger.fwsc`. It installs over
RhinoTiger, and RhinoTiger's settings stay. The site and the installer named in the README below are RhinoTiger's and
install hacha's RhinoTiger, not this. As with any firmware: back up what is on your FM-1 first.

ChillRhinoTiger is GPL-3.0-only, as RhinoTiger is (see LICENSE): a modified version, changed by the-last-noise-raider
in December 2026 (see the manual's 14. Licence). M-VAVE and FM-1 are trademarks of their owners; neither RhinoTiger nor
ChillRhinoTiger is affiliated with M-VAVE. What follows is RhinoTiger's own README.

---

# RhinoTiger（犀虎）

A generative psytrance firmware for the M-VAVE FM-1, from dark psy to hi-tech. It plays by itself; you steer it.

A kick, a rolling FM bass, percussion, a repeating line, one-shot sounds and a held atmosphere play on a grid of
sixteenths, in eight worlds. You steer with four macro knobs and a mix with mutes; the keys throw one-shot sounds into the
music, or play sixteen effects over it; AUTO PLAY plays a whole set by itself. The manual:
[app/docs/MANUAL.md](app/docs/MANUAL.md) (日本語: [app/docs/MANUAL.ja.md](app/docs/MANUAL.ja.md)); the site, to try it in
the browser and install it: https://hacha.github.io/rhinotiger/

It reads nothing another firmware saved (projects, presets, samples), and that may not be there when you go back to
it: back it up first.

## Controls

| Control | Does |
|---|---|
| SELECT | turns through the 16 pages, MAIN to GLOBAL |
| HOME | MAIN: the four macros Energy, Detail, Dark, Drift; again: GROOVE (Tempo, Root, Fills, Sit out) |
| SEQ | BREAK (Breaks, Length, Gap, Morph); again: BUILD (type, ending, length); again: AUTO (AUTO PLAY, Minutes, Seed, Perform) |
| SEL | KICK (Tune, Drive, Punch, Decay); again: BASS (Bite, Decay, Length, Drive) |
| ENV | PERC (Hats, Open, Clap, Tone); again: EVENTS (Density, Runs, Pitch, Spread) |
| LFO | LINE (Bite, Decay, Length, Drive); again: LINE SEQ (on AUTO: Riff, Swap, Density, Mutate; the sparse line and the riff have knobs of their own); again: LINE 2 (Mode, Level, Octave, Density); again: ATMOS (Colour, Air, Motion, Depth). Held on LINE, LINE SEQ or LINE 2: the phrase is drawn anew |
| EDIT | MIX: a part's Level, Send and Mute |
| FX | ECHO (Feedback, Tone, Time, Level); the keys play the effects |
| GLO | GLOBAL (Lights, Theme, CPU); SAVE here keeps everything, held: the defaults |
| PRESETS | the world, from the next bar |
| ALGORITHM | the type of the page's part (on MAIN: the kit; on ECHO: the kind of echo) |
| K1..K4 | the four knobs of the page shown |
| PLAY | plays or rests |
| SAVE | on GLOBAL: keeps everything; elsewhere: calls a break |
| ARP | calls a build, then the drop |
| REC | takes what the keys throw into a loop of up to four bars, from the next bar; held: clears it |
| OCT- / OCT+ | the octave of the keys' sounds, from one down to two up |
| Keys | the 16 white keys throw one sound each; a black key held with one turns it into a rhythm (eighths, triplets, climb, fall, scatter...), or, the three at the right end, plays it once: rising to the next bar (RISER), sinking (DOWN), drawn out (LONG) |
| Keys on ECHO | the white keys are sixteen effects while held (repeats, filters, wash, dub, freeze, reverse, tape, riser, stairs, gate); the black keys mute the six parts, fill, half time, gap, kick and bass out, all back |

Every button glows dim; the one whose page shows is lit.

The eight worlds, picked with PRESETS:

- SWAMP RADIO (145): low and muffled, a soft stuttering bass, a loud atmosphere.
- UNDER THE ROOTS (148): deep and long, a thick low bass, a dark swell.
- COLD SIGNAL (152): cold dark psy, hard short sixteenths, a short line creeping in semitones. The one it starts in.
- RUBBER CIRCUS (156): bouncing, a talking line, gurgles, bars of triplets.
- BLACK UNDERTOW (160): heavy, a distorted bass, a long dragging line, big breaks.
- COPPER NERVE (168): tight, a short metallic repeat, staircases, a ride on the eighths.
- GLASS INSECTS (176): bright hi-tech, clean sixteenths, a bright metallic line, staircases flying left and right.
- CHROME SWARM (186): fast and fine, the densest world, almost no atmosphere in the groove, breaks of only four bars.

## Build

```sh
git submodule update --init --recursive
./build.sh --host                     # host simulator (a C compiler is enough)
./test.sh                             # the host simulator, every script in app/tests (or: ./test.sh basic)
./build.sh --web                      # browser emulator (Emscripten)
./serve.sh [port]                     # serve it on http://localhost:8000/
./site.sh X.Y PKG [--push]            # the site (app/build/site) from a release's package; --push: to gh-pages
./build.sh                            # device package (JieLi toolchain + AC79 SDK)
./install.sh                          # device package, then installed over USB-MIDI (--no-build: as built)
```

## Docs for maintainers

- [docs/autoplay-spec.ja.md](docs/autoplay-spec.ja.md): the AUTO PLAY specification (Japanese).
- [LICENSING.md](LICENSING.md): what is under which licence.

## Licence

GPL-3.0-only (see LICENSE). Built on [fm1-base](https://github.com/charlesvestal/fm1-base) (MPL-2.0) and
felucca-bsp. See LICENSING.md.

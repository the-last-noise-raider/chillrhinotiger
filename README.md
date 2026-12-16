# ChillRhinoTiger（癒犀虎）

![ChillRhinoTiger](app/docs/img/screen-logo.png)

A chill version of [RhinoTiger](https://github.com/hacha/rhinotiger), the generative psytrance firmware for the M-VAVE
FM-1 by hacha, changed by the-last-noise-raider. It is unofficial: not made or endorsed by hacha. PSY plays
RhinoTiger's eight worlds, its effects and its echo as they were; the changes are in CHILL, and in how it starts
(and a MIDI clock is followed down to 75 BPM in both modes, RhinoTiger's down to 97).

## What is different from RhinoTiger

- **A chill mode.** GLOBAL's MODE turns between PSY and CHILL. CHILL has nine psy-chill worlds of its own in 21 parts (STILL WATER
  1 and 2 up to SLOW COMET 1 to 3), 76 to 120 BPM. They make one route: it builds up, takes a breather in its second
  half, rises to a climax and comes down again. PRESETS steps through it and AUTO PLAY plays it, leaving parts out to
  fit 30, 60 or 90 minutes. From one part to the next the tempo glides over two bars. A turn of MODE while it plays
  takes two bars too: the old world plays on while the tempo glides to the new world's, then the new world begins.
- **FUNK in CHILL.** MAIN's third knob is FUNK there instead of DARK. 0: rounder, longer, plainer. 50: CHILL as it is.
  Up to 75: a shorter, snappier bass with octave pops and a wah, a wahier line, dorian sounds, a minor ninth chord. Up
  to 100: swing, ghost claps and, in HALF and DUB, short bass pops between the eighths. PSY's DARK is as it was.
- **TEMPO's ring** shows only the range a world can reach (from the slowest it may go to 20 above its own).
- **More grooves in CHILL.** GROOVE's ALGORITHM has six more after DUB: ONE DROP, STEPPER, BROKEN, LAZY, TUMBLE and
  BREATH. And with FILLS on, the kick does not play the same bar for minutes: every fourth bar it varies.
- **Woody percussion in CHILL.** ENV's second page, WOOD: woodblock, log drum, rim, clave, udu and shaker, alone or
  together, with pattern, level, tune and density. Most of CHILL's parts play some by themselves.
- **It starts in STILL WATER 1, paused.** Always in the route's first part (CHILL), whatever world and mode were saved; knobs,
  Lights and Theme come back as saved. After the logo it waits for PLAY (or MIDI start).
- **A light screen in CHILL**, each colour chosen again to read well on it. PSY keeps RhinoTiger's dark one.
- **Effects of its own in CHILL.** On the ECHO page six keys play other effects: 3/16 instead of 1/4T, 3/32 instead of 1/8T, PHASER instead
  of FLANGE, PAN instead of WASH, SPRING instead of RISER, SLOW instead of STAIRS. AUTO PLAY uses them there. With a
  white key held, the third black key throws on 3/32 instead of 1/8T. HALF halves even a groove in half time or dub:
  it stretches it over two bars.
- **You see what is still to come.** A value that waits for the bar, the phrase or the next build shows what you set
  until the music has it: a number coloured, green for a small change and redder the bigger (Mutate, Riff, Swap, Sit
  out, the BREAK and BUILD knobs, the tempo); a word blinking (a world, MODE, the bass's shape, a build's type).
- **SAVE held glides back.** On GLOBAL, the knobs go back to their defaults over one or two bars while it plays,
  landing on a one, instead of all at once. Paused, it turns AUTO PLAY off too, so the worlds bring their own tempos again.
- **Builds that stay relaxed, in CHILL.** Two of its own: DUB (the groove goes on, claps are thrown into the echo and
  pile up, the spring splashes, the drop lands in the tail) and STRIP (a dub desk mutes drums, bass and line by turns,
  then everything comes back). The heavy ones (KICK, TRIPLET, STUTTER, POLY, FAKE, ACID, GATE) and the endings RUSH
  and VOID are not there, the riser is quieter and lower, the drop's crash softer, and the events play on.
- **The kick and the bass into the echo, in CHILL.** Each has a SEND on MIX, as the other parts (at first 0; blank in
  PSY). The echo's 150 Hz high-pass stays: of the bass it is mostly the upper part that comes back.
- **A longer echo in CHILL.** TIME also 1/4 and 3/8; the echo is kept at half the rate there, so it holds twice as long
  and sounds a little warmer.
- **FEEDBACK to 120, in both modes.** Over 95 the echo is held under about -6 dB instead of growing louder; over 100 it
  is crushed too, every repeat again (at 120 about 4 bits, an eighth of the rate): a chiptune's echo.
- **Intros with a voice.** SAVE tapped twice quickly calls an intro: a break gone much deeper, sixteen bars, the
  atmosphere at its own level. Toward its end one spoken clip plays once (a short one is
  filled up with its last words), starting nearly dry and growing stranger through one of six psy treatments. The echo
  of its last word runs down like a tape echo, faster and higher, and is gone at the drop, after a one-bar dub build. Resting, SAVE twice arms the intro for the next PLAY,
  and with voices on the FM-1 the first PLAY after power-on begins with it. The clips are your own, sent over USB with
  `tools/voices.py`; BUILD's K4 picks one, or AUTO. AUTO PLAY begins its sets in one; then one comes between two
  chapters 20 minutes or more after the last, and after 30 minutes at the next break that is not a short one.
- **Its own name.** The logo puts 癒 (to heal, at ease) over RhinoTiger's 犀虎, with CHILL and RHINOTIGER between
  them; the package is `chillrhinotiger.fwsc`, and it shows over USB-MIDI as ChillRhinoTiger FM-1.

The manual, [app/docs/MANUAL.md](app/docs/MANUAL.md), describes all of it (the Japanese manual is RhinoTiger's).

## The worlds

PRESETS picks a world, from the next bar; GLOBAL's MODE picks the set. Each world has its own tempo, root, bass,
percussion, line, sounds, atmosphere and breaks; the knobs work inside it (see the manual's 9.).

**CHILL**: nine worlds in 21 parts, in the route's order (as PRESETS steps through them)

| World | BPM | Root | Character |
| --- | --- | --- | --- |
| STILL WATER 1 | 76 | D | The calmest: a soft bass, the atmosphere all the way up, a flute, few sounds thrown. The world it starts in. |
| STILL WATER 2 | 78 | D | LAZY, a whistle far off, a little shaker. |
| FERN CAVE 1 | 78 | D# | Deep psydub: mostly DUB, a dark bass and dark hats, low sounds, a flute. |
| FERN CAVE 2 | 80 | D# | ONE DROP, a grove of wood, a low wah line. |
| NIGHT BLOOM 1 | 82 | E | Dark psybient: mostly HALF, a line creeping by semitones, low sounds. |
| NIGHT BLOOM 2 | 86 | E | LAZY, a rim, the line an octave up and playing more. |
| CLAY DRUMS 1 | 90 | G | Organic: a woody clap, long shaker-like hats, a ride, gurgling sounds, a sparse bass, a plucked line. |
| CLAY DRUMS 2 | 92 | G | TUMBLE, talking wood (clave and udu), a busier pluck. |
| DUST LANTERN 1 | 94 | F | Downtempo with drive: the roll most of the time, a warm gliding line. |
| DUST LANTERN 2 | 98 | F | BROKEN, claves and shaker, funkier, the line more awake. |
| MOSS TEMPLE 1 | 100 | E | Psybient: a soft round bass, mostly DUB, a wide atmosphere up front. |
| MOSS TEMPLE 2 | 104 | E | STEPPER, a hut's wood, the line out of hiding. |
| SLOW TIDE 1 | 108 | F | Psydub: the bass mostly in HALF, a line that swings like a wah. |
| SLOW TIDE 2 | 110 | F | STEPPER, udu and shaker, funk, the wah line forward, a ride. |
| SLOW TIDE 3 | 110 | F | The breather: BREATH, a flute, the atmosphere back up, no wood. |
| AMBER ORBIT 1 | 116 | F# | Melodic progressive chill: the roll most of the time, HALF and DUB between, a brighter, busier line. |
| AMBER ORBIT 2 | 118 | F# | BROKEN, forest wood, a ride, more funk, the line wider. |
| AMBER ORBIT 3 | 120 | F# | The climax: STEPPER, all the wood, the most funk, a high busy line. |
| SLOW COMET 1 | 106 | F# | The way down begins: TUMBLE, claves, the bright line still playing. |
| SLOW COMET 2 | 96 | F# | LAZY, a whistle, a little rain of wood. |
| SLOW COMET 3 | 86 | F# | Space chill: a bright high line floating with a wah, the atmosphere up, high sounds. |

**PSY**: RhinoTiger's eight, as they were

| World | BPM | Root | Character |
| --- | --- | --- | --- |
| SWAMP RADIO | 145 | F | Low and muffled: a soft stuttering bass, wet clicks, a loud murmuring atmosphere, a rare line. |
| UNDER THE ROOTS | 148 | E | Deep and long: a thick low bass, a growl now and then, sinking sounds, a dark swell. |
| COLD SIGNAL | 152 | F# | Cold dark psy: hard short sixteenths, a short line creeping in semitones, lasers, thin noise. |
| RUBBER CIRCUS | 156 | G | Bouncing: a jumping bass, a talking line, gurgles, sudden turns, triplets and gallops. |
| BLACK UNDERTOW | 160 | E | Heavy: a distorted bass, a long dragging line, groans, big breaks. |
| COPPER NERVE | 168 | F | Tight: a short metallic repeat, staircases, a ride on the eighths, triplets fairly often. |
| GLASS INSECTS | 176 | F# | Bright hi-tech: clean sixteenths, a bright metallic line, staircases left and right, short breaks. |
| CHROME SWARM | 186 | G | Fast and fine: the densest world, detail in the line and the events, always changing, little atmosphere. |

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
| HOME | MAIN: the four macros Energy, Detail, Dark (CHILL: FUNK), Drift; again: GROOVE (Tempo, Root, Fills, Sit out) |
| SEQ | BREAK (Breaks, Length, Gap, Morph); again: BUILD (type, ending, length); again: AUTO (AUTO PLAY, Minutes, Seed, Perform) |
| SEL | KICK (Tune, Drive, Punch, Decay); again: BASS (Bite, Decay, Length, Drive) |
| ENV | PERC (Hats, Open, Clap, Tone); again (CHILL): WOOD (Pattern, Level, Tune, Density); again: EVENTS (Density, Runs, Pitch, Spread) |
| LFO | LINE (Bite, Decay, Length, Drive); again: LINE SEQ (on AUTO: Riff, Swap, Density, Mutate; the sparse line and the riff have knobs of their own); again: LINE 2 (Mode, Level, Octave, Density); again: ATMOS (Colour, Air, Motion, Depth). Held on LINE, LINE SEQ or LINE 2: the phrase is drawn anew |
| EDIT | MIX: a part's Level, Send and Mute (the kick's and the bass's Send: CHILL only) |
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

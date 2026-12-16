/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 hacha */
/* RhinoTiger's engine (psy.h): the kick, the rolling FM bass, the percussion, the events (events.c) and an echo.
 *
 * The grid: 24 ticks a beat, so that both the sixteenth (6 ticks) and the sixteenth triplet (4) fall on it. The kick
 * is on a beat's first tick; the bass fills the beat's other sixteenths (K-B-B-B) or its other triplet sixteenths
 * (K-b-b-b-b-b). The two never sound at once: the kick is over before the bass's first note, the bass does not start
 * before it. No side-chain, only places.
 *
 * The percussion: closed hats on the sixteenths (the offbeat eighth left to the open hat), a clap on 2 and 4, a ride
 * on the eighths in some worlds. They come in over the first bars (hats, then the open hat, the clap, the ride) and
 * now and then one sits out a phrase (8 bars). A fill's beat (the bass resting) is a clap roll.
 *
 * The macros (MAIN) lean several things at once, each from its middle (50: the world as it is):
 *   Energy   the events' density, the hats' weak sixteenths, how often a part sits out
 *   Detail   the events' runs (how often, how long, sixteenths or 32nds), the hats' 32nd flams
 *   Dark     the events' families (low and middle against high) and notes (seconds and tritones against fifths
 *            and octaves), the bass's brightness
 *            (CHILL: this knob is FUNK, below; Dark stays in its middle there)
 *   Drift    how much of the events' loop changes as a phrase begins, how far the bass slowly opens and closes, how
 *            often a break comes on its own
 *
 * FUNK (CHILL's, on Dark's knob), by the world heard. Under 50: rounder (the bass's and the hats' tops, its bite, the
 * line's), longer (the bass's and the line's notes), plainer (fifths and octaves, fewer runs). 50: the world as it is,
 * sample for sample. 50..75 the tone and the notes: the bass shorter and snappier with octave pops and an auto-wah, the
 * line wahier, the events in dorian, the atmos's chord a minor ninth (from 63). 75..100 the time: swing (an eighth's
 * first sixteenth longer: the clock warped, tick_at), ghost claps and accented off sixteenths, and in HALF and DUB
 * (on the eighths, which swing does not move) a few octave pops on odd sixteenths. Its dice are hashes, never rnd():
 * the music's own are as at 50.
 *
 * The sections (psy.h): the groove; a break, the kick, the bass and the percussion out, the atmos up and the events
 * fewer; its build, a clap roll quickening (quarters, eighths, sixteenths, and an ending: the last beat silent, a
 * breath, or another) under a noise rising, over BUILD's bars (4 unless moved); the drop, on a bar's first beat: a crash, the phrases counted from
 * it, the events' loop drawn anew, and the bass a shade other (another of its colours: its ratio, its bite). A cue
 * (SAVE) acts as the next bar begins; a break on its own comes as a 32-bar block begins (how likely: Drift and
 * BREAKS), GAP bars after the last drop at least, and lasts BREAK's bars or the world's (then builds and drops on its
 * own); a cued one waits for a build's cue. CHILL's builds are its own, relaxed and dubby (psy.h: ps_build_ok; DUB,
 * STRIP; a quieter riser and crash, the events on).
 *
 * The atmos: a held chord of three notes over the root (fifths and the octave; at high Dark a second and a tritone),
 * each a little apart left and right and lightly frequency-modulated, and a band of noise wandering (Air). Quiet under
 * the groove as the world has it, up in a break, back down after the drop.
 *
 * Memory (the device's pool, 336 KB): the template's 68 KB, the echo's 104 KB, the effects' buffer 140 KB (fx.c), the
 * events' 4 KB, CHILL's SPRING 3.7 KB (fx.c): about 16 KB left. What changes slowly is worked out as a block begins (coefs()), not every sample. */
#define TPB PS_TPB                     /* ticks a beat */
#define TPBAR (4u * TPB)
#include "psy.h"
#include "fastmath.h"
#include "plat.h"                     /* PLAT_POOL: the big buffers in the pool on the device */

#define NTURN 5u                       /* the bass's turns (TURN) */

typedef struct {
    const char *name;
    float bpm;
    int root;                          /* MIDI note of the bass (and the kick's tuning) */
    /* the bass: K-B-B-B, and now and then a phrase of another shape (a gallop, K-.-B-B, may sit better, a little more
     * of it; an offbeat, K-.-B-., too); triplets one bar only, a touch (the user: "there may be some, but rare"; a
     * phrase of them, too much). How often each comes, counted: tools/stats.c */
    uint8_t trip;                      /* % of phrases with a bar of sixteenth triplets (K-b-b-b-b-b): its 4th or 8th */
    uint8_t gallop, off;               /* % of phrases in a gallop, an offbeat */
    uint8_t half, dub;                 /* % of phrases in HALF, in DUB (the chill worlds'); the most of these two (over
                                        * the roll's share) is a drop's first phrase too */
    uint8_t bk[PS_NBUILD - 1];         /* the builds' leaning (AUTO): ROLL, KICK, FILTER, TRIPLET, STUTTER, POLY, SINK,
                                        * FAKE, HALF, ACID, STAIRS, GATE, DUB, STRIP, out of their sum (PSY's
                                        * worlds: no DUB, no STRIP; CHILL's: none of the heavy ones) */
    uint8_t turn;                      /* % of phrases whose end the bass turns (leaves the root for a few notes) */
    uint8_t tk[NTURN];                 /* the turns' leaning: STEP, FALL, CLIMB, FIFTH, JUMP (TURN), out of their sum */
    uint8_t skip, jump;                /* % of notes resting (a stutter), jumping (an octave or a fifth up) */
    float ratio;                       /* the bass's modulator to carrier */
    float index, index_ms;             /* the modulation at the note's start, and how fast it falls (ms to 1/e) */
    float floor;                       /* the modulation it falls to */
    float gate;                        /* the note's length, of its step */
    float drive;
    float kick_len;                    /* the kick's length, of the bass's step */
    float kick_bright;                 /* its punch and click, of Punch's */
    /* the percussion */
    float hat_ms, open_ms;             /* the closed and the open hat's decay (ms to 1/e) */
    float hat_hp;                      /* the hats' high-pass, 0..1 (higher: thinner) */
    float clap_hz;                     /* the clap's band */
    uint8_t ride;                      /* a ride on the eighths */
    /* the events (events.c) */
    uint8_t ev_density;                /* recipes in the 4-bar loop */
    uint8_t ev_low, ev_mid;            /* % of them low (dive, growl) and middle (zap, gurgle); the rest high */
    uint8_t ev_runs;                   /* % of them runs */
    /* the atmos and the sections */
    float atmos;                       /* the atmos under the groove, of its level in a break */
    uint8_t brk;                       /* a break's bars when it comes on its own */
    /* the line (line.c) */
    float line;                        /* the share of phrases it plays (0: none) */
    float line_dens;                   /* its steps on, of the most */
    int8_t line_oct;                   /* its register over the root, semitones */
    uint8_t line_range;                /* how far its notes go up, semitones */
    uint8_t line_chrom, line_slide;    /* % of steps creeping a semitone, sliding to the next */
    float line_ratio, line_index, line_ms;   /* its FM: ratio, the modulation and its fall (ms to 1/e) */
    float line_gate;                   /* its notes' length, of their step */
    float line_wah;                    /* the modulation swinging with the note, 0..1 */
    uint8_t line_type;                 /* the type it plays by itself (0: its own FM voice; a chill world's FLUTE or WHISTLE) */
    uint8_t wood, wood_level;          /* a chill world's own woody percussion (P_WOOD_PATTERN's value; 0 none), its level */
    uint8_t groove, gpct;              /* a chill part's own groove (s.pat PAT_CHILL0..; 0 none), % of phrases in it */
    int8_t funk;                       /* ... and how much funkier than FUNK's knob says (in the knob's steps) */
    uint8_t vg;                        /* its voice group: the bank's clips it speaks first (vox.c). CHILL: 0 deep and
                                        * dark, 1 space and width, 2 earthy, 3 moving; PSY: 4 deep and heavy, 5 cold and
                                        * tight, 6 bouncing and bright */
} world_t;

/* the eight worlds, slow and wet to fast and fine (notes/psytrance.md 6), then the chill ones: nine as they came, then
 * the further parts of them. Only ever added to (a world's number is kept in the settings); the order a chill world
 * comes in is ROUTE's, below */
static const world_t W[PS_NWORLD] = {
    /* low and muffled, a soft stuttering bass, wet clicks, a thick murmur */
    {.name = "SWAMP RADIO", .vg = 4, .bpm = 145, .root = 29, .gallop = 20, .off = 15, .bk = {25, 15, 30, 5, 10, 5, 10, 10, 15, 15, 5, 5}, .skip = 9,
     .turn = 35, .tk = {40, 30, 10, 10, 10},
     .ratio = 1.0f, .index = 1.8f, .index_ms = 22, .floor = 0.2f, .gate = 0.82f, .drive = 1.1f, .kick_len = 1.0f, .kick_bright = 0.5f,
     .hat_ms = 18, .open_ms = 70, .hat_hp = 0.70f, .clap_hz = 900,
     .ev_density = 6, .ev_low = 35, .ev_mid = 45, .ev_runs = 10, .atmos = 0.8f, .brk = 16,
     .line = 0.1f, .line_dens = 0.25f, .line_oct = 24, .line_range = 7, .line_chrom = 30, .line_slide = 30,
     .line_ratio = 1.0f, .line_index = 1.5f, .line_ms = 60, .line_gate = 0.6f, .line_wah = 0.3f},
    /* deep and long, a thick low bass, a growl now and then, sinking sounds, a dark swell; long breaks */
    {.name = "UNDER THE ROOTS", .vg = 4, .bpm = 148, .root = 28, .gallop = 15, .off = 15, .bk = {25, 15, 30, 5, 10, 5, 10, 10, 15, 15, 5, 5},
     .turn = 40, .tk = {40, 40, 15, 0, 5},
     .ratio = 0.5f, .index = 2.6f, .index_ms = 18, .floor = 0.3f, .gate = 0.8f, .drive = 1.5f, .kick_len = 1.0f, .kick_bright = 0.7f,
     .hat_ms = 14, .open_ms = 60, .hat_hp = 0.78f, .clap_hz = 1000,
     .ev_density = 4, .ev_low = 55, .ev_mid = 30, .ev_runs = 10, .atmos = 0.55f, .brk = 24,
     .line = 0.35f, .line_dens = 0.3f, .line_oct = 12, .line_range = 5, .line_chrom = 50, .line_slide = 50,
     .line_ratio = 1.5f, .line_index = 3.0f, .line_ms = 120, .line_gate = 0.9f, .line_wah = 0.2f},
    /* cold dark psy: hard, short sixteenths, a short phrase creeping in semitones, lasers, a thin band of noise */
    {.name = "COLD SIGNAL", .vg = 5, .bpm = 152, .root = 30, .gallop = 15, .off = 10, .bk = {25, 25, 20, 5, 10, 10, 5, 10, 10, 10, 10, 10},
     .turn = 50, .tk = {45, 35, 15, 0, 5},
     .ratio = 1.0f, .index = 3.2f, .index_ms = 14, .floor = 0.35f, .gate = 0.72f, .drive = 1.6f, .kick_len = 0.95f, .kick_bright = 1.0f,
     .hat_ms = 14, .open_ms = 55, .hat_hp = 0.80f, .clap_hz = 1100,
     .ev_density = 5, .ev_low = 30, .ev_mid = 55, .ev_runs = 15, .atmos = 0.2f, .brk = 16,
     .line = 0.6f, .line_dens = 0.35f, .line_oct = 24, .line_range = 4, .line_chrom = 70, .line_slide = 10,
     .line_ratio = 3.0f, .line_index = 2.5f, .line_ms = 25, .line_gate = 0.45f},
    /* bouncing: the bass jumps now and then, a talking FM line, gurgles; sudden turns */
    {.name = "RUBBER CIRCUS", .vg = 6, .bpm = 156, .root = 31, .trip = 25, .gallop = 25, .off = 10, .bk = {20, 20, 15, 20, 10, 15, 5, 10, 10, 15, 15, 10}, .jump = 12,
     .turn = 65, .tk = {10, 10, 25, 25, 30},
     .ratio = 1.0f, .index = 3.0f, .index_ms = 16, .floor = 0.3f, .gate = 0.6f, .drive = 1.4f, .kick_len = 0.9f, .kick_bright = 1.2f,
     .hat_ms = 12, .open_ms = 50, .hat_hp = 0.82f, .clap_hz = 1300,
     .ev_density = 7, .ev_low = 20, .ev_mid = 60, .ev_runs = 20, .atmos = 0.1f, .brk = 8,
     .line = 0.7f, .line_dens = 0.45f, .line_oct = 24, .line_range = 9, .line_chrom = 20, .line_slide = 35,
     .line_ratio = 1.0f, .line_index = 4.0f, .line_ms = 40, .line_gate = 0.6f, .line_wah = 0.8f},
    /* heavy, a distorted bass, a long dragging phrase, groans; big breaks */
    {.name = "BLACK UNDERTOW", .vg = 4, .bpm = 160, .root = 28, .gallop = 15, .off = 10, .bk = {25, 25, 20, 5, 10, 5, 10, 10, 15, 15, 5, 10},
     .turn = 45, .tk = {35, 45, 15, 5, 0},
     .ratio = 1.0f, .index = 3.6f, .index_ms = 20, .floor = 0.45f, .gate = 0.75f, .drive = 2.2f, .kick_len = 1.0f, .kick_bright = 1.1f,
     .hat_ms = 14, .open_ms = 55, .hat_hp = 0.78f, .clap_hz = 1000,
     .ev_density = 9, .ev_low = 50, .ev_mid = 35, .ev_runs = 15, .atmos = 0.25f, .brk = 16,
     .line = 0.6f, .line_dens = 0.25f, .line_oct = 12, .line_range = 6, .line_chrom = 50, .line_slide = 60,
     .line_ratio = 2.0f, .line_index = 3.5f, .line_ms = 200, .line_gate = 1.0f, .line_wah = 0.1f},
    /* tight, a short metallic repeat, the staircases begin; now and then a bar of triplets */
    {.name = "COPPER NERVE", .vg = 5, .bpm = 168, .root = 29, .trip = 40, .gallop = 15, .off = 5, .bk = {20, 20, 15, 20, 10, 15, 5, 10, 5, 15, 10, 15},
     .turn = 55, .tk = {25, 25, 20, 15, 15},
     .ratio = 2.0f, .index = 2.8f, .index_ms = 11, .floor = 0.3f, .gate = 0.72f, .drive = 1.5f, .kick_len = 0.93f, .kick_bright = 1.1f,
     .hat_ms = 11, .open_ms = 45, .hat_hp = 0.85f, .clap_hz = 1300, .ride = 1,
     .ev_density = 8, .ev_low = 20, .ev_mid = 45, .ev_runs = 30, .atmos = 0.1f, .brk = 8,
     .line = 0.7f, .line_dens = 0.4f, .line_oct = 36, .line_range = 5, .line_chrom = 30, .line_slide = 5,
     .line_ratio = 3.5f, .line_index = 2.5f, .line_ms = 18, .line_gate = 0.5f},
    /* bright hi-tech: clean sixteenths, a bright metallic lead, staircases flying left and right; short breaks */
    {.name = "GLASS INSECTS", .vg = 6, .bpm = 176, .root = 30, .gallop = 10, .off = 5, .bk = {20, 25, 10, 20, 15, 10, 5, 10, 5, 10, 15, 15},
     .turn = 60, .tk = {10, 15, 20, 25, 30},
     .ratio = 2.0f, .index = 2.4f, .index_ms = 9, .floor = 0.25f, .gate = 0.76f, .drive = 1.3f, .kick_len = 0.92f, .kick_bright = 1.2f,
     .hat_ms = 10, .open_ms = 40, .hat_hp = 0.88f, .clap_hz = 1500, .ride = 1,
     .ev_density = 9, .ev_low = 10, .ev_mid = 40, .ev_runs = 35, .atmos = 0.05f, .brk = 8,
     .line = 0.6f, .line_dens = 0.4f, .line_oct = 36, .line_range = 12, .line_slide = 15,
     .line_ratio = 2.0f, .line_index = 2.0f, .line_ms = 30, .line_gate = 0.6f},
    /* fast and fine: the detail in the line's fragments and the events, the densest; changing all the time */
    {.name = "CHROME SWARM", .vg = 5, .bpm = 186, .root = 31, .gallop = 5, .off = 5, .bk = {20, 25, 5, 20, 15, 10, 5, 10, 5, 10, 15, 20},
     .turn = 65, .tk = {15, 15, 20, 20, 30},
     .ratio = 2.0f, .index = 2.2f, .index_ms = 8, .floor = 0.25f, .gate = 0.7f, .drive = 1.3f, .kick_len = 0.9f, .kick_bright = 1.3f,
     .hat_ms = 8, .open_ms = 35, .hat_hp = 0.90f, .clap_hz = 1700, .ride = 1,
     .ev_density = 14, .ev_low = 10, .ev_mid = 35, .ev_runs = 50, .brk = 4,
     .line = 0.8f, .line_dens = 0.55f, .line_oct = 36, .line_range = 12, .line_chrom = 20,
     .line_ratio = 3.0f, .line_index = 2.2f, .line_ms = 12, .line_gate = 0.4f},
    /* (chill: MODE CHILL, PS_WORLD_CHILL0..) psybient: slow and deep, a soft round bass mostly in DUB, the atmos up
     * front, few sounds thrown; long breaks */
    {.name = "MOSS TEMPLE 1", .wood = 8, .wood_level = 30, .vg = 1, .bpm = 100, .root = 28, .half = 25, .dub = 60, .bk = {5, 0, 20, 0, 0, 0, 5, 0, 15, 0, 5, 0, 30, 25},
     .turn = 25, .tk = {40, 30, 10, 10, 10},
     .ratio = 0.5f, .index = 1.4f, .index_ms = 30, .floor = 0.15f, .gate = 0.85f, .drive = 1.0f, .kick_len = 1.0f, .kick_bright = 0.4f,
     .hat_ms = 20, .open_ms = 80, .hat_hp = 0.62f, .clap_hz = 800,
     .ev_density = 3, .ev_low = 45, .ev_mid = 45, .ev_runs = 5, .atmos = 0.9f, .brk = 16,
     .line = 0.2f, .line_dens = 0.2f, .line_oct = 24, .line_range = 7, .line_chrom = 10, .line_slide = 50,
     .line_ratio = 1.0f, .line_index = 1.2f, .line_ms = 150, .line_gate = 0.9f, .line_wah = 0.2f},
    /* psydub: the bass mostly in HALF, a little stutter, a line swinging like a wah */
    {.name = "SLOW TIDE 1", .vg = 3, .bpm = 108, .root = 29, .half = 60, .dub = 25, .bk = {5, 0, 20, 0, 0, 0, 5, 0, 20, 0, 5, 0, 25, 25}, .skip = 5,
     .turn = 30, .tk = {35, 35, 15, 10, 5},
     .ratio = 1.0f, .index = 2.0f, .index_ms = 28, .floor = 0.25f, .gate = 0.9f, .drive = 1.3f, .kick_len = 1.0f, .kick_bright = 0.6f,
     .hat_ms = 16, .open_ms = 70, .hat_hp = 0.66f, .clap_hz = 900,
     .ev_density = 4, .ev_low = 40, .ev_mid = 45, .ev_runs = 15, .atmos = 0.6f, .brk = 16,
     .line = 0.4f, .line_dens = 0.25f, .line_oct = 12, .line_range = 6, .line_chrom = 30, .line_slide = 40,
     .line_ratio = 1.0f, .line_index = 2.5f, .line_ms = 120, .line_gate = 0.8f, .line_wah = 0.6f},
    /* melodic progressive chill: the roll most of the time, HALF and DUB between, a brighter line playing more */
    {.name = "AMBER ORBIT 1", .vg = 3, .bpm = 116, .root = 30, .half = 25, .dub = 20, .bk = {5, 0, 20, 0, 0, 0, 5, 0, 10, 0, 10, 0, 25, 25},
     .turn = 40, .tk = {30, 30, 20, 10, 10},
     .ratio = 1.0f, .index = 2.4f, .index_ms = 18, .floor = 0.25f, .gate = 0.78f, .drive = 1.2f, .kick_len = 1.0f, .kick_bright = 0.8f,
     .hat_ms = 14, .open_ms = 60, .hat_hp = 0.70f, .clap_hz = 1000,
     .ev_density = 4, .ev_low = 25, .ev_mid = 50, .ev_runs = 15, .atmos = 0.4f, .brk = 8,
     .line = 0.6f, .line_dens = 0.35f, .line_oct = 24, .line_range = 9, .line_chrom = 10, .line_slide = 25,
     .line_ratio = 2.0f, .line_index = 2.0f, .line_ms = 60, .line_gate = 0.7f, .line_wah = 0.3f},
    /* the calmest: the kick as ever, a soft bass, the atmos all the way up, hardly a line, few sounds thrown */
    {.name = "STILL WATER 1", .vg = 0, .bpm = 76, .root = 26, .half = 30, .dub = 20, .bk = {5, 0, 20, 0, 0, 0, 10, 0, 15, 0, 5, 0, 30, 20},
     .turn = 15, .tk = {50, 30, 10, 10, 0},
     .ratio = 0.5f, .index = 1.0f, .index_ms = 35, .floor = 0.1f, .gate = 0.85f, .drive = 0.9f, .kick_len = 1.0f, .kick_bright = 0.3f,
     .hat_ms = 18, .open_ms = 90, .hat_hp = 0.64f, .clap_hz = 750,
     .ev_density = 2, .ev_low = 40, .ev_mid = 40, .ev_runs = 0, .atmos = 1.0f, .brk = 16,
     .line = 0.1f, .line_dens = 0.15f, .line_oct = 24, .line_range = 5, .line_chrom = 0, .line_slide = 60,
     .line_ratio = 1.0f, .line_index = 0.8f, .line_ms = 200, .line_gate = 0.95f, .line_wah = 0.1f, .line_type = PS_LINE_FLUTE},
    /* deep psydub: mostly DUB, a dark bass and dark hats, the sounds thrown low, a rare low line */
    {.name = "FERN CAVE 1", .wood = 3, .wood_level = 35, .vg = 0, .bpm = 78, .root = 27, .half = 20, .dub = 55, .bk = {5, 0, 20, 0, 0, 0, 10, 0, 15, 0, 5, 0, 30, 20}, .skip = 5,
     .turn = 25, .tk = {35, 40, 5, 15, 5},
     .ratio = 0.5f, .index = 1.6f, .index_ms = 40, .floor = 0.2f, .gate = 0.9f, .drive = 1.2f, .kick_len = 1.0f, .kick_bright = 0.35f,
     .hat_ms = 22, .open_ms = 90, .hat_hp = 0.58f, .clap_hz = 700,
     .ev_density = 3, .ev_low = 60, .ev_mid = 30, .ev_runs = 5, .atmos = 0.7f, .brk = 16,
     .line = 0.2f, .line_dens = 0.2f, .line_oct = 12, .line_range = 5, .line_chrom = 20, .line_slide = 50,
     .line_ratio = 1.0f, .line_index = 2.0f, .line_ms = 140, .line_gate = 0.85f, .line_wah = 0.5f, .line_type = PS_LINE_FLUTE},
    /* dark psybient: mostly HALF, a line creeping by semitones, the sounds thrown low */
    {.name = "NIGHT BLOOM 1", .vg = 0, .bpm = 82, .root = 28, .half = 50, .dub = 20, .bk = {5, 0, 15, 0, 0, 0, 10, 0, 20, 0, 5, 0, 30, 20},
     .turn = 30, .tk = {30, 45, 10, 5, 10},
     .ratio = 0.5f, .index = 1.8f, .index_ms = 32, .floor = 0.2f, .gate = 0.85f, .drive = 1.1f, .kick_len = 1.0f, .kick_bright = 0.45f,
     .hat_ms = 16, .open_ms = 75, .hat_hp = 0.62f, .clap_hz = 850,
     .ev_density = 3, .ev_low = 55, .ev_mid = 35, .ev_runs = 10, .atmos = 0.8f, .brk = 16,
     .line = 0.4f, .line_dens = 0.25f, .line_oct = 12, .line_range = 6, .line_chrom = 45, .line_slide = 40,
     .line_ratio = 1.5f, .line_index = 1.8f, .line_ms = 110, .line_gate = 0.8f, .line_wah = 0.3f},
    /* space chill: a bright high line floating with a wah, the atmos up, more of the high sounds thrown */
    {.name = "SLOW COMET 3", .vg = 1, .bpm = 86, .root = 30, .half = 25, .dub = 25, .bk = {5, 0, 20, 0, 0, 0, 10, 0, 15, 0, 10, 0, 25, 20},
     .turn = 30, .tk = {30, 25, 25, 15, 5},
     .ratio = 1.0f, .index = 1.6f, .index_ms = 25, .floor = 0.2f, .gate = 0.8f, .drive = 1.0f, .kick_len = 1.0f, .kick_bright = 0.5f,
     .hat_ms = 14, .open_ms = 70, .hat_hp = 0.70f, .clap_hz = 1000,
     .ev_density = 4, .ev_low = 20, .ev_mid = 35, .ev_runs = 10, .atmos = 0.85f, .brk = 16,
     .line = 0.6f, .line_dens = 0.25f, .line_oct = 36, .line_range = 9, .line_chrom = 5, .line_slide = 50,
     .line_ratio = 2.0f, .line_index = 1.4f, .line_ms = 180, .line_gate = 0.9f, .line_wah = 0.6f},
    /* organic: a woody clap, long hats like shakers, the ride, gurgling sounds thrown, a sparse bass, a plucked line */
    {.name = "CLAY DRUMS 1", .wood = 9, .wood_level = 35, .vg = 2, .bpm = 90, .root = 31, .half = 30, .dub = 15, .bk = {10, 0, 20, 0, 0, 0, 5, 0, 15, 0, 5, 0, 20, 30}, .skip = 15,
     .turn = 30, .tk = {35, 30, 15, 15, 5},
     .ratio = 1.0f, .index = 1.8f, .index_ms = 22, .floor = 0.2f, .gate = 0.7f, .drive = 1.1f, .kick_len = 1.0f, .kick_bright = 0.6f,
     .hat_ms = 30, .open_ms = 60, .hat_hp = 0.60f, .clap_hz = 650, .ride = 1,
     .ev_density = 4, .ev_low = 30, .ev_mid = 60, .ev_runs = 10, .atmos = 0.5f, .brk = 8,
     .line = 0.35f, .line_dens = 0.25f, .line_oct = 24, .line_range = 7, .line_chrom = 10, .line_slide = 20,
     .line_ratio = 3.0f, .line_index = 1.5f, .line_ms = 30, .line_gate = 0.5f, .line_wah = 0.1f},
    /* downtempo with drive: the roll most of the time, a warm gliding line */
    {.name = "DUST LANTERN 1", .vg = 2, .bpm = 94, .root = 29, .half = 30, .dub = 10, .bk = {10, 0, 20, 0, 0, 0, 5, 0, 15, 0, 5, 0, 20, 30},
     .turn = 40, .tk = {30, 30, 20, 10, 10},
     .ratio = 1.0f, .index = 2.2f, .index_ms = 20, .floor = 0.25f, .gate = 0.8f, .drive = 1.25f, .kick_len = 1.0f, .kick_bright = 0.7f,
     .hat_ms = 15, .open_ms = 65, .hat_hp = 0.68f, .clap_hz = 950,
     .ev_density = 4, .ev_low = 30, .ev_mid = 50, .ev_runs = 10, .atmos = 0.45f, .brk = 8,
     .line = 0.55f, .line_dens = 0.3f, .line_oct = 24, .line_range = 8, .line_chrom = 10, .line_slide = 55,
     .line_ratio = 1.0f, .line_index = 1.6f, .line_ms = 90, .line_gate = 0.85f, .line_wah = 0.25f},
    /* (the further parts: each its world's key and voice, another groove, density, line or wood. Appended; where they
     * come is ROUTE's) */
    /* STILL WATER 2: lazy, a whistle far off, a little shaker */
    {.name = "STILL WATER 2", .wood = 7, .wood_level = 20, .groove = 9, .gpct = 55, .vg = 0, .bpm = 78, .root = 26, .half = 15, .dub = 15, .bk = {5, 0, 20, 0, 0, 0, 10, 0, 10, 0, 5, 0, 35, 20},
     .turn = 15, .tk = {50, 30, 10, 10, 0},
     .ratio = 0.5f, .index = 1.1f, .index_ms = 35, .floor = 0.1f, .gate = 0.85f, .drive = 0.9f, .kick_len = 1.0f, .kick_bright = 0.32f,
     .hat_ms = 16, .open_ms = 85, .hat_hp = 0.66f, .clap_hz = 780,
     .ev_density = 2, .ev_low = 25, .ev_mid = 45, .ev_runs = 0, .atmos = 0.95f, .brk = 16,
     .line = 0.3f, .line_dens = 0.18f, .line_oct = 24, .line_range = 7, .line_chrom = 0, .line_slide = 60,
     .line_ratio = 1.0f, .line_index = 0.8f, .line_ms = 200, .line_gate = 0.95f, .line_wah = 0.1f, .line_type = PS_LINE_WHISTLE},
    /* FERN CAVE 2: one drop, a grove of wood, a low wah line in the flute's place */
    {.name = "FERN CAVE 2", .wood = 11, .wood_level = 38, .groove = 6, .gpct = 60, .vg = 0, .bpm = 80, .root = 27, .half = 10, .dub = 25, .bk = {5, 0, 20, 0, 0, 0, 10, 0, 10, 0, 5, 0, 25, 35}, .skip = 5,
     .turn = 30, .tk = {35, 40, 5, 15, 5},
     .ratio = 0.5f, .index = 1.8f, .index_ms = 36, .floor = 0.2f, .gate = 0.88f, .drive = 1.25f, .kick_len = 1.0f, .kick_bright = 0.42f,
     .hat_ms = 18, .open_ms = 80, .hat_hp = 0.60f, .clap_hz = 720,
     .ev_density = 4, .ev_low = 55, .ev_mid = 35, .ev_runs = 10, .atmos = 0.55f, .brk = 16,
     .line = 0.4f, .line_dens = 0.28f, .line_oct = 12, .line_range = 7, .line_chrom = 25, .line_slide = 45,
     .line_ratio = 1.0f, .line_index = 2.4f, .line_ms = 120, .line_gate = 0.75f, .line_wah = 0.7f},
    /* NIGHT BLOOM 2: lazy, a rim, the line up an octave and playing more */
    {.name = "NIGHT BLOOM 2", .wood = 4, .wood_level = 28, .groove = 9, .gpct = 60, .funk = 6, .vg = 0, .bpm = 86, .root = 28, .half = 20, .dub = 15, .bk = {5, 0, 15, 0, 0, 0, 10, 0, 15, 0, 5, 0, 25, 30},
     .turn = 35, .tk = {30, 45, 10, 5, 10},
     .ratio = 0.5f, .index = 2.0f, .index_ms = 28, .floor = 0.22f, .gate = 0.8f, .drive = 1.15f, .kick_len = 1.0f, .kick_bright = 0.52f,
     .hat_ms = 13, .open_ms = 65, .hat_hp = 0.66f, .clap_hz = 900,
     .ev_density = 4, .ev_low = 40, .ev_mid = 45, .ev_runs = 15, .atmos = 0.6f, .brk = 16,
     .line = 0.55f, .line_dens = 0.33f, .line_oct = 24, .line_range = 8, .line_chrom = 30, .line_slide = 30,
     .line_ratio = 1.5f, .line_index = 2.0f, .line_ms = 80, .line_gate = 0.65f, .line_wah = 0.4f},
    /* CLAY DRUMS 2: tumbling, the log drums talking, a busier pluck */
    {.name = "CLAY DRUMS 2", .wood = 13, .wood_level = 44, .groove = 10, .gpct = 60, .funk = 8, .vg = 2, .bpm = 92, .root = 31, .half = 15, .dub = 10, .bk = {10, 0, 20, 0, 0, 0, 5, 0, 10, 0, 10, 0, 15, 35}, .skip = 10,
     .turn = 40, .tk = {25, 25, 20, 20, 10},
     .ratio = 1.0f, .index = 2.1f, .index_ms = 19, .floor = 0.22f, .gate = 0.66f, .drive = 1.2f, .kick_len = 1.0f, .kick_bright = 0.72f,
     .hat_ms = 24, .open_ms = 55, .hat_hp = 0.64f, .clap_hz = 720, .ride = 1,
     .ev_density = 5, .ev_low = 25, .ev_mid = 60, .ev_runs = 20, .atmos = 0.35f, .brk = 8,
     .line = 0.5f, .line_dens = 0.38f, .line_oct = 24, .line_range = 9, .line_chrom = 10, .line_slide = 15,
     .line_ratio = 3.0f, .line_index = 1.9f, .line_ms = 25, .line_gate = 0.45f, .line_wah = 0.2f},
    /* DUST LANTERN 2: a breakbeat, claves, funkier, the line more awake */
    {.name = "DUST LANTERN 2", .wood = 10, .wood_level = 32, .groove = 8, .gpct = 55, .funk = 14, .vg = 2, .bpm = 98, .root = 29, .half = 15, .dub = 10, .bk = {10, 0, 25, 0, 0, 0, 5, 0, 10, 0, 15, 0, 15, 30},
     .turn = 50, .tk = {20, 25, 25, 15, 15},
     .ratio = 1.0f, .index = 2.5f, .index_ms = 17, .floor = 0.28f, .gate = 0.72f, .drive = 1.35f, .kick_len = 1.0f, .kick_bright = 0.82f,
     .hat_ms = 12, .open_ms = 55, .hat_hp = 0.72f, .clap_hz = 1050, .ride = 1,
     .ev_density = 5, .ev_low = 25, .ev_mid = 50, .ev_runs = 20, .atmos = 0.3f, .brk = 8,
     .line = 0.7f, .line_dens = 0.4f, .line_oct = 24, .line_range = 10, .line_chrom = 15, .line_slide = 40,
     .line_ratio = 1.0f, .line_index = 2.2f, .line_ms = 60, .line_gate = 0.7f, .line_wah = 0.4f},
    /* MOSS TEMPLE 2: the temple stepping, four kicks under it, a hut's wood, the line out of hiding */
    {.name = "MOSS TEMPLE 2", .wood = 14, .wood_level = 35, .groove = 7, .gpct = 60, .funk = 10, .vg = 1, .bpm = 104, .root = 28, .half = 10, .dub = 25, .bk = {5, 0, 25, 0, 0, 0, 5, 0, 10, 0, 10, 0, 35, 15},
     .turn = 35, .tk = {35, 25, 20, 10, 10},
     .ratio = 0.5f, .index = 1.9f, .index_ms = 24, .floor = 0.2f, .gate = 0.78f, .drive = 1.2f, .kick_len = 1.0f, .kick_bright = 0.62f,
     .hat_ms = 15, .open_ms = 65, .hat_hp = 0.68f, .clap_hz = 900,
     .ev_density = 4, .ev_low = 35, .ev_mid = 50, .ev_runs = 15, .atmos = 0.6f, .brk = 16,
     .line = 0.5f, .line_dens = 0.3f, .line_oct = 24, .line_range = 9, .line_chrom = 10, .line_slide = 35,
     .line_ratio = 1.0f, .line_index = 1.8f, .line_ms = 90, .line_gate = 0.7f, .line_wah = 0.4f},
    /* SLOW TIDE 2: the tide in: a stepper, clay under it, funk, the wah line forward */
    {.name = "SLOW TIDE 2", .wood = 9, .wood_level = 35, .groove = 7, .gpct = 65, .funk = 18, .vg = 3, .bpm = 110, .root = 29, .half = 15, .dub = 15, .bk = {10, 0, 25, 0, 0, 0, 5, 0, 10, 0, 15, 0, 25, 10},
     .turn = 45, .tk = {30, 30, 20, 10, 10},
     .ratio = 1.0f, .index = 2.5f, .index_ms = 20, .floor = 0.28f, .gate = 0.8f, .drive = 1.4f, .kick_len = 1.0f, .kick_bright = 0.82f,
     .hat_ms = 13, .open_ms = 58, .hat_hp = 0.70f, .clap_hz = 1000, .ride = 1,
     .ev_density = 5, .ev_low = 30, .ev_mid = 50, .ev_runs = 20, .atmos = 0.35f, .brk = 8,
     .line = 0.65f, .line_dens = 0.38f, .line_oct = 24, .line_range = 8, .line_chrom = 25, .line_slide = 35,
     .line_ratio = 1.0f, .line_index = 2.8f, .line_ms = 85, .line_gate = 0.7f, .line_wah = 0.8f},
    /* SLOW TIDE 3, the breather: the same tide at rest: one kick a bar, the flute, the atmos back up, no wood */
    {.name = "SLOW TIDE 3", .groove = 11, .gpct = 65, .funk = -15, .vg = 3, .bpm = 110, .root = 29, .half = 20, .dub = 15, .bk = {5, 0, 20, 0, 0, 0, 15, 0, 15, 0, 5, 0, 30, 10},
     .turn = 15, .tk = {50, 30, 10, 10, 0},
     .ratio = 0.5f, .index = 1.3f, .index_ms = 34, .floor = 0.15f, .gate = 0.9f, .drive = 1.0f, .kick_len = 1.0f, .kick_bright = 0.35f,
     .hat_ms = 20, .open_ms = 90, .hat_hp = 0.60f, .clap_hz = 800,
     .ev_density = 2, .ev_low = 35, .ev_mid = 40, .ev_runs = 0, .atmos = 0.95f, .brk = 16,
     .line = 0.35f, .line_dens = 0.18f, .line_oct = 24, .line_range = 6, .line_chrom = 5, .line_slide = 60,
     .line_ratio = 1.0f, .line_index = 1.0f, .line_ms = 200, .line_gate = 0.95f, .line_wah = 0.2f, .line_type = PS_LINE_FLUTE},
    /* AMBER ORBIT 2: round again, faster: a breakbeat, forest wood, the ride, the line up */
    {.name = "AMBER ORBIT 2", .wood = 8, .wood_level = 30, .groove = 8, .gpct = 50, .funk = 20, .vg = 3, .bpm = 118, .root = 30, .half = 10, .dub = 10, .bk = {10, 0, 25, 0, 0, 0, 5, 0, 5, 0, 25, 0, 20, 10},
     .turn = 50, .tk = {20, 25, 25, 15, 15},
     .ratio = 1.0f, .index = 2.7f, .index_ms = 15, .floor = 0.28f, .gate = 0.72f, .drive = 1.35f, .kick_len = 1.0f, .kick_bright = 0.92f,
     .hat_ms = 12, .open_ms = 52, .hat_hp = 0.74f, .clap_hz = 1150, .ride = 1,
     .ev_density = 5, .ev_low = 20, .ev_mid = 45, .ev_runs = 25, .atmos = 0.28f, .brk = 8,
     .line = 0.75f, .line_dens = 0.45f, .line_oct = 24, .line_range = 11, .line_chrom = 10, .line_slide = 20,
     .line_ratio = 2.0f, .line_index = 2.4f, .line_ms = 48, .line_gate = 0.6f, .line_wah = 0.4f},
    /* AMBER ORBIT 3, the climax: the stepper, all the wood, the most funk, the line high and busy */
    {.name = "AMBER ORBIT 3", .wood = 15, .wood_level = 36, .groove = 7, .gpct = 70, .funk = 28, .vg = 3, .bpm = 120, .root = 30, .half = 5, .dub = 5, .bk = {15, 0, 30, 0, 0, 0, 5, 0, 5, 0, 30, 0, 10, 5},
     .turn = 60, .tk = {10, 15, 25, 25, 25},
     .ratio = 1.0f, .index = 3.0f, .index_ms = 14, .floor = 0.3f, .gate = 0.74f, .drive = 1.5f, .kick_len = 1.0f, .kick_bright = 1.05f,
     .hat_ms = 11, .open_ms = 48, .hat_hp = 0.78f, .clap_hz = 1250, .ride = 1,
     .ev_density = 7, .ev_low = 15, .ev_mid = 40, .ev_runs = 35, .atmos = 0.2f, .brk = 8,
     .line = 0.9f, .line_dens = 0.55f, .line_oct = 36, .line_range = 12, .line_chrom = 10, .line_slide = 20,
     .line_ratio = 2.0f, .line_index = 2.7f, .line_ms = 42, .line_gate = 0.6f, .line_wah = 0.55f},
    /* SLOW COMET 1: the way down begins: tumbling still, claves, the bright line playing */
    {.name = "SLOW COMET 1", .wood = 5, .wood_level = 25, .groove = 10, .gpct = 50, .funk = 8, .vg = 1, .bpm = 106, .root = 30, .half = 20, .dub = 20, .bk = {5, 0, 20, 0, 0, 0, 10, 0, 10, 0, 10, 0, 25, 20},
     .turn = 40, .tk = {30, 25, 25, 15, 5},
     .ratio = 1.0f, .index = 2.1f, .index_ms = 20, .floor = 0.25f, .gate = 0.76f, .drive = 1.2f, .kick_len = 1.0f, .kick_bright = 0.75f,
     .hat_ms = 12, .open_ms = 60, .hat_hp = 0.72f, .clap_hz = 1100,
     .ev_density = 5, .ev_low = 15, .ev_mid = 40, .ev_runs = 20, .atmos = 0.55f, .brk = 16,
     .line = 0.7f, .line_dens = 0.35f, .line_oct = 36, .line_range = 10, .line_chrom = 5, .line_slide = 35,
     .line_ratio = 2.0f, .line_index = 1.9f, .line_ms = 110, .line_gate = 0.75f, .line_wah = 0.6f},
    /* SLOW COMET 2: further down: lazy, a whistle, a little rain */
    {.name = "SLOW COMET 2", .wood = 12, .wood_level = 22, .groove = 9, .gpct = 55, .vg = 1, .bpm = 96, .root = 30, .half = 20, .dub = 20, .bk = {5, 0, 20, 0, 0, 0, 10, 0, 15, 0, 5, 0, 30, 15},
     .turn = 30, .tk = {30, 25, 25, 15, 5},
     .ratio = 1.0f, .index = 1.8f, .index_ms = 24, .floor = 0.2f, .gate = 0.82f, .drive = 1.1f, .kick_len = 1.0f, .kick_bright = 0.6f,
     .hat_ms = 15, .open_ms = 75, .hat_hp = 0.68f, .clap_hz = 950,
     .ev_density = 3, .ev_low = 20, .ev_mid = 35, .ev_runs = 10, .atmos = 0.75f, .brk = 16,
     .line = 0.5f, .line_dens = 0.25f, .line_oct = 24, .line_range = 9, .line_chrom = 5, .line_slide = 55,
     .line_ratio = 2.0f, .line_index = 1.4f, .line_ms = 180, .line_gate = 0.9f, .line_wah = 0.4f, .line_type = PS_LINE_WHISTLE},
};

/* CHILL's route: the order PRESETS steps through and AUTO PLAY plays (auto.h), and how high each part stands (0..100):
 * up, a breather in the second half (SLOW TIDE 3), on to the climax (AMBER ORBIT 3), down over SLOW COMET's three */
static const uint8_t ROUTE[PS_NROUTE][2] = {   /* {world, how high} */
    {11, 8},  {17, 16},                        /* STILL WATER 1, 2 */
    {12, 22}, {18, 28},                        /* FERN CAVE 1, 2 */
    {13, 30}, {19, 38},                        /* NIGHT BLOOM 1, 2 */
    {15, 44}, {20, 50},                        /* CLAY DRUMS 1, 2 */
    {16, 52}, {21, 58},                        /* DUST LANTERN 1, 2 */
    {8, 54},  {22, 63},                        /* MOSS TEMPLE 1, 2 */
    {9, 68},  {23, 74}, {24, 36},              /* SLOW TIDE 1, 2, 3 (the breather) */
    {10, 70}, {25, 84}, {26, 96},              /* AMBER ORBIT 1, 2, 3 (the climax) */
    {27, 62}, {28, 42}, {14, 24},              /* SLOW COMET 1, 2, 3 */
};
int ps_route_world(int i) { return ROUTE[(unsigned)i % PS_NROUTE][0]; }
int ps_route_high(int i) { return ROUTE[(unsigned)i % PS_NROUTE][1]; }
int ps_route_at(int w)                 /* a chill world's place in the route (another: the first) */
{
    int i;
    for (i = 0; i < PS_NROUTE; i++)
        if (ROUTE[i][0] == w)
            return i;
    return 0;
}

const char *ps_world_name(int w) { return W[(unsigned)w % PS_NWORLD].name; }
int ps_world_is_chill(int w) { return (unsigned)w % PS_NWORLD >= PS_WORLD_CHILL0; }

/* the parameters */
static const ps_param_t PAR[P_NPARAMS] = {
    {"ENERGY", 0, 100, 50}, {"DETAIL", 0, 100, 50}, {"DARK", 0, 100, 50}, {"DRIFT", 0, 100, 50},
    {"TEMPO", -48, 20, 0}, {"ROOT", -5, 6, 0}, {"FILLS", 0, 4, 3}, {"SIT OUT", 0, 100, 25},
    {"LEVEL", 0, 100, 80}, {"TUNE", -6, 6, 0}, {"DRIVE", 0, 100, 50}, {"PUNCH", 0, 100, 50},
    {"LEVEL", 0, 100, 80}, {"BITE", 0, 100, 50}, {"LENGTH", 0, 100, 50}, {"DRIVE", 0, 100, 50},
    {"LEVEL", 0, 100, 80}, {"HATS", 0, 100, 50}, {"TONE", 0, 100, 50}, {"CLAP", 0, 100, 50},
    {"LEVEL", 0, 100, 80}, {"DENSITY", 0, 100, 50}, {"RUNS", 0, 100, 50}, {"ECHO", 0, 100, 50},
    {"LEVEL", 0, 100, 50}, {"FEEDBACK", 0, 120, 42}, {"TONE", 0, 100, 50}, {"TIME", 0, 5, 0},   /* (FEEDBACK over 100: held and crushed, the
                                        * render's echo; PSY: TIME to 1/4T: app.c par_hi) */
    {"LEVEL", 0, 100, 70}, {"COLOUR", 0, 100, 50}, {"AIR", 0, 100, 50}, {"WASH", 0, 100, 50},
    {"LEVEL", 0, 100, 70}, {"DENSITY", 0, 100, 50}, {"LENGTH", 0, 100, 50}, {"MUTATE", 0, 100, 50},
    {"BREAKS", 0, 100, 50}, {"LENGTH", 0, 4, 0}, {"LENGTH", 0, 2, 1}, {"GAP", 0, 3, 1},
    {"RANGE", 0, 100, 50}, {"SLIDE", 0, 100, 50}, {"BITE", 0, 100, 50}, {"DECAY", 0, 100, 50},
    {"SEND", 0, 100, 0}, {"SEND", 0, 100, 50},
    {"DECAY", 0, 100, 50}, {"DECAY", 0, 100, 50}, {"OPEN", 0, 100, 50}, {"DRIVE", 0, 100, 0},
    {"PITCH", -12, 12, 0}, {"SPREAD", 0, 100, 50}, {"MOTION", 0, 100, 50}, {"DEPTH", 0, 100, 50},
    {"MORPH", 0, 100, 40},
    {"MODE", 0, PS_NLBMODE - 1, 1}, {"LEVEL", 0, 100, 70}, {"OCTAVE", -1, 1, 0}, {"DENSITY", 0, 100, 50},
    {"DENSITY", 0, 100, 50}, {"MUTATE", 0, 100, 50}, {"JUMP", 0, 100, 50}, {"HOLD", 0, 100, 30},
    {"TONE", 0, 100, 40}, {"DECAY", 0, 100, 35}, {"MOD", 0, 100, 0}, {"DRIVE", 0, 100, 50},
    {"RIFF", 0, 100, 50}, {"SWAP", 0, 100, 40}, {"DENSITY", 0, 100, 50}, {"MUTATE", 0, 100, 50},
    {"SEND", 0, 100, 0}, {"SEND", 0, 100, 0},
    {"PATTERN", 0, 15, 0}, {"LEVEL", 0, 100, 0}, {"TUNE", -12, 12, 0}, {"DENSITY", 0, 100, 50},
};
static const uint8_t BREAK_BARS[5] = {0, 4, 8, 16, 32};   /* P_BREAK_LEN (0: the world's) */
static const uint8_t BUILD_BARS[3] = {2, 4, 8};           /* P_BUILD_LEN */
static const uint8_t GAP_BARS[4] = {32, 64, 96, 128};     /* P_GAP */
const char *ps_phase_name(int p, int v)
{
    static const char *const BRK[5] = {"WORLD", "4", "8", "16", "32"}, *const BLD[3] = {"2", "4", "8"},
                             *const GAP[4] = {"32", "64", "96", "128"};
    if (p == P_BREAKS)
        return v <= 0 ? "CUED" : 0;
    if (p == P_BREAK_LEN)
        return BRK[v < 0 ? 0 : v > 4 ? 4 : v];
    if (p == P_BUILD_LEN)
        return BLD[v < 0 ? 0 : v > 2 ? 2 : v];
    if (p == P_GAP)
        return GAP[v < 0 ? 0 : v > 3 ? 3 : v];
    return 0;
}
static volatile int16_t par[P_NPARAMS];
const ps_param_t *ps_param(int p) { return &PAR[(unsigned)p % P_NPARAMS]; }
int ps_get(int p) { return par[(unsigned)p % P_NPARAMS]; }
/* The knobs the music reads only now and then (SIT OUT: a phrase's start; the MUTATEs: every 4 bars; RIFF, SWAP: a
 * phrase; MORPH: a drop, 32 bars; BREAKS, GAP: 32 bars; the lengths: a break's, a build's start): as last read, for
 * the screen (set, not yet taken). Every value is taken on a start's first tick */
static const uint8_t LATE[11] = {P_SITOUT, P_MORPH, P_BREAKS, P_GAP, P_BREAK_LEN, P_BUILD_LEN, P_LINE_MUTATE,
                                 P_RF_MUTATE, P_LA_MUTATE, P_LA_RIFF, P_LA_SWAP};
static volatile int16_t par_used[sizeof LATE];
static int late_at(int p)              /* knob p's place in LATE, or -1 */
{
    int i;
    for (i = (int)sizeof LATE - 1; i >= 0 && LATE[i] != p; i--)
        ;
    return i;
}
static int par_take(int p)             /* (p one of LATE's) */
{
    int i = late_at(p), v = par[p];
    if (i >= 0)
        par_used[i] = (int16_t)v;
    return v;
}
static volatile int16_t par_at[P_NPARAMS];   /* ps_set_at_bar's: values waiting for a bar's first tick (SAVE's glide's
                                              * stepped knobs, on its last one) */
static volatile uint8_t par_at_on[P_NPARAMS], par_at_any;
static volatile uint32_t par_at_bar;          /* (the bar they wait for: one for all) */
void ps_set(int p, int v)
{
    const ps_param_t *d = ps_param(p);
    par[(unsigned)p % P_NPARAMS] = (int16_t)(v < d->lo ? d->lo : v > d->hi ? d->hi : v);
    par_at_on[(unsigned)p % P_NPARAMS] = 0;   /* (one waiting for the bar: given up, this one now) */
}
void ps_set_at_bar(int p, int v, uint32_t bar)
{
    const ps_param_t *d = ps_param(p);
    unsigned k = (unsigned)p % P_NPARAMS;
    par_at[k] = (int16_t)(v < d->lo ? d->lo : v > d->hi ? d->hi : v);
    par_at_bar = bar;
    par_at_on[k] = 1;
    par_at_any = 1;
}
static const uint8_t ECHO_TICKS[6] = {18, 12, 16, 9, 24, 36};   /* a dotted eighth, an eighth, a triplet quarter, a dotted
                                                                * sixteenth; CHILL's too: a quarter, a dotted quarter */
static const char *const ECHO_TIME_NAME[6] = {"3/16", "1/8", "1/4T", "3/32", "1/4", "3/8"};
const char *ps_echo_time_name(int v) { return ECHO_TIME_NAME[(unsigned)v % 6u]; }

ps_ui_t ps_ui;

static volatile int want_world, want_play;
static volatile int want_chill;          /* CHILL (ps_chill): its effects (fx.c) and its echo at half the rate */
static int chill_on;                     /* (the render's: as it took it, the echo cleared then) */
static struct { float from; uint32_t t0, t1; uint8_t on, to; } mtg;   /* a MODE turn's glide: the tempo from `from` (at
                                        * tick t0) to world `to`'s (by tick t1, a bar's first), the old world heard on
                                        * till then (mods, ps_render) */
#ifdef PLAT_HOST
static int host_mtg_n;                 /* (the host's checks) MODE turns' glides begun */
static float host_mtg_mid;             /* (so too) the last one's tempo halfway through (0: not there yet) */
static int host_mtg_bars;              /* (so too) the bars it went before the new world began */
static float host_bpm_was, host_bpm_jump;   /* (so too) the tempo's largest step from a block to the next, playing */
#endif
static struct { float from; uint32_t t0, t1; uint8_t on; } wtg;   /* from a chill world to another: the tempo from `from`
                                        * (at tick t0) to the new world's by t1, two bars on; the world is there at once */
static uint8_t chill_fade;               /* CHILL turned: this block the echo's return fades out, the next it changes */
static volatile uint32_t restart_n;    /* restarts asked for, counted */
static uint32_t restart_seen;
static volatile float ext_bpm;         /* a MIDI clock's tempo (0: the world's) */
static volatile float auto_bpm;        /* AUTO PLAY's tempo (0: the world's), its root (0: the world's), and the world */
static volatile int auto_root;         /* and the root it takes as a drop's bar begins (1 + world, the root << 8; 0: none) */
static volatile uint32_t stage;
static int world, playing;

typedef struct {
    float e, d, tau, tn;               /* exp(-t / tau) now; a sample's step; the tau it was made for; the t next */
} dec_t;
static struct {
    float tick_len, next;              /* samples a tick, and samples to the next */
    uint32_t tick;                     /* ticks since PLAY */
    /* the kick */
    float k_t, k_ph;                   /* seconds since it struck (< 0: silent), its phase (turns) */
    float k_len;
    uint8_t k_long;                    /* the kick struck in HALF's or DUB's shape: it rings up to the bass's note (12 ticks) */
    /* the bass */
    float b_t, b_gate;                 /* seconds since the note, how long it is held */
    float b_cph, b_mph, b_inc;         /* carrier and modulator phase (turns), the carrier's step */
    float wah_g, wah_lo, wah_bp;       /* FUNK's auto-wah: its share (gliding), its filter */
    dec_t b_dwah;                      /* its sweep down from a note's strike */
    float lp;                          /* the bass's one-pole low-pass */
    float drift;                       /* the slow movement: 0..1 over 16 bars */
    /* the percussion: each a hit's age (s, < 0 silent) and level */
    float h_t, h_v, o_t, o_v, c_t, c_v, r_t, r_v;
    /* their decays, each a level multiplied down sample by sample (its step taken as it strikes: no exp a sample) */
    float h_e, h_d, o_e, o_d, r_e, r_d, x_e, x_d;
    float c_e, c_d, c_bd, c_u;         /* the clap's: now, the tail's step, a burst's step, the burst's age last */
    uint8_t c_tail;                    /* its tail begun */
    float h_hp1, h_hp2, h_x1, h_x2;    /* the hats' two one-pole high-passes (shared by closed and open) */
    float c_low, c_band;               /* the clap's band-pass (state variable) */
    float r_ph[3];                     /* the ride's partials */
    const float *k_ty;                 /* the kick's type, taken as it strikes (KICK_TYPE) */
    float k_mph;                       /* KNOCK's modulator */
    uint32_t k_nz;                     /* CRACK's noise: its own dice */
    dec_t k_dfall, k_dbody, k_dfm, k_dnz;   /* the kick's decays (dec: its pitch's fall, its body, KNOCK's, CRACK's) */
    dec_t b_didx, b_dblip;             /* the bass's: its index closing, SNAP's */
    float k_nb, k_nl;                  /* (rounded, and its last sample: the lows taken off) */
    float k_dr, k_cmp;                 /* its drive (the type's, DRIVE's), and the level keeping its peak */
    float h_k, o_k, c_k, r_k;          /* each one's decay, of the world's: its type's, taken as it strikes */
    float h_a, o_a;                    /* the hats' attack (s; SEED's), taken as they strike */
    float p_bead, p_bt;                /* SEED's grain: on or low now and then, smoothed to it */
    float p_sw, p_slow, p_sband;       /* SEED's band: its weight (moving to it), its filter */
    uint32_t p_bc;
    float p_w[4];                      /* the percussion's source, moving to its type's: noise, metal, grit; its level */
    float p_ph[6], p_nh;               /* TIN's six squares; GRIT's noise held, */
    uint32_t p_hc;                     /* its count */
    uint32_t rng;
    uint8_t out;                       /* the part sitting out this phrase: 0 none, 1 hats, 2 open, 3 clap, 4 ride */
    uint8_t pat;                       /* the bass's shape this phrase: 0 K-B-B-B, 1 a gallop (K-.-B-B), 3 an offbeat
                                        * (K-.-B-.), 4 HALF, 5 DUB; 2 triplets (a bar's: bass_pat()) */
    uint8_t trip_at;                   /* the phrase's bar of triplets (3 or 7; 255: none) */
    uint8_t kit_pat, kit_bars;         /* the kit's shape over the groove's (s.pat's values), its bars to go (0: none) */
    uint8_t shape_was;                 /* GROOVE's ALGORITHM as the last bar began (turned: the kit's shape gone) */
    uint8_t turn;                      /* the bass's turn at the phrase's end (1 + its row of TURN; 0: none) */
    uint8_t kf, kf_bars;               /* the phrase's kick twist at its end (KF_*), BARE's bars (1 or 2) */
    /* the echo: ping-pong */
    float e_lp[2];
    float cr_dc[2], cr_h[2];           /* FEEDBACK over 95: the loop's lows (let out), over 100: the crusher's held sample */
    uint32_t cr_n;                     /* (its samples to the next one taken) */
    float e_route, e_smear, e_tape;    /* the echo's kind, by degrees: STRAIGHT's share, SMEAR's, TAPE's */
    float e_wow, e_flut;               /* TAPE's waver (turns) */
    float lim;                         /* the master limiter's gain */
#define NG 7
    float g[NG];                       /* the levels, gliding: kick, bass, perc, events, line, the events' send, the echo */
    float echo_d;                      /* the echo's delay in frames, gliding (a tempo moved, a time changed) */
    float eh_lp[2][2], eh_prev[2];     /* CHILL's echo at half the rate: what goes in low-passed (two poles, ~9 kHz), the
                                        * frame before (a pair's mean written) */
    float dub_ph;                      /* DUB's waver (turns) */
    float frz_t;                       /* FREEZE: samples since it was pressed (0: not held) */
    uint8_t gap;                       /* GAP: this beat silent (the bar's last) */
    float gap_g;                       /* its gain, gliding (~2 ms) */
    float p_lp[2];                     /* the percussion's TONE's low-pass */
    float up[2];                       /* the music above the kick and the bass, the sample before (FREEZE's) */
    /* the sections */
    uint8_t sec, drops;
    uint8_t type[NPART];                 /* each part's type (PART_*: the bass's is its colour) */
    uint32_t origin;                   /* the bar the phrases count from: the last drop's */
    uint32_t last_drop;
    uint32_t builds;                   /* builds so far (their lengths' dice) */
    uint32_t sec_bar, sec_len;         /* bars into the section; a break's length (0: until cued), a build's */
    uint8_t bk;                        /* the build's kind (PS_BUILD_ROLL ..), taken as it begins */
    uint8_t strip;                     /* a STRIP build's parts out now (1 << PART_*): the desk's own mask */
    uint8_t throw_n, splash_n;         /* a DUB build's: ticks left of a clap thrown into the echo, of a splash */
    float tail;                        /* a DUB build's: the echo's feedback at least this; after it, falling */
    float c_out;                       /* the clap alone, this frame (what DUB throws) */
    uint8_t be;                        /* its ending (PS_END_BREATH ..), taken so too */
    int8_t lift;                       /* STAIRS: semitones the bass, the line, the atmos and the events go up (0 none) */
    float hp_hz, hp_b[2], hp_u[2][2];  /* FILTER's high-pass: its cutoff (glides; 0 none), the bass's, the upper's */
    float lp_g, lp_u[2][2];            /* SINK's low-pass over the upper: its share (glides), its states */
    uint32_t cue_seen, drop_seen, build_seen, intro_seen;
    uint8_t intro;                     /* this break an intro (PS_CUE_INTRO): deeper, its clips */
    uint8_t ib;                        /* a build from an intro: one quiet bar */
    float intro_g;                     /* the intro's mix, 0..1, gliding over a bar (AUTO PLAY's ride at rest) */
    uint8_t fill_beat;                 /* this beat a fill (cued by a black key) */
    float part_g[NPART];               /* the parts' gains, gliding to their mutes */
    float x_t;                         /* the crash's age (s, < 0 silent) */
    float z_g, z_low, z_band;          /* the riser: its level (glides), its band-pass */
    /* the atmos */
    float a_lvl;                       /* its level now (glides between the sections) */
    float a_ph[3][2], a_mph[3];        /* the chord's notes, left and right; each note's modulator */
    float a_m[7];                      /* the atmos's type, moving to it: AM_* */
    float a_pg;                        /* PULSE's gate, following its pattern (~4 ms) */
    float a_genv, a_gtar;              /* GRAIN: the chord's gate now, the grain's level */
    uint32_t a_gn, a_rng, a_nz;        /* samples to the next grain, its own dice (the music's stay as they were); the
                                        * air's own noise */
    float a_vg[3];                     /* the chord's notes' gains (lighter: the upper two fade, and back) */
    float a_lfo, a_lp[2];              /* the slow wander; the chord's low-pass */
    float a_low, a_band;               /* the air's band-pass */
} s;
static volatile uint32_t intro_n;      /* (the intro's cues, so too) */
static volatile int intro_len = 16;    /* the next intro's bars (ps_intro_len) */
static volatile int play_intro;        /* PLAY's beginning in an intro of these bars (ps_play_intro) */
static volatile uint32_t intros_n;     /* intros begun since the start (ps_intros) */
static volatile uint32_t cue_n, drop_n, build_n;   /* the UI's cues (a break, the drop, a build), counted: the render
                                                    * acts on a change */
static volatile uint8_t shed;          /* lighter: the render near its time (APP_OVERLOAD) */
static uint32_t atm_rd, atm_have;      /* the atmos's buffer this block reads; the samples ready in it (atmos_job) */
static void c2_init(void);
static volatile int key_oct;           /* the keys' events: octaves up or down */
static volatile uint8_t line_new;      /* the line drawn anew at the next bar */
static volatile uint32_t kit_fwd, kit_back;   /* MAIN's ALGORITHM, its turns each way, counted: the render acts on
                                               * the change as a bar begins */

/* the macros, -1..1 from their middle (Drift 0..1), and what the parameters make of the world: set as a block
 * begins (mods()) */
static struct {
    float energy, detail, dark, drift;
    float funk;                        /* CHILL's, on Dark's knob, -1..1 (PSY: 0); of it: */
    float round, tone, groove;         /* under 50, 0..1; 50..75, 0..1; 75..100, 0..1 */
    float swing;                       /* a sixteenth's share moved from an eighth's second to its first (0: straight) */
    int root;
    float bpm;
} m;

#ifdef PLAT_HOST
static struct {                        /* (the host's checks, FUNK's) counts so far: ghost claps, off-16th pops, octave
                                        * pops, bass notes struck over a sounding one, events' notes outside dorian; of the
                                        * last one: the swing, the bass's gate, the line's wah */
    int ghosts, pops, octpops, cuts, off_scale;
    int swing_pct, bass_gate, line_wah;
    uint32_t frame, at0, at6;          /* (frames played; where the eighth and its second sixteenth began) */
} hf = {.swing_pct = 50};
#endif

/* what changes slowly, worked out as a block begins (coefs()) rather than every sample */
static struct {
    float kick_f0;                     /* the kick's resting pitch, Hz */
    float kick_bright;                 /* the world's punch */
    float clap_f, z_f;
    float lp_f;                        /* SINK's low-pass */
    float k_drive;                     /* DRIVE: the kick's, of its type's */          /* the clap's, the riser's and the atmos's air's band-passes */
    float a_inc[3];                    /* the atmos's notes, turns a sample */
    float k_body;                      /* DECAY: the kick's body, of its type's (50: 1) */
    float k_cut, k_fade;               /* DECAY: under 50 the kick cut short after its drive (1/s, 0: none); over, its
                                        * end's fade held off (the power of t over its length, 1: straight) */
    float b_lp;                        /* the bass's low-pass (Dark; FUNK) */
    float b_bite;                      /* FUNK: its modulation, of the world's (1: as it is) */
    float b_wah;                       /* FUNK: its auto-wah's share (0: none) */
    float acid;                        /* ACID: how far through it (0..1; 0 none): the bass's bite opening, staying */
    float b_idx_k;                     /* DECAY: how fast the bass's bite closes (1/s) */
    float b_floor;                     /* DECAY under 50: what stays of the bite, of the world's (1: all) */
    float b_len;                       /* LENGTH: its notes', of the world's */
    float o_len;                       /* OPEN: the open hat's length, of its type's (50: 1) */
    float l_wet, l_k, l_g;             /* the line's DRIVE: its layer's share (0: none), its shaper's gain, the
                                        * voice's level kept */
    float lb_tone;                     /* LINE 2 SOUND's TONE: B's modulation, of A's (1: as A's) */
    float lb_dep, lb_inc, lb_am;       /* MOD: its swing's depth (0: none), its step (turns a sample), the level's
                                        * share swung (fast: a buzz) */
    uint8_t lb_sync;                   /* (the swing on the beat's divisions: anew each beat) */
    float lb_wet, lb_k, lb_g;          /* DRIVE: B's, as the line's (LINE's, less or more) */
    float a_rate;                      /* MOTION: the atmos's sway, turns a sample */
    float a_more;                      /* MOTION past the middle: the sway deeper and opening the atmos (0..1) */
    float p_thin, p_lp;                /* the percussion's TONE: over 50 the hats thinner (their high-passes' a, less);
                                        * under, a low-pass over all of it (its coefficient; 1: none) */
} cf;

#define ECHO_N 26624u                  /* (a dotted eighth at 75 bpm, PS_BPM_MIN, the slowest it goes: 26460; DUB
                                        * stretches it as far as this holds, half again from 112). CHILL: at half the
                                        * rate, twice as long (a dotted quarter at 75: 52920; DUB half again on 3/16 and
                                        * 1/4 down to 75) */
#define ECHO_CAP(ch) ((ch) ? 2.0f * (float)(ECHO_N - 2u) - 4.0f : (float)(ECHO_N - 2u))   /* the longest delay, frames */
static PLAT_POOL int16_t echo_buf[2][ECHO_N];
static uint32_t echo_w;

/* commands from the UI: keys (the render drains them as a block begins) */
#define CMD_N 256u                     /* (a key's up must not be lost: room for a dense MIDI burst and the keys) */
static volatile uint32_t cmd_q[CMD_N], cmd_w, cmd_r;
static void cmd_post(uint32_t c)
{
    uint32_t w = cmd_w;
    if (w - cmd_r >= CMD_N)
        return;                        /* full: dropped */
    cmd_q[w % CMD_N] = c;
    cmd_w = w + 1u;
}

#define SWING_MAX 0.28f                /* at FUNK 100: an eighth's first sixteenth 64 % of it */
static uint32_t rnd(void)
{
    s.rng ^= s.rng << 13;
    s.rng ^= s.rng >> 17;
    s.rng ^= s.rng << 5;
    return s.rng;
}
static float note_hz(int note) { return 440.0f * fm_exp2f((float)(note - 69) / 12.0f); }
static int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

/* FUNK's swing: the ticks of each eighth's first sixteenth longer, its second's shorter by as much (the beat, the
 * eighth and every even sixteenth where they were). A TRIPLET build (PSY's kind): none */
static float swing_now(void) { return s.sec == SEC_BUILD && s.bk == PS_BUILD_TRIP ? 0.0f : m.swing; }
static float tick_sw(uint32_t tick, float len, float sw)   /* tick's length in samples, of the tempo's len, swung sw */
{
    return sw == 0.0f ? len : len * (tick % 12u < 6u ? 1.0f + sw : 1.0f - sw);
}
static float tick_at(uint32_t tick, float len) { return tick_sw(tick, len, swing_now()); }
static float ticks_in(uint32_t tick, uint32_t span)   /* span ticks from tick, in tempo's ticks (straight: span) */
{
    float sw = swing_now(), n = (float)span;
    uint32_t i;
    for (i = 0; sw != 0.0f && i < span; i++)
        n += (tick + i) % 12u < 6u ? sw : -sw;
    return n;
}

/* what events.c asks of the world, as the macros and the EVENTS page lean it */
static int ev_density_now(const world_t *w)
{
    float k = (float)par[P_EV_DENSITY] / 50.0f * (1.0f + 0.6f * m.energy) *
              (s.sec == SEC_BREAK ? (s.intro ? 0.15f : 0.5f) : s.ib ? 0.15f : 1.0f);   /* (an intro's: fewer still) */
    return clampi((int)((float)w->ev_density * k + 0.5f), 0, 24);
}
static int ev_runs_now(const world_t *w)
{
    float k = (float)par[P_EV_RUNS] / 50.0f * (1.0f + m.detail);
    if (m.round > 0.0f)                /* (FUNK under 50: plainer) */
        k *= 1.0f - 0.7f * m.round;
    return clampi((int)((float)w->ev_runs * k + 0.5f), 0, 100);
}
static int ev_low_now(const world_t *w) { return clampi((int)w->ev_low + (int)(25.0f * m.dark), 0, 100); }
static int ev_mid_now(const world_t *w) { return clampi((int)w->ev_mid + (int)(10.0f * m.dark), 0, 100 - ev_low_now(w)); }
static int ev_run_step(void) { return m.detail > 0.4f ? 3 : 6; }   /* sixteenths, or 32nds at high Detail */
static int ev_run_len(void) { return 3 + (m.detail > 0.0f ? (int)(2.0f * m.detail + 0.5f) : 0); }
static int ev_changes(void)            /* recipes changed as a phrase begins: 0..3 */
{
    return clampi((int)(m.drift * 3.0f + (float)(rnd() % 100u) / 100.0f), 0, 3);
}
static float ev_dark(void) { return m.dark; }

/* a high-pass, 12 dB an octave (two one-poles): the sub kept to the kick and the bass */
typedef struct { float y1, x1, y2, x2; } hp2_t;
#define HP150 0.97885f                 /* exp(-2 pi 150 / 44100) */
static float hp2(hp2_t *h, float x, float a)
{
    float y1 = a * (h->y1 + x - h->x1), y2;
    h->x1 = x;
    h->y1 = y1;
    y2 = a * (h->y2 + y1 - h->x2);
    h->x2 = y1;
    h->y2 = y2;
    return y2;
}
static hp2_t echo_hp;                  /* the echo's input */
/* the kick's and the bass's into it at SEND 100, of what is heard of them. The kick's as the percussion's (0.4 of its
 * two sides together, so 0.8 of a sound in the middle). The bass's eight times that: HP150 takes its fundamental away
 * (about 19 dB at 50 Hz), and at the percussion's its echo was lost under it (some 30 to 40 dB down) */
#define KICK_INTO 0.8f
#define BASS_INTO 6.4f
/* SMEAR: three all-passes a side in the echo's loop, each repeat through them again (lengths prime, the sides apart) */
#define AP_N 6
static const uint16_t AP_LEN[AP_N] = {142, 379, 607, 163, 401, 641};
static float ap_buf[142 + 379 + 607 + 163 + 401 + 641];
static uint16_t ap_pos[AP_N];
/* tanh from a table (linearly between its points: within 3e-5), and decays taken a sample at a time: the render's
 * per-sample sums without exp or tanh worked out each time */
#define TANH_N 1024u
#define TANH_X 8.0f                    /* (past it: +-1, within 3e-7) */
static float tanh_t[TANH_N + 1u];
static void tanh_init(void)
{
    uint32_t i;
    for (i = 0; i <= TANH_N; i++)
        tanh_t[i] = fm_tanhf(-TANH_X + 2.0f * TANH_X * (float)i / (float)TANH_N);
}
static inline float tanh_l(float x)
{
    float u = (x + TANH_X) * ((float)TANH_N / (2.0f * TANH_X)), f;
    uint32_t i;
    if (!(u > 0.0f))                   /* (and not a number: the low end) */
        return tanh_t[0];
    if (u >= (float)TANH_N)
        return tanh_t[TANH_N];
    i = (uint32_t)u;
    f = u - (float)i;
    return tanh_t[i] + (tanh_t[i + 1u] - tanh_t[i]) * f;
}
/* exp(-t / tau), t one sample (dt) on from the last call's: the last times the step; a new t (a strike, a gap) or
 * a new tau (a knob, the tempo) and it is worked out again */
static inline float dec(dec_t *q, float t, float tau, float dt)
{
    if (t != q->tn || tau != q->tau) {
        q->tau = tau;
        q->e = fm_expf(-t / tau);
        q->d = fm_expf(-dt / tau);
    } else
        q->e *= q->d;
    q->tn = t + dt;
    return q->e;
}

static float smear(int ch, float x)
{
    int k;
    float *b = ap_buf;
    for (k = 0; k < ch * 3; k++)
        b += AP_LEN[k];
    for (k = ch * 3; k < ch * 3 + 3; k++) {
        float y, d = b[ap_pos[k]];
        y = d - 0.55f * x;
        b[ap_pos[k]] = x + 0.55f * y;
        if (++ap_pos[k] >= AP_LEN[k])
            ap_pos[k] = 0;
        b += AP_LEN[k];
        x = y;
    }
    return x;
}

static int build_breath(uint32_t beat);
#include "events.c"
#include "fx.c"
#include "vox.c"                       /* the voice bank: the intros' clips */
#include "line.c"

int ps_fit(void)                       /* (the host's checks) the buffers at the tempo now: the echo's longest (a dotted
                                        * eighth, 18 ticks; CHILL's a dotted quarter, 36), a beat of the effects' (the
                                        * slices take one at most) */
{
    return (s.tick_len * (chill_on ? 36.0f : 18.0f) <= ECHO_CAP(chill_on)) |
           (s.tick_len * (float)TPB <= (float)(CAP_N - 256u)) << 1;
}
int ps_echo_d(void) { return (int)s.echo_d; }   /* (the host's checks) the echo's delay now, frames */
int ps_echo_fit(void)                  /* (the host's checks) TIME now: 1 fits with DUB's half again, 2 without, 0 not */
{
    float t = s.tick_len * (float)ECHO_TICKS[(unsigned)par[P_ECHO_TIME] < 6u ? par[P_ECHO_TIME] : 0], c = ECHO_CAP(chill_on);
    return t * 1.5f <= c ? 1 : t <= c ? 2 : 0;
}
#include "hands.c"

/* the queue's commands: bits 16.. the kind (0 a key, 1 an effect, 2 a mute, 3 out, 4 a fill) */
enum { CMD_KEY, CMD_FX, CMD_MUTE, CMD_OUT, CMD_FILL, CMD_TYPE, CMD_REC, CMD_HALF, CMD_GAP };
static const char *const TYPE_NAME[6][PS_NTYPE] = {   /* PART_*; as many as each has */
    [PART_KICK] = {"SOLID", "HARD", "KNOCK", "ZIP", "CRACK"},
    [PART_BASS] = {"ROUND", "BITTEN", "METAL", "HOLLOW", "SNAP", "NASAL"},
    [PART_LINE] = {"ACID", "GLASS", "GROWL", "REED", "BEND", "CRUSH", "PLUCK", "YOI", "TWIN", "FLUTE", "WHISTLE"},
    [PART_PERC] = {"HISS", "TIN", "TICK", "GRIT", "SEED"},
    [PART_EVENTS] = {"ALIVE", "METAL", "LIQUID", "SHARD", "GHOST", "RATCHET"},
    [PART_ATMOS] = {"MIST", "CHIME", "DRONE", "GRAIN", "PULSE"},
};
static int ln_chill_now(void)          /* the world heard is a chill one (a MODE turn's glide: the old one still;
                                        * stopped: the one wanted, as the render takes no world till it plays) */
{
    return ps_world_is_chill(playing && s.tick > 0u ? world : want_world);
}
static uint32_t ntypes(int part)
{
    uint32_t n = 0;
    while (n < PS_NTYPE && TYPE_NAME[part][n])
        n++;
    return part == PART_LINE && !ln_chill_now() ? PS_NLINE_PSY : n;
}
/* the atmos's types (ALGORITHM on the ATMOS page), its values moving from one to the next:
 *   MIST   the world's own: soft, a fifth's shimmer
 *   CHIME  the modulator off the harmonics, brighter, the notes closer: bells far off
 *   DRONE  the modulator on the note, deeper, darker, the notes apart: a slow beating hum
 *   GRAIN  the chord broken into grains, more air: a forest's crackle
 *   PULSE  the chord cut in time with the music, sixteenths in a pattern of the bar, brighter, less air: a pad that
 *          breathes with the groove */
enum { AM_RATIO, AM_IDX, AM_DET, AM_LP, AM_AIR, AM_GRAIN, AM_PULSE, AM_N };
static const float ATMOS_TYPE[PS_NTYPE][AM_N] = {
    /* ratio  index  detune   lowpass  air    grain   (levels matched to MIST's: the index and the lowpass) */
    {2.0f, 1.0f, 0.0016f, 1.0f, 1.0f, 0.0f},
    {3.5f, 0.7f, 0.0008f, 1.6f, 0.6f, 0.0f},
    {1.0f, 1.8f, 0.006f, 0.5f, 0.5f, 0.0f},
    {2.0f, 1.2f, 0.0016f, 1.2f, 1.6f, 1.0f},
    {2.0f, 1.3f, 0.003f, 1.5f, 0.4f, 0.0f, 1.0f},
};

/* the percussion's types (ALGORITHM on the PERC page): the hats' source (moving to it) and each one's decay (taken as
 * it strikes), of the world's:
 *   HISS  the world's own: noise
 *   TIN   six squares, inharmonic, a little noise, ringing longer: a small cheap cymbal
 *   TICK  short and thin, the clap's tail clipped: dry ticks
 *   GRIT  the noise held in steps (a lower rate), the clap too: dust in the machine
 *   SEED  the hats a narrow band of noise round 4.5 kHz (not all of its top), swelling in over ~15 ms, longer, crackling in
 *         sparse grains: a shaker's seeds */
enum { PT_HAT, PT_OPEN, PT_CLAP, PT_RIDE, PT_THIN, PT_NOISE, PT_METAL, PT_GRIT, PT_LEVEL, PT_ATTACK, PT_N };
static const float PERC_TYPE[PS_NTYPE][PT_N] = {
    /* decays: hat  open   clap   ride   thin   noise  metal  grit   level (matched to HISS's) */
    {1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f},
    {1.4f, 1.3f, 1.0f, 1.3f, 0.0f, 0.3f, 1.0f, 0.0f, 1.15f},
    {0.45f, 0.5f, 0.4f, 0.5f, 0.06f, 1.0f, 0.0f, 0.0f, 1.25f},
    {1.1f, 1.1f, 1.2f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.55f},
    {2.2f, 0.8f, 0.9f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.13f, 0.015f},   /* (attack: s) */
};

/* the kick's types (ALGORITHM on the KICK page), taken as it strikes. None longer than the world's: after it is the
 * bass's place.
 *   SOLID  the world's own
 *   HARD   the pitch falling faster, the click louder, driven: a harder edge
 *   KNOCK  a modulator a little off the note, gone in a few ms, the body shorter: wood under the boom
 *   ZIP    the pitch falling from higher and slower, the body shorter: the zip of a dark kick
 *   CRACK  a burst of bright noise on its first ms, driven with it, the fall fast, the body tight: the snap of a
 *          hi-tech kick */
enum { KT_FALL, KT_SWEEP, KT_BODY, KT_CLICK, KT_DRIVE, KT_FM, KT_LEVEL, KT_NOISE, KT_N };
static const float KICK_TYPE[PS_NTYPE][KT_N] = {
    /* fall (s)  sweep  body   click  drive  fm     level (matched to SOLID's) */
    {0.011f, 1.0f, 0.45f, 1.0f, 1.8f, 0.0f, 1.0f},
    {0.008f, 1.2f, 0.40f, 1.6f, 3.2f, 0.0f, 0.77f},
    {0.011f, 0.9f, 0.35f, 0.6f, 1.8f, 2.5f, 1.08f},
    {0.022f, 1.6f, 0.40f, 0.8f, 2.0f, 0.0f, 1.0f},
    {0.007f, 1.1f, 0.36f, 0.4f, 2.4f, 0.0f, 0.92f, 1.0f},
};

int ps_ntypes(int part) { return part >= 0 && part < NPART ? (int)ntypes(part) : 1; }
const char *ps_type_name(int part, int t)
{
    return part >= 0 && part < NPART && t >= 0 && t < PS_NTYPE && TYPE_NAME[part][t] ? TYPE_NAME[part][t] : "WORLD";
}
void ps_type(int part, int t)
{
    if (part >= 0 && part < NPART && t >= 0 && t < ps_ntypes(part))
        cmd_post((uint32_t)CMD_TYPE << 16 | (uint32_t)part << 8 | (uint32_t)t);
}
int ps_type_now(int part) { return part >= 0 && part < NPART ? s.type[part] : 0; }
void ps_colour(int c) { ps_type(PART_BASS, c); }
int ps_colour_now(void) { return s.type[PART_BASS]; }
void ps_line_new(void) { line_new = 1; }
void ps_line_b_type(int t)
{
    if (t >= 0 && t < ps_line_b_ntypes())
        cmd_post((uint32_t)CMD_TYPE << 16 | 7u << 8 | (uint32_t)t);   /* (7: B's) */
}
int ps_line_b_type_now(void) { return ln.b_type; }
int ps_line_b_ntypes(void) { return (int)ntypes(PART_LINE) + 1; }
void ps_line_style(int v)
{
    if (v >= 0 && v < LS_N)
        cmd_post((uint32_t)CMD_TYPE << 16 | 6u << 8 | (uint32_t)v);   /* (6: the line's style) */
}
int ps_line_style_now(void) { return ln.style; }
int ps_line_riff_now(void) { return ln_riff(); }
const char *ps_line_style_name(int v) { return LS_NAME[(unsigned)v % LS_N]; }
const char *ps_line_b_type_name(int t)   /* SAME (A's), then the line's */
{
    t = (int)((unsigned)t % PS_NLBTYPE);
    return t ? TYPE_NAME[PART_LINE][t - 1] : "SAME";
}
const char *ps_lb_mode_name(int v)
{
    static const char *const NAME[PS_NLBMODE] = {"OFF", "AUTO", "FILL", "ANSWER 1/2", "ANSWER 1", "ANSWER 2", "ANSWER 4", "CANON"};
    return NAME[(unsigned)v % PS_NLBMODE];
}
static volatile int shape_want;        /* PS_SHAPE_* (AUTO: the world's) */

/* the kit (ALGORITHM on MAIN): the turns of a bar taken together as the next bar begins (stopped: at once). Forward,
 * another type for one part or a few (one turn: one, now and then two; more turns: as many, up to three), chosen
 * among the parts heard now (not muted or out, the kick and the bass not in a break, the line not resting, the events
 * not before they come in), not the ones the last kit changed if others are there, each to a type other than its
 * own; each part takes it at its next note. The groove too, the bass heard in the groove: another shape for four
 * bars over GROOVE's (AUTO's or the one held, which stays; GROOVE's ALGORITHM turned meanwhile: gone). Back, the kit
 * before (up to eight; the kit's shape gone). */
#define KIT_GROOVE PS_KIT_GROOVE       /* the groove's bit in the kit's parts (after the parts') */
#define KIT_HIST 8
static struct {
    uint32_t fwd_seen, back_seen;
    uint8_t hist[KIT_HIST][NPART], depth, top;
    uint8_t last;                      /* the parts the last kit changed */
} kit;
void ps_kit(int turns)
{
    if (turns > 0)
        kit_fwd += (uint32_t)turns;
    else
        kit_back += (uint32_t)-turns;
}

/* the winds are CHILL's: PSY's world heard, A's, B's and the kits kept are rid of them (no dice). And a world's own
 * type (line_type: the flute worlds): on as the world comes, where the line is as the world's voice (ACID), off again
 * with a world without it, unless the line was turned meanwhile */
static struct { uint8_t world, gave; } wind = {2, 0};
static void wind_sync(void)
{
    int to = playing && s.tick > 0u ? world : want_world, k;
    uint8_t own = W[to].line_type;
    if (!ps_world_is_chill(to)) {
        if (s.type[PART_LINE] >= PS_NLINE_PSY)
            s.type[PART_LINE] = 0;
        if (ln.b_type > PS_NLINE_PSY)  /* (B's: SAME, then the line's) */
            ln.b_type = 0;
        for (k = 0; k < KIT_HIST; k++)
            if (kit.hist[k][PART_LINE] >= PS_NLINE_PSY)
                kit.hist[k][PART_LINE] = 0;
    }
    if (to == wind.world)
        return;
    if (own && s.type[PART_LINE] == 0u) {
        s.type[PART_LINE] = own;
        wind.gave = 1;
    } else if (!own && wind.gave) {
        if (s.type[PART_LINE] == W[wind.world].line_type)
            s.type[PART_LINE] = 0;
        wind.gave = 0;
    }
    wind.world = (uint8_t)to;
}

static uint32_t kit_heard(void)        /* the parts heard now, 1 << PART_* (and the groove's, where AUTO's) */
{
    uint32_t m = (1u << (NPART + 1)) - 1u, bar = s.tick / TPBAR;
    m &= ~(uint32_t)(fx.muted | fx.out | fx.auto_out);
    if (s.sec == SEC_BREAK)
        m &= ~(1u << PART_KICK | 1u << PART_BASS);
    if (!ln.playing)
        m &= ~(1u << PART_LINE);
    if ((bar < 4u && !s.drops) || s.sec == SEC_BUILD)
        m &= ~(1u << PART_EVENTS);
    if (s.sec != SEC_MAIN || !(m >> PART_BASS & 1u))
        m &= ~(1u << KIT_GROOVE);
    return m;
}

static void kit_forward(int n)         /* n parts or so, or the groove, another type: the kit before kept (forward) */
{
    uint32_t heard, pick = 0, p;
    heard = kit_heard();
    if (!heard)
        heard = (1u << NPART) - 1u;
    if (s.kit_bars)                    /* (a shape still over AUTO's: not again) */
        heard &= ~(1u << KIT_GROOVE);
    for (; n > 0; n--) {               /* one at a time: from the heard not changed last, else the heard */
        uint32_t from = heard & ~pick & ~(uint32_t)kit.last, c = 0, k;
        if (!from)
            from = heard & ~pick;
        if (!from)
            break;
        for (p = 0; p <= KIT_GROOVE; p++)
            c += from >> p & 1u;
        k = rnd() % c;
        for (p = 0; p <= KIT_GROOVE; p++)
            if ((from >> p & 1u) && k-- == 0u)
                break;
        pick |= 1u << p;
    }
    for (p = 0; p < NPART; p++)        /* the kit as it was, kept for going back */
        kit.hist[kit.top][p] = s.type[p];
    kit.top = (uint8_t)((kit.top + 1u) % KIT_HIST);
    if (kit.depth < KIT_HIST)
        kit.depth++;
    for (p = 0; p < NPART; p++)
        if (pick >> p & 1u)
            s.type[p] = (uint8_t)((s.type[p] + 1u + rnd() % (ntypes((int)p) - 1u)) % ntypes((int)p));
    if (pick >> PART_LINE & 1u)        /* (the line turned: no longer the world's) */
        wind.gave = 0;
    if (pick >> KIT_GROOVE & 1u) {     /* the groove: another shape than this bar's, four bars */
        static const uint8_t PSY[3] = {0, 1, 3}, CHILL[3] = {0, 4, 5};   /* (a chill world's: the roll, HALF, DUB) */
        const uint8_t *shape = ps_world_is_chill(world) ? CHILL : PSY;
        uint32_t now = (s.tick / TPBAR - s.origin) % 8u == s.trip_at ? 2u : s.pat, j = rnd() % 3u;
        if (shape[j] == now)
            j = (j + 1u + rnd() % 2u) % 3u;
        s.kit_pat = shape[j];
        s.kit_bars = 4;
    }
    kit.last = (uint8_t)pick;
    if (pick) {
        ps_ui.kit_parts = (uint8_t)pick;
        ps_ui.kits++;
    }
    ps_ui.kit_depth = kit.depth;
}

/* MORPH: now and then, on its own, the kit forward (a drop's; a 32-bar block's in a long groove, half as likely): more
 * likely and more parts the higher, and the longer since the last the likelier (half again each chance gone by) */
static uint8_t morph_wait;             /* the chances gone by since the kit last changed on its own */
static void kit_morph(float chance)
{
    float m = (float)par_take(P_MORPH) / 100.0f;
    if (m <= 0.0f)
        return;
    if ((float)(rnd() % 1000u) >= 1000.0f * m * chance * (1.0f + 0.5f * (float)morph_wait)) {
        if (morph_wait < 255u)
            morph_wait++;
        return;
    }
    morph_wait = 0;
    kit_forward(1 + ((float)(rnd() % 100u) < 60.0f * m) + ((float)(rnd() % 100u) < 25.0f * m));
}

static void kit_step(void)
{
    int net = (int)(kit_fwd - kit.fwd_seen) - (int)(kit_back - kit.back_seen);
    uint32_t pick = 0, p;
    int n;
    kit.fwd_seen = kit_fwd;
    kit.back_seen = kit_back;
    if (s.kit_bars)                    /* a bar of the groove's shape gone */
        s.kit_bars--;
    if (shape_want != s.shape_was) {   /* GROOVE's ALGORITHM turned: the kit's shape gone (before this kit's) */
        s.shape_was = (uint8_t)shape_want;
        s.kit_bars = 0;
    }
    if (net < 0) {                     /* back: the kits before, as far as they go */
        uint8_t was[NPART];
        for (p = 0; p < NPART; p++)
            was[p] = s.type[p];
        if (s.kit_bars && kit.depth) {
            s.kit_bars = 0;
            pick |= 1u << KIT_GROOVE;
        }
        for (; net < 0 && kit.depth; net++) {
            kit.top = (uint8_t)((kit.top + KIT_HIST - 1u) % KIT_HIST);
            kit.depth--;
            for (p = 0; p < NPART; p++)
                s.type[p] = kit.hist[kit.top][p];
        }
        if (s.type[PART_LINE] != was[PART_LINE])   /* (back to the world's own type: the world's again) */
            wind.gave = W[wind.world].line_type && s.type[PART_LINE] == W[wind.world].line_type;
        for (p = 0; p < NPART; p++)
            if (s.type[p] != was[p])
                pick |= 1u << p;
        kit.last = (uint8_t)pick;
    } else if (net > 0) {
        n = net > 1 ? (net > 3 ? 3 : net) : rnd() % 100u < 30u ? 2 : 1;
        kit_forward(n);
    }
    if (pick) {
        ps_ui.kit_parts = (uint8_t)pick;
        ps_ui.kits++;
    }
    ps_ui.kit_depth = kit.depth;
    ps_ui.kit_shape = (int8_t)(s.kit_bars ? (s.kit_pat == 1u ? PS_SHAPE_GALLOP : s.kit_pat == 3u ? PS_SHAPE_OFF
                                             : s.kit_pat == 4u ? PS_SHAPE_HALF : s.kit_pat == 5u ? PS_SHAPE_DUB
                                                                : PS_SHAPE_ROLL) : PS_SHAPE_AUTO);
}
#ifdef PLAT_HOST
static struct {                        /* the host's counts of the builds (psy.h ps_host_build) */
    uint32_t n, dub, strip, heavy, loud, fav, events, throws, splashes;
    float echo_d, crash;
} hb;
#endif
static volatile int build_want;        /* PS_BUILD_* (AUTO: the world leans) */
static volatile int end_want;          /* PS_END_* (AUTO: any but the last) */
static volatile int build_used, end_used;   /* (the two as the last build took them: par_used's) */
static volatile int echo_kind;         /* PS_ECHO_* */
void ps_bass_shape(int k) { shape_want = k >= 0 && k < PS_NSHAPE ? k : PS_SHAPE_AUTO; }
int ps_bass_shape_now(void) { return shape_want; }
int ps_shape_pending(void) { return shape_want != s.shape_was; }
int ps_kit_pending(void)               /* (turns there and back again: nothing; back with none before: nothing) */
{
    int net = (int)(kit_fwd - kit.fwd_seen) - (int)(kit_back - kit.back_seen);
    return net > 0 || (net < 0 && kit.depth);
}
static uint32_t bass_pat(uint32_t rb);
int ps_bar_shape(void)
{
    static const uint8_t SHAPE[12] = {PS_SHAPE_ROLL, PS_SHAPE_GALLOP, PS_SHAPE_ROLL, PS_SHAPE_OFF, PS_SHAPE_HALF, PS_SHAPE_DUB,
                                      PS_SHAPE_ONEDROP, PS_SHAPE_STEPPER, PS_SHAPE_BROKEN, PS_SHAPE_LAZY, PS_SHAPE_TUMBLE,
                                      PS_SHAPE_BREATH};
    uint32_t tick = s.tick ? s.tick - 1u : 0u;
    return SHAPE[bass_pat(tick / TPBAR - s.origin) % 12u];
}
const char *ps_bass_shape_name(int k)
{
    static const char *const N[PS_NSHAPE] = {"AUTO", "K-B-B-B", "GALLOP", "OFFBEAT", "HALF", "DUB",
                                             "ONE DROP", "STEPPER", "BROKEN", "LAZY", "TUMBLE", "BREATH"};
    return N[(unsigned)k % PS_NSHAPE];
}
void ps_echo_kind(int k) { echo_kind = k >= 0 && k < PS_NECHO ? k : PS_ECHO_PING; }
int ps_echo_kind_now(void) { return echo_kind; }
const char *ps_echo_kind_name(int k)
{
    static const char *const N[PS_NECHO] = {"PING-PONG", "STRAIGHT", "TAPE", "SMEAR"};
    return N[(unsigned)k % PS_NECHO];
}
#define BK(x) (1u << PS_BUILD_##x)
static const uint32_t BUILD_HAS[2] = {   /* PSY's, CHILL's (relaxed and dubby: nothing heavy) */
    BK(DUB) - 1u,
    BK(AUTO) | BK(ROLL) | BK(FILTER) | BK(SINK) | BK(HALF) | BK(STAIRS) | BK(DUB) | BK(STRIP)};
int ps_build_ok(int k, int chill) { return (int)(BUILD_HAS[chill != 0] >> k & 1u); }
int ps_end_ok(int k, int chill) { return !chill || (k != PS_END_RUSH && k != PS_END_VOID); }
static int chill_heard(void) { return ps_world_is_chill(world); }   /* the world playing a chill one (a MODE turn's
                                        * glide: still the old one's rules and sounds) */
void ps_build_kind(int k) { build_want = k >= 0 && k < PS_NBUILD ? k : PS_BUILD_AUTO; }
int ps_build_kind_now(void) { return ps_build_ok(build_want, want_chill) ? build_want : PS_BUILD_AUTO; }
#ifdef PLAT_HOST
int ps_host_build(int which)
{
    switch (which) {
    case 0:
        hb.n = hb.dub = hb.strip = hb.heavy = hb.loud = hb.fav = hb.events = hb.throws = hb.splashes = 0;
        hb.echo_d = s.echo_d;
        return 0;
    case 1: return (int)hb.n;
    case 2: return (int)hb.dub;
    case 3: return (int)hb.strip;
    case 4: return (int)hb.heavy;
    case 5: return (int)hb.loud;
    case 6: return (int)hb.fav;
    case 7: return (int)hb.events;
    case 8: return (int)hb.throws;
    case 9: return (int)hb.splashes;
    case 10: return s.strip;
    case 11: return (int)(s.z_g * 1000.0f);
    case 12: return (int)(cf.z_f * PS_SR / 6.2831853f);
    case 13: return (int)(hb.crash * 100.0f + 0.5f);
    default: return (int)fm_fabsf(s.echo_d - hb.echo_d);
    }
}
#endif
void ps_build_end(int k) { end_want = k >= 0 && k < PS_NEND ? k : PS_END_AUTO; }
int ps_build_end_now(void) { return ps_end_ok(end_want, want_chill) ? end_want : PS_END_AUTO; }
const char *ps_end_name(int k)
{
    static const char *const N[PS_NEND] = {"AUTO", "BREATH", "RUSH", "VOID", "TAPE", "REVERSE", "ECHO", "PICKUP"};
    return N[(unsigned)k % PS_NEND];
}
const char *ps_build_name(int k)
{
    static const char *const N[PS_NBUILD] = {"AUTO", "ROLL", "KICK", "FILTER", "TRIPLET", "STUTTER", "POLY", "SINK",
                                             "FAKE", "HALF", "ACID", "STAIRS", "GATE", "DUB", "STRIP"};
    return N[(unsigned)k % PS_NBUILD];
}
void ps_octave(int o) { key_oct = o < -1 ? -1 : o > 2 ? 2 : o; }
void ps_shed(int on) { shed = (uint8_t)(on != 0); }
int ps_shedding(void) { return shed; }
void ps_fx(int id, int on) { cmd_post((uint32_t)CMD_FX << 16 | (uint32_t)(id & 31) | (uint32_t)(on != 0) << 5); }
const char *ps_fx_name(int id) { return (want_chill ? FX_NAME_CHILL : FX_NAME)[(unsigned)id % FX_N]; }   /* (the mode's) */
int ps_fx_chill(void) { return chill_on; }   /* (the host's checks) CHILL's effects in the render */
int ps_fx_pan(void) { return (int)(fx.pan_p * 100.0f); }   /* (so too) PAN: where it stands, -80 .. 80 */
int ps_fx_phaser(void) { return fx.ph_g > 0.5f; }         /* (so too) PHASER heard */
int ps_fx_gate(void) { return fx.gate_g > 0.5f; }         /* (so too) GATE heard */
int ps_fx_cur(void) { return fx.buf_on ? fx.cur.id : -1; }   /* (so too) the buffer's effect playing (-1 none) */
static int voice_rate(const bufv_t *v)   /* a buffer's effect: its read's speed, x100 (SLOW 50; TAPE slowing) */
{
    if (v->id == FX_STAIRS && v->chill)
        return 50;
    if (v->id == FX_TAPE)
        return (int)(100.0f * fm_maxf(0.0f, 1.0f - v->el / (s.tick_len * (float)(2u * PS_TPB))));
    return 100;
}
int ps_fx_rate(void) { return fx.buf_on && fx.cur.id >= 0 ? voice_rate(&fx.cur) : 0; }   /* (so too) the one held */
int ps_beat_tick(void) { return (int)(ps_ui.tick % PS_TPB); }   /* (so too) the tick in the beat */
#ifdef PLAT_HOST
static uint32_t host_at_tick = 0xFFFFFFFFu;   /* (the host's checks) the tick ps_set_at_bar's values came in on */
int ps_host_at_tick(void) { return (int)host_at_tick; }
int ps_host_mtg(int which)
{
    int j;
    if (which < 2)
        return which ? (int)(host_mtg_mid + 0.5f) : host_mtg_n;
    if (which == 2)
        return host_mtg_bars;
    j = (int)(10.0f * host_bpm_jump + 0.5f);   /* (read: that measure from now) */
    host_bpm_jump = 0.0f;
    return j;
}
static float host_step;                /* (the host's checks) the largest step of the output since its reset */
static float host_fb;                  /* (so too) the echo's feedback as the last block had it (DUB, FREEZE) */
static int host_cr_bits, host_cr_hold; /* (so too) the crusher as the last block had it: bits, samples held (0: off) */
static float host_echo_peak;           /* (so too) the echo's loop, its highest since its reset */
int ps_host_fb(void) { return (int)(host_fb * 100.0f + 0.5f); }
int ps_host_crush(int which) { return which ? host_cr_hold : host_cr_bits; }
int ps_host_echo_peak(int reset)
{
    int v = (int)(host_echo_peak * 100.0f + 0.5f);
    if (reset)
        host_echo_peak = 0.0f;
    return v;
}
static int host_vrate;                 /* (so too) the buffer's effect playing: its rate as the last block it played ended */
int ps_host_vrate(void) { return host_vrate; }
int ps_host_step(int reset)            /* x10000 */
{
    int v = (int)(host_step * 10000.0f);
    if (reset)
        host_step = 0.0f;
    return v;
}
#endif
int ps_spring_env(void) { return (int)(fx.sp_env * 1000.0f); }   /* (so too) SPRING's level, x1000 */
int ps_fx_slice(void) { return fx.cur.id >= 0 ? (int)fx_slice_ticks(&fx.cur) : 0; }   /* (so too) the repeat's, ticks */
void ps_mute(int part) { cmd_post((uint32_t)CMD_MUTE << 16 | (uint32_t)(part & 7)); }
void ps_out(int part, int on) { cmd_post((uint32_t)CMD_OUT << 16 | (uint32_t)(part & 7) | (uint32_t)(on != 0) << 5); }
void ps_fill(void) { cmd_post((uint32_t)CMD_FILL << 16); }
void ps_half(int on) { cmd_post((uint32_t)CMD_HALF << 16 | (uint32_t)(on != 0) << 5); }
void ps_gap(void) { cmd_post((uint32_t)CMD_GAP << 16); }
void ps_rec(int on) { cmd_post((uint32_t)CMD_REC << 16 | (uint32_t)(on != 0)); }
int ps_take(void) { return take.n; }
int ps_rec_state(void) { return take.rec ? 2 : take.arm ? 1 : 0; }
int ps_rec_bar(int *of)
{
    uint32_t st = take.start, en = take.end, t = s.tick;
    if (of)
        *of = (int)((en - st) / TPBAR);
    return t < st ? 1 : (int)((t - st) / TPBAR) + 1;
}

static void cmd_do(uint32_t c)         /* (render, as a block begins) */
{
    uint32_t a = c & 31u, b = c >> 5 & 1u;
    switch (c >> 16) {
    case CMD_KEY:
        ev_key((int)(c & 31u), (int)(c >> 5 & 3u), (int)(c >> 8 & 127u));
        break;
    case CMD_FX:
        fx_cmd((int)a, (int)b);
        break;
    case CMD_MUTE:
        fx.muted ^= (uint8_t)(1u << a);
        ps_ui.muted = fx.muted;
        break;
    case CMD_OUT:
        fx.out = (uint8_t)(b ? fx.out | 1u << a : fx.out & ~(1u << a));
        break;
    case CMD_FILL:
        fx.fill_req = 1;
        break;
    case CMD_HALF:
        fx.half = (uint8_t)b;
        break;
    case CMD_GAP:
        fx.gap_req = 1;
        break;
    case CMD_TYPE:
        if ((c >> 8 & 7u) < NPART && (c & 255u) < ntypes((int)(c >> 8 & 7u))) {
            s.type[c >> 8 & 7u] = (uint8_t)(c & 255u);
            if ((c >> 8 & 7u) == PART_LINE)
                wind.gave = 0;
        } else if ((c >> 8 & 7u) == 7u && (c & 255u) < (uint32_t)ps_line_b_ntypes())   /* the line's B */
            ln.b_type = (uint8_t)(c & 255u);
        else if ((c >> 8 & 7u) == 6u && (c & 7u) < LS_N)      /* the line's style */
            ln.style = (uint8_t)(c & 7u);
        break;
    case CMD_REC:                      /* 1 (a tap): armed, from the next bar (armed: not; taking: it ends with the
                                        * bar, the loop so long); 0 (held): the loop gone */
        if (!(c & 1u))
            take.n = take.arm = take.rec = 0;
        else if (take.rec)
            take_close();
        else
            take.arm = (uint8_t)!take.arm;
        break;
    }
}

void ps_key(int k, int down, int value)
{
    if (k < 0 || k >= 27)
        return;
    if (down == 2) {                   /* pressure: straight into the events' table (a byte: no queue to fill) */
        ev.press[k] = (uint8_t)value;
        return;
    }
    if (down)
        ev.press[k] = 0;
    cmd_post((uint32_t)(k & 31) | (uint32_t)(down & 3) << 5 | (uint32_t)(value & 127) << 8);
}

static int fill_now(uint32_t bar, uint32_t beat);
static int filter_in(int part, uint32_t beat);
static uint32_t build_len(void);
static uint8_t strip_mask(uint32_t beat);
static uint32_t roll_every(uint32_t pb);
static int build_fake(void);
static int build_grooves(void);
static uint32_t poly_grid(uint32_t pb, uint32_t *st);
static int half_build(void);
static int half_slow(uint32_t rb);
static int slow_at(uint32_t rb, uint32_t i, int bass);
static int groove_bar(uint32_t rb, uint32_t *kick, uint32_t *bass);
static int clap_at(uint32_t rb, uint32_t i);
static uint32_t first_pat(const world_t *w)   /* a drop's first phrase: the roll; a chill world's own most of all */
{
    uint32_t d = (uint32_t)w->gallop + w->off + w->half + w->dub + w->gpct;
    if (w->groove && w->gpct >= w->half && w->gpct >= w->dub && w->gpct > 100u - d)
        return w->groove;
    return w->dub >= w->half ? (w->dub > 100u - d ? 5u : 0u) : (w->half > 100u - d ? 4u : 0u);
}
/* CHILL's further grooves (GROOVE's ALGORITHM after DUB: s.pat PAT_CHILL0..): the sixteenths the kick, the bass and the
 * clap take, bit i the i-th. A chill part may have one as its own (W's groove), for gpct % of its phrases. A bass note two sixteenths after a kick at least: the kick rings up to it, as DUB's.
 *   ONE DROP  nothing on the 1: the kick and the clap on 3 alone, the bass round them
 *   STEPPER   the kick on every beat, the bass between, doubled into 3 and into the next bar
 *   BROKEN    a breakbeat's kick (1, the "and" of 2, the last of 3)
 *   LAZY      the kick on 1 and a sixteenth behind 3, the bass dragging
 *   TUMBLE    two kicks falling into 3, the bass in pairs
 *   BREATH    one kick a bar and two long notes */
#define PAT_CHILL0 6u
static const uint16_t GROOVE[6][3] = {
    {0x0100, 0x4424, 0x0100}, {0x1111, 0xC4C4, 0x0100}, {0x0841, 0x4104, 0x1010},
    {0x0201, 0x1048, 0x1010}, {0x0481, 0x5028, 0x0100}, {0x0001, 0x1040, 0x0100},
};
static int clap_at(uint32_t rb, uint32_t i);
static uint32_t bass_pat(uint32_t rb)  /* the shape of bar rb (the kit's over AUTO's while it lasts) */
{
    return s.kit_bars ? s.kit_pat : rb % 8u == s.trip_at ? 2u : s.pat;
}

/* the kick: four to the bar, and now and then, as a phrase ends (Fills: how often), a twist: DOUBLE (a kick on the
 * bar's last sixteenth too, into the next bar's: K . . K | K), ROLL (the last beat's sixteenths all the kick's, the
 * bass resting), BARE (its last bar or two without the kick, the bass alone), HALF (its last bar the kick on 1 and 3
 * only). Every 32nd bar, with Fills, its last beat without (as it was). HALF's, DUB's and CHILL's further grooves have
 * none of these: CHILL's own variations are theirs (kick_vary). */
enum { KF_NONE, KF_DOUBLE, KF_ROLL, KF_BARE, KF_HALF, KF_N };
static uint32_t kick_fill(uint32_t rb)  /* the twist acting in bar rb (KF_NONE: none) */
{
    if (s.sec != SEC_MAIN || s.kf == KF_NONE || bass_pat(rb) >= 4u)   /* (HALF's, DUB's bars: none) */
        return KF_NONE;
    if (s.kf == KF_BARE)
        return rb % 8u >= 8u - s.kf_bars ? KF_BARE : KF_NONE;
    return rb % 8u == 7u ? s.kf : KF_NONE;
}
static int kick_at(uint32_t rb, uint32_t beat, uint32_t t)   /* the kick strikes at tick t of beat */
{
    uint32_t kf = kick_fill(rb);
    if (beat == 3u && ((kf == KF_DOUBLE && t == 18u) || (kf == KF_ROLL && t % 6u == 0u)))
        return 1;
    if (t)
        return 0;
    return !(par[P_FILLS] && rb % 32u == 31u && beat == 3u) && kf != KF_BARE && !(kf == KF_HALF && (beat & 1u));
}

/* a build's roll in a lane: n steps (16, or TRIPLET's 24), its every (roll_every); louder as it goes; the breath
 * empty */
static int lane_roll(uint8_t out[24], uint32_t lo)
{
    uint32_t len = build_len(), last = s.sec_bar + 1u >= len, trip = s.bk == PS_BUILD_TRIP, per = trip ? 6u : 4u, i;
    for (i = 0; i < per * 4u; i++) {
        uint32_t pb = s.sec_bar * 4u + i / per;
        if ((i % per) * (TPB / per) % roll_every(pb) == 0u && !build_breath(i / per))
            out[i] = (uint8_t)(lo + (pb >= 2u * len) + last);
    }
    return (int)(per * 4u);
}

static void lane_poly(uint8_t out[24])   /* POLY's kick: each sixteenth a dotted grid's stroke falls in */
{
    uint32_t i, d;
    for (i = 0; i < 16u; i++) {
        uint32_t pb = s.sec_bar * 4u + i / 4u, st, grid = poly_grid(pb, &st);
        if (build_breath(i / 4u))
            continue;
        for (d = 0; d < 6u; d++)
            if (((pb - st) * TPB + (i % 4u) * 6u + d) % grid == 0u)
                out[i] = 3;
    }
}

/* the bar now as it will play (psy.h): read by the UI while the render moves on (a frame's glance, no lock) */
int ps_lane(int lane, uint8_t out[24])
{
    const world_t *w = &W[world];
    uint32_t tick = s.tick ? s.tick - 1u : 0u, bar = tick / TPBAR, rb = bar - s.origin, i;
    int groove = s.sec == SEC_MAIN, n = 16, build = s.sec == SEC_BUILD;
    int gro = build_grooves(), fake = build_fake();   /* (the groove goes on; FAKE's false drop's bar) */
    uint32_t gk = 0, gb = 0;
    int gm = !(fx.half || fx.auto_half || half_build()) && groove_bar(rb, &gk, &gb);   /* (a bar played from masks) */
    for (i = 0; i < 24u; i++)
        out[i] = 0;
    if (!playing)
        return 16;
    switch (lane) {
    case LANE_KICK:
        if (build && s.bk == PS_BUILD_KICK) {
            n = lane_roll(out, 1u);
            break;
        }
        if (build && s.bk == PS_BUILD_POLY) {
            lane_poly(out);
            break;
        }
        if (groove || gro)
            for (i = 0; i < 16u; i++)
                if ((half_slow(rb) ? slow_at(rb, i, 0) : gm ? (int)(gk >> i & 1u)
                     : fx.half || fx.auto_half || half_build() || bass_pat(rb) == 4u ? i % 8u == 0u
                     : bass_pat(rb) == 5u ? i == 0u || i == 10u : kick_at(rb, i / 4u, (i % 4u) * 6u)) && !build_breath(i / 4u))
                    out[i] = 3;   /* (HALF: on 1 and 3; DUB: on 1 and 3's "and") */
        if (fake)
            out[0] = 3;
        break;
    case LANE_BASS:
        if (build && s.bk == PS_BUILD_ACID) {   /* ACID: every sixteenth, every third an octave up */
            for (i = 0; i < 16u; i++)
                out[i] = build_breath(i / 4u) ? 0 : (s.sec_bar * 16u + i) % 3u == 2u ? 3 : 2;
            break;
        }
        if (!groove && !gro && !fake)
            break;
        if (half_slow(rb)) {           /* CHILL's slow HALF: the groove's notes over two bars */
            for (i = 0; i < 16u; i++)
                out[i] = slow_at(rb, i, 1) && !build_breath(i / 4u) ? 2 : 0;
            break;
        }
        if (gm) {                      /* a groove's own steps, or a bar with the kick varied */
            for (i = 0; i < 16u; i++)
                out[i] = gb >> i & 1u && !(fill_now(rb, 3) && i >= 12u) && !build_breath(i / 4u) &&
                         filter_in(PART_BASS, i / 4u) && !(fake && i >= 4u) ? 2 : 0;
            break;
        }
        if (fx.half || fx.auto_half || half_build() || bass_pat(rb) == 4u) {   /* HALF: an eighth's roll after the kick on 1 and 3 */
            for (i = 0; i < 16u; i++)
                out[i] = i % 8u && !(i & 1u) && !build_breath(i / 4u) ? 2 : 0;
            break;
        }
        if (bass_pat(rb) == 5u) {      /* DUB: three a bar, between the kicks */
            out[2] = out[6] = out[12] = 2;
        } else if (bass_pat(rb) == 2u) {   /* triplets: six a beat, the kick on the first */
            n = 24;
            for (i = 0; i < 24u; i++)
                out[i] = i % 6u ? 2 : 0;
        } else
            for (i = 0; i < 16u; i++)
                out[i] = i % 4u == 0u || (bass_pat(rb) == 1u && i % 4u == 1u) || (bass_pat(rb) == 3u && i % 4u != 2u)
                       ? 0 : 2;
        for (i = 0; i < (uint32_t)n; i++) {
            uint32_t b = i * 4u / (uint32_t)n;
            if ((fill_now(rb, 3) && b == 3u) || build_breath(b) || !filter_in(PART_BASS, b) || (fake && b))
                out[i] = 0;           /* (a fill's beat, the breath, not in yet; FAKE's: its first beat only) */
        }
        if (kick_fill(rb) == KF_ROLL || kick_fill(rb) == KF_DOUBLE)   /* the last beat: the kick's (DOUBLE: K-B-B-K) */
            for (i = (uint32_t)n * 3u / 4u; i < (uint32_t)n; i++)
                out[i] = kick_fill(rb) == KF_DOUBLE && !fill_now(rb, 3) && (n == 16 ? i == 13u || i == 14u
                                                                                    : i == 19u || i == 21u) ? 2 : 0;
        break;
    case LANE_PERC:
        if (fake) {                    /* the false drop: a beat, then the clap's sixteenths */
            for (i = 4; i < 16u; i++)
                out[i] = (uint8_t)(1u + (i >= 8u) + (i >= 12u));
        } else if (build && s.bk == PS_BUILD_POLY) {
            out[4] = out[12] = 3;
            if (build_breath(3))
                out[12] = 0;
        } else if (build && s.bk == PS_BUILD_ACID) {   /* ACID: the hats on the offbeats */
            for (i = 2; i < 16u; i += 4u)
                out[i] = build_breath(i / 4u) ? 0 : 2;
        } else if (build && !gro) {    /* the roll (KICK's in the kick's lane) */
            if (s.bk != PS_BUILD_KICK)
                n = lane_roll(out, 1u);
        } else if (groove || gro) {
            static const uint8_t HAT[4] = {1, 2, 0, 2};
            for (i = 0; i < 16u; i++) {
                uint32_t j = i % 4u;
                if (j != 2u && s.out != 1u && par[P_HATS] > 0)
                    out[i] = HAT[j];
                if (j == 2u && bar >= 8u && s.out != 2u && par[P_HATS] > 0)
                    out[i] = 3;
                if ((bass_pat(rb) >= PAT_CHILL0 ? clap_at(rb, i)
                     : half_slow(rb) ? (bass_pat(rb) == 4u ? (rb & 1u) && i == 0u : i == 8u)
                     : bass_pat(rb) == 4u ? i == 8u : i == 4u || i == 12u) && bar >= 16u && s.out != 3u)
                    out[i] = 3;   /* (the clap; HALF's shape: on 3 only) */
            }
            if (groove && fill_now(rb, 3))
                for (i = 12; i < 16u; i++)
                    out[i] = (uint8_t)(1u + (i - 12u) / 2u + (i == 15u));
            for (i = 0; i < 16u; i++)  /* (the breath; FILTER's not in yet) */
                if (build_breath(i / 4u) || !filter_in(PART_PERC, i / 4u))
                    out[i] = 0;
        }
        break;
    case LANE_LINE:                    /* (B's where A rests: 0x80 over its height) */
        if (ln.playing)
            for (i = 0; i < 16u; i++) {
                uint32_t k = (rb % 2u) * 16u + i;
                if (ln_a_on(w, k))
                    out[i] = (uint8_t)(1 + clampi(ln_note(w, k) + 2, 0, 30));
                else if (lb_on(w, k))
                    out[i] = (uint8_t)(0x80u | (uint32_t)(1 + clampi(lb_note(w, k) + 2, 0, 30)));
            }
        break;
    case LANE_EVENTS:
        if ((bar >= 4u || s.drops) && (s.sec != SEC_BUILD || (chill_heard() && !s.ib)))
            for (i = 0; i < 16u; i++) {
                uint32_t sl = ev.at[(rb % 4u) * 16u + i];
                if (sl < ev.density)
                    out[i] = 2;
            }
        break;
    }
    if (lane <= LANE_LINE)             /* STRIP: what the desk has out, empty (LANE_* as PART_*) */
        for (i = 0; i < (uint32_t)n; i++)
            if (strip_mask(i * 4u / (uint32_t)n) >> lane & 1u)
                out[i] = 0;
    return n;
}
int ps_line_range(void) { return ln_range(&W[world]) + 8; }   /* (+2 below the register, Dark's +6 above) */

void ps_init(void)
{
    int k;
    want_world = world = 2;            /* COLD SIGNAL */
    grit_init();
    tanh_init();
    morph_wait = 0;
    want_play = playing = 1;
    for (k = 0; k < P_NPARAMS; k++)
        par[k] = PAR[k].def;
    s.k_t = s.b_t = -1.0f;
    s.h_t = s.o_t = s.c_t = s.r_t = -1.0f;
    s.h_k = s.o_k = s.c_k = s.r_k = 1.0f;
    s.h_a = s.o_a = 0.0001f;
    s.k_ty = KICK_TYPE[0];
    s.p_w[0] = s.p_w[3] = 1.0f;
    s.gap_g = 1.0f;
    s.rng = 0x9E3779B9u;
    s.lim = 1.0f;
    c2_init();
    for (k = 0; k < EV_NVOICE; k++)
        ev.v[k].t = -1.0f;
    LNA.t = LNB.t = -1.0f;
    ln.b_rng = 0x6C8E9CF5u;            /* (B's own dice) */
    ln.b_type = 0;                     /* (SAME) */
    ln.b_g = 1.0f;
    ln.auto_mode = LB_ANS_H;
    ln.rf_rng = 0x3C6EF372u;           /* (the riff's own dice) */
    ln.style = LS_AUTO;
    ln.auto_style = LS_SPARSE;
    wind.world = 2, wind.gave = 0;
    LNA.nz = 0x2545F491u, LNB.nz = 0x7A5B9C11u;   /* (the winds' breath: each voice's own dice) */
    rf_draw();
    ev.last_type = -1;
    ev.rk = -1;
    ev.lastk = -1;
    ps_ui.thrown_type = -1;
    s.tick = 0;
    s.next = 0.0f;
}

void ps_world(int w) { want_world = (int)((unsigned)w % PS_NWORLD); }
void ps_play(int on) { want_play = on != 0; }
void ps_play_now(int on) { want_play = playing = on != 0; }   /* (the engine not rendering: the boot) */
void ps_chill(int on) { want_chill = on != 0; }
void ps_restart(void) { restart_n++; }
void ps_ext_bpm(float bpm) { ext_bpm = bpm; }
int ps_playing(void) { return playing; }
int ps_late(int p) { return late_at(p) >= 0; }   /* one of LATE's (every other: at once, or within a bar) */
/* a late knob as the music last took it (stopped, or no tick yet: as set) */
int ps_taken(int p) { return playing && s.tick && ps_late(p) ? par_used[late_at(p)] : ps_get(p); }
int ps_build_kind_taken(void)
{
    int k = playing && s.tick ? build_used : build_want;
    return ps_build_ok(k, want_chill) ? k : PS_BUILD_AUTO;   /* (as ps_build_kind_now) */
}
int ps_build_end_taken(void)
{
    int k = playing && s.tick ? end_used : end_want;
    return ps_end_ok(k, want_chill) ? k : PS_END_AUTO;
}
int ps_bar(void) { return (int)(s.tick / TPBAR); }
int ps_bpm_with(int tempo)
{
    float e = ext_bpm, a = auto_bpm, b = e > 0.0f ? e : a > 0.0f ? a : W[want_world].bpm + (float)tempo;
    return (int)(fm_maxf(b, PS_BPM_MIN) + 0.5f);   /* (never under the floor) */
}
int ps_bpm(void) { return ps_bpm_with(par[P_TEMPO]); }
int ps_root(void) { return auto_root ? auto_root : W[want_world].root + par[P_ROOT]; }
/* a MODE turned while it plays, its glide not begun: the next bar's (no clock; not as PLAY begins) */
static int mtg_due(void)
{
    return playing && ext_bpm <= 0.0f && s.tick > 0u && ps_world_is_chill(want_world) != ps_world_is_chill(world);
}
int ps_bpm_now(void) { return mtg.on || wtg.on || mtg_due() ? (int)(m.bpm + 0.5f) : ps_bpm(); }
int ps_tempo_glide(void) { return mtg.on; }
#ifdef PLAT_HOST
int ps_host_wglide(void) { return wtg.on; }
#endif
void ps_auto_bpm(float bpm) { auto_bpm = bpm; }
void ps_auto_root(int note) { auto_root = note; }
void ps_stage(int w, int root) { stage = w < 0 ? 0u : 1u + (unsigned)w % PS_NWORLD + ((uint32_t)(root & 255) << 8); }
void ps_stage_bar(int w, int root) { stage = 1u + (unsigned)w % PS_NWORLD + ((uint32_t)(root & 255) << 8) + (1u << 31); }
int ps_world_now(void) { return want_world; }
int ps_world_playing(void) { return world; }
int ps_world_bpm(int w) { return (int)W[(unsigned)w % PS_NWORLD].bpm; }
int ps_world_root(int w) { return W[(unsigned)w % PS_NWORLD].root; }
void ps_cue(int how)
{
    if (how == PS_CUE_DROP)
        drop_n++;
    else if (how == PS_CUE_BUILD)
        build_n++;
    else if (how == PS_CUE_INTRO) {    /* (a break's cue too: an intro is one) */
        intro_n++;
        cue_n++;
    } else
        cue_n++;
}
void ps_intro_len(int bars) { intro_len = bars < 4 ? 4 : bars > 32 ? 32 : bars; }
void ps_play_intro(int bars) { play_intro = bars < 0 ? 0 : bars > 32 ? 32 : bars; }
int ps_intros(void) { return (int)intros_n; }
int ps_intro(void) { return s.intro; }
int ps_section(void) { return s.sec; }
int ps_stat(int which)
{
    const world_t *w = &W[world];
    int r = 0;
    uint32_t i;
    if (which == 30) {                 /* the events sounding drawn out (LONG's: a second or more) */
        int k;
        for (k = 0; k < EV_NVOICE; k++)
            r += ev.v[k].t >= 0.0f && ev.v[k].dur >= 1.0f;
        return r;
    }
#ifdef PLAT_HOST
    switch (which) {                   /* (FUNK's) */
    case 31: return hf.ghosts;
    case 32: return hf.pops;
    case 33: return hf.octpops;
    case 34: return hf.swing_pct;
    case 36: return hf.cuts;
    case 37: return (int)fm_floorf(12.0f * fm_log2f(cf.a_inc[0] * PS_SR / note_hz(m.root + s.lift)) + 0.5f);
    case 38: return hf.off_scale;
    case 39: return hf.line_wah;
    case 40: return hf.bass_gate;
    case 41: return (int)(cf.b_lp * 100.0f + 0.5f);
    }
#endif
    if (which == 7)
        return fx.out;
    if (which == 8)
        return s.gap | fx.gap_req << 1 | fx.half << 2;
    if (which >= 15) {                 /* the line's second voice */
        if (which == 16)
            return lb_mode();
        if (which == 20)
            return ln_riff();
        if (which == 23)
            return ln_style_now();
        if (which == 24) {             /* the riff's held notes */
            for (i = 0; i < LN_STEPS; i++) {
                uint32_t st, len;
                r += rf_lay(i, &st, &len) && len >= 2u;
            }
            return r;
        }
        if (which >= 21) {             /* the riff's steps (of the 32) jumping off the pedal; doubled */
            for (i = 0; i < LN_STEPS; i++)
                r += ln_on(w, i) && (which == 21 ? !rf_ped(rf_k(i)) : rf_double(rf_k(i)));
            return r;
        }
        if (which == 17)
            return (int)ln.b_hits;
        for (i = 0; i < LN_STEPS; i++)
            r += which == 15 ? lb_on(w, i) : which == 18 ? ln_a_on(w, i) && lb_on(w, i) : ln_a_on(w, i);
        return r;
    }
    if (which >= 9)
        return which == 9 ? fx.auto_held | (fx.auto_key >= 0 ? 1 << fx.auto_key : 0) : which == 10 ? fx.auto_out | (fx.auto_atm < 0.5f ? 1 << PART_ATMOS : 0)
               : which == 11 ? ag_do : which == 12 ? (int)ag_thrown
               : which == 13 ? (int)ag_lights() : (int)(fx.auto_atm * 100.0f + 0.5f);
    if (which <= 3)
        return which == 0 ? (int)ev.fired : which == 1 ? ev.nmem : which == 2 ? ev.last_type : (int)ln.drawn;
    for (i = 0; i < LN_STEPS; i++)     /* the line's steps as heard now: 4 on, 5 the highest note, 6 sliding */
        r = which == 4 ? r + ln_on(w, i) : which == 5 ? (i && r > ln_note(w, i) ? r : ln_note(w, i))
                                                     : r + ln_slide(w, i);
    return r;
}
const char *ps_event_name(int type)
{
    return type >= EV_NTYPE ? KEY_SOUND[(unsigned)(type - EV_NTYPE) % 16u].name : EV_NAME[(unsigned)type % EV_NTYPE];
}
int ps_rhythm(void) { return ev.rk; }
const char *ps_rhythm_name(int k)
{
    static const char *const N[11] = {"3/16", "1/8", "1/8T", "CLIMB", "FALL", "WANDER", "SCATTER", "LEAP", "RISER",
                                      "DOWN", "LONG"};
    return k >= 0 && k < 27 && key_black(k) ? (want_chill && key_blacki(k) == 2 ? "3/32" : N[key_blacki(k)]) : "";
                                       /* (CHILL: 3/32 on 1/8T's key, events.c key_iv) */
}

static void mtg_begin(void)            /* a glide from the tempo now to want_world's: two bars and on to a bar's first */
{
    mtg.from = m.bpm;
    mtg.t0 = s.tick;
    mtg.t1 = (s.tick + 3u * TPBAR - 1u) / TPBAR * TPBAR;
    mtg.to = (uint8_t)want_world;
    mtg.on = 1;
#ifdef PLAT_HOST
    host_mtg_n++;
    host_mtg_mid = 0.0f;
#endif
}

static void mods(const world_t *w)     /* the macros and the moved tempo and root, as a block begins */
{
    m.energy = (float)(par[P_ENERGY] - 50) / 50.0f;
    m.detail = (float)(par[P_DETAIL] - 50) / 50.0f;
    {   /* the third knob: PSY's Dark, CHILL's FUNK (by the world playing: a MODE turn's glide keeps the old's) */
        float d = (float)(par[P_DARK] - 50) / 50.0f;
        int chill = ps_world_is_chill(world);
        m.dark = chill ? 0.0f : d;
        m.funk = chill ? fm_clampf(d + (float)w->funk / 50.0f, -1.0f, 1.0f) : 0.0f;   /* (a part's own on top) */
        m.round = fm_maxf(-m.funk, 0.0f);
        m.tone = fm_clampf(2.0f * m.funk, 0.0f, 1.0f);
        m.groove = fm_clampf(2.0f * m.funk - 1.0f, 0.0f, 1.0f);
        m.swing = SWING_MAX * m.groove;
    }
    m.drift = (float)par[P_DRIFT] / 100.0f;
    m.root = auto_root ? auto_root : w->root + par[P_ROOT];
    {
        int to = want_world;
        float b = auto_bpm > 0.0f ? auto_bpm : (mtg.on ? W[to].bpm : w->bpm) + (float)par[P_TEMPO];
        if (mtg.on && (ext_bpm > 0.0f || !playing))
            mtg.on = 0;                /* (a clock's tempo, a stop: at once) */
        if (mtg.on) {                  /* a MODE turn: on its way from the old world's tempo */
            float f;
            if (to != mtg.to) {        /* another world meanwhile: on from the tempo now (MODE turned: two bars anew) */
                if (ps_world_is_chill(to) != ps_world_is_chill(mtg.to))
                    mtg_begin();
                else
                    mtg.from = m.bpm, mtg.t0 = s.tick, mtg.to = (uint8_t)to;
            }
            f = s.tick >= mtg.t1 ? 1.0f : (float)(s.tick - mtg.t0) / (float)(mtg.t1 - mtg.t0);
            if (f < 1.0f)
                b = mtg.from + (b - mtg.from) * f;
            else if (to == world)      /* (there, and its world heard: else held till the bar's first) */
                mtg.on = 0;
#ifdef PLAT_HOST
            if (mtg.on && f >= 0.5f && host_mtg_mid == 0.0f)
                host_mtg_mid = b;
#endif
        }
        if (wtg.on) {                  /* from a chill world to another */
            if (!playing || ext_bpm > 0.0f || auto_bpm > 0.0f || mtg.on || s.tick < wtg.t0 || s.tick >= wtg.t1)
                wtg.on = 0;
            else
                b = wtg.from + (b - wtg.from) * (float)(s.tick - wtg.t0) / (float)(wtg.t1 - wtg.t0);
        }
        m.bpm = fm_maxf(ext_bpm > 0.0f ? ext_bpm : b, PS_BPM_MIN);
#ifdef PLAT_HOST
        if (playing && s.tick > 0u && fm_maxf(m.bpm - host_bpm_was, host_bpm_was - m.bpm) > host_bpm_jump)
            host_bpm_jump = fm_maxf(m.bpm - host_bpm_was, host_bpm_was - m.bpm);
        host_bpm_was = m.bpm;
#endif
    }
}

/* a build's bars but FAKE's last (its false drop's) */
static uint32_t build_len(void) { return s.bk == PS_BUILD_FAKE && s.sec_len > 1u ? s.sec_len - 1u : s.sec_len; }
/* its ending's beats (its last bar's last: VOID the bar, or two in a 2-bar build; TAPE, ECHO two; the rest one), at
 * beat here (FAKE: before its false drop) */
static int build_end(uint32_t beat)
{
    uint32_t n = s.be == PS_END_VOID ? (build_len() > 2u ? 4u : 2u) : s.be == PS_END_TAPE || s.be == PS_END_ECHO ? 2u : 1u;
    return s.sec == SEC_BUILD && s.sec_bar + 1u == build_len() && beat + n >= 4u;
}
static int build_breath(uint32_t beat)   /* silent here: its ending's (BREATH, PICKUP its last beat; VOID its beats;
                                          * ECHO its last; RUSH, TAPE, REVERSE none: the music goes on beneath) */
{
    return build_end(beat) && s.be != PS_END_RUSH && s.be != PS_END_TAPE && s.be != PS_END_REVERSE &&
           (s.be != PS_END_ECHO || beat == 3u);
}
static int build_fake(void) { return s.sec == SEC_BUILD && s.bk == PS_BUILD_FAKE && s.sec_bar >= build_len(); }
static int build_grooves(void)         /* the groove goes on through it (FILTER: by turns; STUTTER: repeated; HALF:
                                        * in half time; STAIRS: rising; GATE: cut; DUB, STRIP: at the desk) */
{
    return s.sec == SEC_BUILD && (s.bk == PS_BUILD_FILTER || s.bk == PS_BUILD_STUTTER || s.bk == PS_BUILD_HALF ||
                                  s.bk == PS_BUILD_STAIRS || s.bk == PS_BUILD_GATE || s.bk == PS_BUILD_DUB || s.bk == PS_BUILD_STRIP);
}
/* STRIP: the parts the desk has out at beat of this bar, a turn each quarter of the build: the drums; the bass; the
 * line and the kick; all but the line. (The events, the atmos stay. The drop: all back.) */
static uint8_t strip_mask(uint32_t beat)
{
    static const uint8_t DESK[4] = {1u << PART_KICK | 1u << PART_PERC, 1u << PART_BASS, 1u << PART_LINE | 1u << PART_KICK,
                                    1u << PART_KICK | 1u << PART_BASS | 1u << PART_PERC};
    if (s.sec != SEC_BUILD || s.bk != PS_BUILD_STRIP || !build_len())
        return 0;
    return DESK[clampi((int)((s.sec_bar * 4u + beat) / build_len()), 0, 3)];
}
static int half_build(void) { return s.sec == SEC_BUILD && s.bk == PS_BUILD_HALF; }
/* CHILL: HALF (the key, AUTO PLAY's hand, the build) on a groove in half time or dub already halves that groove: it
 * goes over two bars (the bars in pairs from the phrase's top), at half the pace. (Else HALF there changed nothing, or
 * only DUB's shape: half_slow, slow_at, step, perc_step, ps_lane) */
static int half_slow(uint32_t rb)
{
    return chill_on && (fx.half || fx.auto_half || half_build()) && bass_pat(rb) >= 4u;
}
static int slow_at(uint32_t rb, uint32_t i, int bass)   /* half_slow: sixteenth i of bar rb a kick's (bass: a note's) */
{
    uint32_t r = (rb & 1u) * 16u + i, v = r >> 1;   /* (the groove's sixteenth, every other one of the pair's) */
    if (r & 1u)
        return 0;
    if (bass_pat(rb) >= PAT_CHILL0)
        return GROOVE[(bass_pat(rb) - PAT_CHILL0) % 6u][bass != 0] >> v & 1u;
    if (bass_pat(rb) == 4u)            /* HALF's: the kick on 1 and 3, the bass on the eighths between */
        return bass ? v % 8u && !(v & 1u) : v % 8u == 0u;
    return bass ? v == 2u || v == 6u || v == 12u : v == 0u || v == 10u;   /* DUB's */
}
static int clap_at(uint32_t rb, uint32_t i)   /* a further groove's clap on sixteenth i (HALF: over two bars) */
{
    uint32_t c = GROOVE[(bass_pat(rb) - PAT_CHILL0) % 6u][2], r = (rb & 1u) * 16u + i;
    return half_slow(rb) ? !(r & 1u) && (c >> (r >> 1) & 1u) : (int)(c >> i & 1u);
}
static int acid_build(void) { return s.sec == SEC_BUILD && s.bk == PS_BUILD_ACID; }
/* FILTER's parts come in by turns, not all at once: the kick from its start, the perc from its second quarter, the
 * bass (thinned by then) from its half */
static int filter_in(int part, uint32_t beat)
{
    uint32_t pb = s.sec_bar * 4u + beat;
    return s.bk != PS_BUILD_FILTER || part == PART_KICK || pb >= s.sec_len * (part == PART_PERC ? 1u : 2u);
}

/* a roll's step in ticks at beat pb of the build: quarters for its first quarter, eighths for its second, then
 * sixteenths (TRIPLET: eighth and sixteenth triplets; SINK the other way, slowing) */
static uint32_t roll_every(uint32_t pb)
{
    uint32_t len = build_len(), q = pb < len ? 0u : pb < 2u * len ? 1u : 2u;
    static const uint8_t E[3][3] = {{24, 12, 6}, {24, 8, 4}, {6, 12, 24}};
    uint32_t e = E[s.bk == PS_BUILD_TRIP ? 1 : s.bk == PS_BUILD_SINK ? 2 : 0][q];
    return s.be == PS_END_RUSH && pb + 1u == 4u * len ? e / 2u : e;   /* (RUSH: its last beat twice as fast) */
}
/* POLY's kick: dotted eighths against the bar (from its half dotted sixteenths, its last quarter sixteenths; RUSH's
 * last beat 32nds); *st the beat its grid counts from */
static uint32_t poly_grid(uint32_t pb, uint32_t *st)
{
    uint32_t len = build_len();
    *st = pb < 2u * len ? 0u : pb < 3u * len ? 2u * len : 3u * len;
    return s.be == PS_END_RUSH && pb + 1u == 4u * len ? 3u : *st == 0u ? 18u : *st == 2u * len ? 9u : 6u;
}

/* the kick's length, of the bass's step: never into the bass's first note (a triplet's, the soonest: 4 ticks; HALF's
 * and DUB's 12); DECAY under 50 cutting it short after its drive, of that length */
static void kick_len(const world_t *w)
{
    s.k_len = w->kick_len * s.tick_len * 6.0f / PS_SR;   /* the world's (not a knob's: up to the bass is all it has) */
    if (s.k_long)                      /* HALF's, DUB's: the bass's first note 12 ticks after it (CHILL's slow HALF: 24) */
        s.k_len = fm_minf(w->kick_len * s.tick_len * 12.0f * (float)s.k_long / PS_SR,
                          0.98f * s.tick_len * 12.0f * (float)s.k_long / PS_SR);
    else if (s.k_len > 0.98f * s.tick_len * 4.0f / PS_SR)
        s.k_len = 0.98f * s.tick_len * 4.0f / PS_SR;
}
static void kick_cut(void)
{
    float d = (float)(par[P_KICK_DECAY] - 50) / 50.0f;
    cf.k_cut = d < 0.0f && s.k_len > 0.0f ? -d * 7.0f / s.k_len : 0.0f;
}
static void kick_long(int lng)         /* the kick struck, long (HALF's, DUB's) or not: its length from now, as it sounds */
{
    if (s.k_long != (uint8_t)lng) {
        s.k_long = (uint8_t)lng;
        kick_len(&W[world]);
        kick_cut();
    }
}

/* the build's roll, louder beat by beat: a clap's, or (KICK) the kick's; its last beat silent. POLY: the kick on
 * dotted eighths against the bar (from its half on dotted sixteenths, its last quarter sixteenths), the clap on 2
 * and 4. FAKE's last bar: the drop for a beat (the kick, the bass, the crash), then sixteenths of the clap, rising.
 * FILTER and STUTTER: none (the groove goes on: perc_step) */
static void build_step(uint32_t t, uint32_t beat)
{
    uint32_t len = build_len(), pb = s.sec_bar * 4u + beat;
    if (build_breath(beat))
        return;
    if (s.bk == PS_BUILD_ACID) {       /* ACID: the hats on the offbeats, harder as it goes (the bass: step) */
        if (t == 12u) {
            s.h_t = 0.0f;
            s.h_v = (0.5f + 0.5f * (float)pb / (float)(4u * len)) * (float)par[P_HATS] / 50.0f;
            ps_ui.hits[HIT_PERC]++;
        }
        return;
    }
    if (build_fake()) {
        if (beat == 0u) {
            if (t == 0u) {
                s.x_t = 0.0f;          /* the crash, as if */
                ps_ui.hits[HIT_PERC]++;
            }
        } else if (t % 6u == 0u) {
            s.c_t = 0.0f;
            s.c_v = 0.45f + 0.55f * (float)((beat - 1u) * 4u + t / 6u) / 11.0f;
            ps_ui.hits[HIT_PERC]++;
        }
        return;
    }
    if (s.bk == PS_BUILD_POLY) {
        uint32_t st, grid = poly_grid(pb, &st);
        if (((pb - st) * TPB + t) % grid == 0u) {
            s.k_t = 0.0f;
            s.k_ph = 0.0f;
            kick_long(0);
            ps_ui.hits[HIT_KICK]++;
        }
        if (t == 0u && (beat == 1u || beat == 3u)) {
            s.c_t = 0.0f;
            s.c_v = 0.6f + 0.4f * (float)pb / (float)(4u * len);
            ps_ui.hits[HIT_PERC]++;
        }
        return;
    }
    if (t % roll_every(pb))
        return;
    if (s.bk == PS_BUILD_KICK) {
        s.k_t = 0.0f;
        s.k_ph = 0.0f;
        kick_long(0);
        ps_ui.hits[HIT_KICK]++;
        return;
    }
    s.c_t = 0.0f;
    s.c_v = 0.35f + 0.65f * (float)pb / (float)(4u * len - 1u);
    ps_ui.hits[HIT_PERC]++;
}

/* DUB: its claps thrown into the echo (on the sixteenths below: the bar's last beat first; from the build's half on the
 * second beat too; its last bar four), the spring splashing on a bar's last beat (every other bar, from the half each) */
static void dub_step(uint32_t beat, uint32_t t)
{
    uint32_t len = build_len(), late = 2u * s.sec_bar >= len, last = s.sec_bar + 1u >= len;
    uint32_t at = last ? 1u << 4 | 1u << 10 | 1u << 12 | 1u << 14 : late ? 1u << 4 | 1u << 12 : 1u << 12;
    if (t % 6u)
        return;
    if ((at >> (beat * 4u + t / 6u) & 1u) && par[P_CLAP] > 0) {
        s.c_t = 0.0f;
        s.c_v = (float)par[P_CLAP] / 50.0f;
        s.throw_n = 12;                /* (the clap's length, or so) */
        ps_ui.hits[HIT_PERC]++;
#ifdef PLAT_HOST
        hb.throws++;
#endif
    }
    if (beat == 3u && t == 0u && (late || (s.sec_bar & 1u))) {
        s.splash_n = 12;
        if (!shed)
            fx.clang_n = (uint16_t)(0.004f * PS_SR);   /* the spring struck */
#ifdef PLAT_HOST
        hb.splashes++;
#endif
    }
}

/* bar: since PLAY (the parts come in over the first bars); rb: since the last drop (the phrases) */
static void perc_step(const world_t *w, uint32_t t, uint32_t beat, uint32_t bar, uint32_t rb, int fill)
{
    uint32_t six = t / 6u;             /* the sixteenth in the beat */
    static const float HAT_V[4] = {0.55f, 0.80f, 0.0f, 1.0f};
    float hats = (float)par[P_HATS] / 50.0f;
    if (s.ib)                          /* (an intro's build: no percussion) */
        return;
    if (s.sec == SEC_BUILD && !build_grooves()) {
        build_step(t, beat);
        return;
    }
    if (s.sec == SEC_BUILD) {          /* FILTER, STUTTER: the groove's (FILTER: from its second quarter, the hats harder
                                        * as it rises); its last beat silent */
        if (build_breath(beat) || !filter_in(PART_PERC, beat))
            return;
        if (s.bk == PS_BUILD_FILTER)
            hats *= 1.0f + 0.6f * ((float)s.sec_bar * 4.0f + (float)beat) / (float)(4u * s.sec_len);
        if (s.bk == PS_BUILD_DUB)
            dub_step(beat, t);
    }
    if (s.sec == SEC_BREAK)
        return;
    if (t % 6u) {                      /* between sixteenths: at high Detail, a 32nd flam on the hats now and then */
        if (t % 3u == 0u && six != 2u && m.detail > 0.3f && s.out != 1u && !fill &&
            (float)(rnd() % 100u) < 60.0f * (m.detail - 0.3f)) {
            s.h_t = 0.0f;
            s.h_v = 0.35f * hats;
            ps_ui.hits[HIT_PERC]++;
        }
        return;
    }
    if (t == 0u && beat == 0u && rb % 8u == 0u) {    /* a phrase begins: who sits it out */
        float p = (float)par_take(P_SITOUT) * (1.0f - 0.7f * m.energy);
        s.out = 0;
        if (bar >= 32u && rb > 0u && (float)(rnd() % 100u) < p)   /* (not on a drop's first phrase) */
            s.out = (uint8_t)(1u + rnd() % (w->ride ? 4u : 3u));
        ps_ui.sitting_out = (int8_t)s.out;
    }
    if (fill) {                        /* the fill's beat: a clap roll, rising */
        s.c_t = 0.0f;
        s.c_v = 0.45f + 0.18f * (float)six;
        ps_ui.hits[HIT_PERC]++;
        return;
    }
    if (six != 2u && s.out != 1u && hats > 0.0f) {
        int weak = six == 0u;          /* (on the kick) */
        if (!(weak && m.energy < 0.0f && (float)(rnd() % 100u) < -70.0f * m.energy)) {   /* low Energy: fewer */
            s.h_t = 0.0f;
            s.h_v = HAT_V[six] * hats * (0.85f + 0.15f * (float)(rnd() % 100u) / 100.0f);
            if (m.groove > 0.0f)       /* (FUNK over 75: the swung sixteenths accented, the others back) */
                s.h_v *= six & 1u ? 1.0f + 0.6f * m.groove : 1.0f - 0.3f * m.groove;
            ps_ui.hits[HIT_PERC]++;
        }
    }
    if (six == 2u && bar >= 8u && s.out != 2u && hats > 0.0f) {
        s.o_t = 0.0f;
        s.o_v = hats > 1.0f ? 1.0f : hats;
        ps_ui.hits[HIT_PERC]++;
    }
    if ((bass_pat(rb) >= PAT_CHILL0 ? clap_at(rb, beat * 4u + six)
         : six == 0u && (half_slow(rb) ? (bass_pat(rb) == 4u ? (rb & 1u) && beat == 0u : beat == 2u)   /* (slow: the
                                        * groove's clap over two bars) */
                         : half_build() || bass_pat(rb) == 4u ? beat == 2u : beat == 1u || beat == 3u)) &&
        bar >= 16u && s.out != 3u) {
        s.c_t = 0.0f;
        s.c_v = (float)par[P_CLAP] / 50.0f;
        ps_ui.hits[HIT_PERC]++;
    }
    if (w->ride && six % 2u == 0u && bar >= 24u && s.out != 4u) {
        s.r_t = 0.0f;
        s.r_v = six == 2u ? 1.0f : 0.6f;
    }
    if (m.groove > 0.0f && bar >= 16u && s.out != 3u) {   /* FUNK over 75: ghost claps, quiet, on the last sixteenth
                                        * of beat 2, then (88) of beat 4 and (from 88 too) of beat 3 */
        uint32_t x = beat * 4u + six;
        if (x == 7u || (x == 15u && m.groove >= 0.25f) || (x == 11u && m.groove >= 0.5f)) {
            s.c_t = 0.0f;
            s.c_v = (0.18f + 0.14f * m.groove) * (float)par[P_CLAP] / 50.0f;
            ps_ui.hits[HIT_PERC]++;
#ifdef PLAT_HOST
            hf.ghosts++;
#endif
        }
    }
}

/* The lengths' sway: FILLS, BUILD and GAP give the usual length, DRIFT how often it is the next one down or up
 * instead. Dice of their own, a hash of where and which (the music's own dice stay as they were): at DRIFT 0 the
 * lengths are the knobs' exactly. */
static float vary_u(uint32_t at, uint32_t salt)   /* 0..1, the same for the same place */
{
    uint32_t x = at * 0x9E3779B9u ^ salt ^ s.drops * 0x85EBCA6Bu;
    x ^= x >> 16;
    x *= 0x7FEB352Du;
    x ^= x >> 15;
    x *= 0x846CA68Bu;
    x ^= x >> 16;
    return (float)(x >> 8) / 16777216.0f;
}

static int vary_step(uint32_t at, uint32_t salt, float p)   /* -1, 0 or +1: down or up with p/2 each */
{
    float u = vary_u(at, salt);
    return u < 0.5f * p ? -1 : u < p ? 1 : 0;
}

#define VARY_P (0.6f * m.drift)        /* (DRIFT 50: three lengths in ten another) */

static int fill_now(uint32_t bar, uint32_t beat)   /* this beat a fill's (the bass rests) */
{                                      /* FILLS' period, each 32 bars: its own, or half or twice it */
    static const uint8_t EVERY[6] = {0, 32, 16, 8, 4, 4};
    int k = clampi(par[P_FILLS], 0, 4);
    uint32_t e;
    if (!k || beat != 3u)
        return 0;
    k += vary_step(bar / 32u, 0xF111u, VARY_P);   /* (a longer period: a step down the list) */
    e = k <= 0 ? 64u : EVERY[k];
    return bar % e == e - 1u;
}

static void enter(int sec, uint32_t len)
{
    s.intro = 0;                       /* (an intro: enter_intro, after) */
    s.ib = 0;                          /* (a build from one: enter_build, after) */
    s.sec = (uint8_t)sec;
    s.sec_bar = 0;
    s.sec_len = len;
    s.kit_bars = 0;                    /* (the kit's shape: the groove's only) */
    s.strip = s.throw_n = s.splash_n = 0;
    ag_section(sec);
}

static void enter_intro(uint32_t len)  /* an intro: a break, deeper, len bars (then its build) */
{
    if (s.sec != SEC_BREAK)
        enter(SEC_BREAK, len);
    s.sec_len = len;
    s.intro = 1;
    intro_len = 16;                    /* (AUTO's length: for this one only) */
    intros_n++;
}

static void enter_build(const world_t *w)   /* a build: BUILD's bars, its kind (AUTO: by the world's leaning, not the
                                             * last one again), of those its mode has */
{
    int chill = chill_heard();
    int k;
    if (s.intro) {                     /* from an intro: one bar, quiet and dubby, no roll, no riser, no ending of
                                        * its own, whatever BUILD says */
        enter(SEC_BUILD, 1u);
        s.ib = 1;
        s.bk = s.be = 0u;
        ps_ui.build_kind = ps_ui.build_end = 0;
        return;
    }
    build_used = build_want;
    k = ps_build_ok(build_want, chill) ? build_want : PS_BUILD_AUTO;
    if (k == PS_BUILD_AUTO) {
        uint32_t sum = 0, r, i;
        for (i = 0; i < PS_NBUILD - 1u; i++)
            sum += s.bk == PS_BUILD_ROLL + (int)i || !ps_build_ok(PS_BUILD_ROLL + (int)i, chill) ? 0u : w->bk[i];
        r = sum ? rnd() % sum : 0u;
        for (i = 0; i < PS_NBUILD - 1u; i++) {
            uint32_t p = s.bk == PS_BUILD_ROLL + (int)i || !ps_build_ok(PS_BUILD_ROLL + (int)i, chill) ? 0u : w->bk[i];
            if (r < p)
                break;
            r -= p;
        }
        k = PS_BUILD_ROLL + (int)(i < PS_NBUILD - 1u ? i : 0u);
    }
    s.bk = (uint8_t)k;
    ps_ui.build_kind = (int8_t)k;
    end_used = end_want;
    k = ps_end_ok(end_want, chill) ? end_want : PS_END_AUTO;   /* its ending (AUTO: any but the last) */
    if (k == PS_END_AUTO) {
        if (chill) {                   /* (no RUSH, no VOID) */
            uint32_t n = 0, r;
            for (k = PS_END_BREATH; k < PS_NEND; k++)
                n += k != s.be && ps_end_ok(k, 1);
            r = rnd() % n;
            for (k = PS_END_BREATH; k < PS_NEND - 1; k++)
                if (k != s.be && ps_end_ok(k, 1) && !r--)
                    break;
        } else {
            k = PS_END_BREATH + (int)(rnd() % (s.be >= PS_END_BREATH ? PS_NEND - 2u : PS_NEND - 1u));
            if (s.be >= PS_END_BREATH && k >= s.be)
                k++;
        }
    }
    s.be = (uint8_t)k;
    ps_ui.build_end = (int8_t)k;
#ifdef PLAT_HOST
    {
        uint32_t b = 1u << s.bk;
        hb.n++;
        hb.dub += s.bk == PS_BUILD_DUB;
        hb.strip += s.bk == PS_BUILD_STRIP;
        hb.heavy += (b & (BK(KICK) | BK(TRIP) | BK(STUTTER) | BK(POLY) | BK(FAKE) | BK(ACID) | BK(GATE))) != 0u;
        hb.loud += s.be == PS_END_RUSH || s.be == PS_END_VOID;
        hb.fav += (b & (BK(DUB) | BK(STRIP) | BK(FILTER) | BK(HALF))) != 0u;
    }
#endif
    float u = vary_u(s.builds++, 0xB111u);   /* its length swayed: longer as the rest (p/2), shorter a third as often */
    int d = u < VARY_P / 6.0f ? -1 : u >= 0.5f * VARY_P && u < VARY_P ? 1 : 0;
    enter(SEC_BUILD, BUILD_BARS[clampi(par_take(P_BUILD_LEN) + d, 0, 2)] +
                     (k == PS_BUILD_FAKE));   /* (FAKE: its false drop's bar) */
}

static void drop(uint32_t bar)         /* on this bar's first tick: the groove again, a shade other */
{
    enter(SEC_MAIN, 0);
    s.origin = s.last_drop = bar;
    s.drops++;
    {                                  /* another of the bass's colours; or, less often the higher DRIFT, the same */
        uint32_t n = ntypes(PART_BASS), r = rnd() % (n - 1u);
        if (vary_u(0u, 0xBA55u) >= 0.4f * (1.0f - m.drift))
            s.type[PART_BASS] = (uint8_t)((s.type[PART_BASS] + 1u + r) % n);
    }
    s.out = 0;
    ps_ui.sitting_out = 0;
    kit_morph(1.0f);                   /* (MORPH: now and then the kit too) */
    s.x_t = 0.0f;                      /* the crash */
    ps_ui.hits[HIT_PERC]++;
}

static int drop_next(void)             /* the bar about to begin is a drop's (as section_bar will have it) */
{
    return drop_n != s.drop_seen || (s.sec == SEC_BUILD && s.sec_bar + 1u >= s.sec_len);
}
static void section_bar(const world_t *w, uint32_t bar)   /* a bar begins: the cues, and what comes on its own */
{
    uint32_t cue = cue_n, dn = drop_n, bn = build_n, in = intro_n;
    int brk = cue != s.cue_seen, now = dn != s.drop_seen, build = bn != s.build_seen, intro = in != s.intro_seen;
    s.intro_seen = in;
    s.cue_seen = cue;
    s.drop_seen = dn;
    s.build_seen = bn;
    s.sec_bar++;
    if (now) {
        drop(bar);
        return;
    }
    if (s.sec == SEC_MAIN) {
        uint32_t rb = bar - s.origin;
        if (rb && rb % 32u == 0u) {    /* (BREAKS and GAP decide here, below) */
            par_take(P_BREAKS);
            par_take(P_GAP);
        }
        if (build)                     /* a build straight from the groove */
            enter_build(w);
        else if (brk && intro)
            enter_intro((uint32_t)intro_len);
        else if (brk)
            enter(SEC_BREAK, 0);
        else if (par[P_BREAKS] > 0 && rb && rb % 32u == 0u && bar - s.last_drop >= GAP_BARS[clampi(par[P_GAP] + vary_step(0u, 0x6A90u, VARY_P), 0, 3)] &&
                 (float)(rnd() % 100u) < 70.0f * m.drift * ((float)par[P_BREAKS] / 50.0f)) {
            int k = clampi(par_take(P_BREAK_LEN), 0, 4), d = vary_step(0u, 0xB7EAu, VARY_P);   /* (swayed as BUILD's) */
            uint32_t len = k ? BREAK_BARS[clampi(k + d, 1, 4)]   /* (the world's: half or twice it, 4 to 32) */
                             : (uint32_t)clampi(d < 0 ? w->brk / 2 : d > 0 ? w->brk * 2 : w->brk, 4, 32);
            enter(SEC_BREAK, len);
        }
        if (s.sec == SEC_MAIN && rb && rb % 32u == 0u)   /* a long groove: MORPH now and then, half as likely */
            kit_morph(0.5f);
    } else if (s.sec == SEC_BREAK) {
        if (build || (s.sec_len && s.sec_bar >= s.sec_len))   /* (a break cued in a break: nothing) */
            enter_build(w);
    } else if (s.sec_bar >= s.sec_len) {
        drop(bar);
    }
}

/* CHILL's kick varied: with FILLS on, from bar 16, every fourth bar of the groove takes a kick more (a phrase's last
 * bar two), and now and then, more often with FILLS higher, a bar between too. Where: by a hash of the bar (no dice).
 * Never on the 7th or the 15th sixteenth (FUNK's pops), nor in a bar with one of the twists */
static uint32_t kick_vary(uint32_t rb, uint32_t k)
{
    static const uint8_t AT[4] = {14, 11, 6, 3};
    uint32_t f = (uint32_t)par[P_FILLS], i, j, n;
    if (!f || !ps_world_is_chill(world) || s.sec != SEC_MAIN || mtg.on || rb + s.origin < 16u || rb < 3u)
        return k;
    if (rb % 4u != 3u && vary_u(rb, 0x4B1C0u + (uint32_t)world) >= 0.07f * (float)f)
        return k;
    j = (uint32_t)(vary_u(rb, 0x4B1C1u + (uint32_t)world) * 4.0f);
    n = rb % 8u == 7u ? 2u : 1u;
    for (i = 0; i < 4u && n; i++) {
        uint32_t b = 1u << AT[(j + i) & 3u];
        if (!(k & b)) {
            k |= b;
            n--;
        }
    }
    return k;
}
/* a bar played from masks (1; else 0: as its shape always did): a further groove's, or a bar of the roll, the gallop,
 * the offbeat, HALF or DUB with the kick varied. The bass rests where a kick came in (and, ringing, a sixteenth on) */
static int groove_bar(uint32_t rb, uint32_t *kick, uint32_t *bass)
{
    static const uint16_t OLD[6][2] = {{0x1111, 0xEEEE}, {0x1111, 0xCCCC}, {0, 0}, {0x1111, 0x4444}, {0x0101, 0x5454},
                                       {0x0401, 0x1044}};
    uint32_t p = bass_pat(rb), k, b, base;
    if (p == 2u || kick_fill(rb) != KF_NONE)
        return 0;
    k = p >= PAT_CHILL0 ? GROOVE[(p - PAT_CHILL0) % 6u][0] : OLD[p][0];
    b = p >= PAT_CHILL0 ? GROOVE[(p - PAT_CHILL0) % 6u][1] : OLD[p][1];
    base = k;
    if (p < 4u && par[P_FILLS] && rb % 32u == 31u)   /* (the 32nd bar's last beat without) */
        base = k &= ~0x1000u;
    k = kick_vary(rb, k);
    if (p < PAT_CHILL0 && k == base)
        return 0;
    b &= ~k;
    if (p >= 4u)
        b &= ~((k & ~base) << 1);
    *kick = k;
    *bass = b;
    return 1;
}

/* CHILL's woody percussion (WOOD, PERC's second page): six sounds synthesised, each a voice of its own, each with its
 * sixteenths in an even bar and an odd one. PATTERN: the world's own (W's wood), off, one sound alone, or a few. In the
 * groove only (a build's too where the groove goes on), the world's own from bar 4. DENSITY under 50 leaves strokes out
 * (each sound's first of a bar stays), over 50 adds soft ones: by a hash of the place, no dice */
#define NWOOD 6u
static const uint16_t WOOD_AT[NWOOD][2] = {
    {0x4488, 0x4448},                  /* BLOCK */
    {0x0441, 0x4841},                  /* LOG */
    {0x1010, 0x9010},                  /* RIM */
    {0x1449, 0x1449},                  /* CLAVE */
    {0x0884, 0x4A04},                  /* UDU */
    {0x5D5D, 0xD5D5},                  /* SHAKER */
};
static const uint8_t WOOD_SET[16] = {0, 0, 0x01, 0x02, 0x04, 0x08, 0x10, 0x20,   /* the sounds of each pattern, bits */
                                     0x03, 0x30, 0x28, 0x32, 0x25, 0x18, 0x07, 0x3F};
const char *ps_wood_name(int v)
{
    static const char *const N[16] = {"WORLD", "OFF", "BLOCK", "LOG", "RIM", "CLAVE", "UDU", "SHAKER",
                                      "FOREST", "CLAY", "SON", "GROVE", "RAIN", "TALK", "HUT", "ALL"};
    return N[(unsigned)v & 15u];
}
/* a sound: its pitch (Hz), its second partial's ratio and share, how fast it falls (s to 1/e), its pitch's bend as it
 * strikes (octaves, gone in ~25 ms), its noise, its level, where it stands (0 left .. 1 right) */
enum { WS_HZ, WS_RATIO, WS_PART, WS_FALL, WS_BEND, WS_NOISE, WS_LEVEL, WS_PAN, WS_N };
static const float WOOD_SND[NWOOD][WS_N] = {
    {820.0f, 2.41f, 0.45f, 0.030f, 0.08f, 0.06f, 0.80f, 0.30f},
    {196.0f, 2.76f, 0.25f, 0.140f, 0.22f, 0.03f, 0.95f, 0.62f},
    {1720.0f, 1.47f, 0.60f, 0.011f, 0.0f, 0.55f, 0.55f, 0.55f},
    {2450.0f, 1.0f, 0.0f, 0.026f, 0.0f, 0.0f, 0.55f, 0.72f},
    {108.0f, 2.02f, 0.18f, 0.190f, -0.55f, 0.10f, 1.00f, 0.40f},
    {5200.0f, 1.0f, 0.0f, 0.045f, 0.0f, 1.0f, 0.55f, 0.66f},
};
static struct {
    float ph[NWOOD][2], e[NWOOD], d[NWOOD], g[NWOOD], v[NWOOD], b[NWOOD], inc[NWOOD];
    float lp, hp;                      /* the noise's filter */
    float lvl;
    uint32_t rng;                      /* its own noise */
    uint8_t on;                        /* the voices sounding, bits */
} wd;
#ifdef PLAT_HOST
static struct { int hits, sounds; float peak, hz; } wdh;
int ps_host_wood(int which)
{
    if (which == 0)
        wdh.hits = wdh.sounds = 0, wdh.peak = 0.0f;
    return which == 1 ? wdh.hits : which == 2 ? wdh.sounds : which == 3 ? (int)(wdh.peak * 1000.0f + 0.5f)
         : which == 4 ? (int)(wdh.hz + 0.5f) : 0;
}
#endif
static void wood_step(const world_t *w, uint32_t t, uint32_t beat, uint32_t bar, uint32_t rb)
{
    int p = par[P_WOOD_PATTERN], own = p == 0, lv = par[P_WOOD_LEVEL], dens = par[P_WOOD_DENSITY];
    uint32_t i = beat * 4u + t / 6u, k, set;
    if (t % 6u || !ps_world_is_chill(world) || s.ib || (own && bar < 4u))
        return;
    if (s.sec != SEC_MAIN && !(build_grooves() && !build_breath(beat) && filter_in(PART_PERC, beat)))
        return;
    if (own)
        p = w->wood;
    set = WOOD_SET[p & 15];
    if (!set)
        return;
    wd.lvl = 0.30f * (float)(lv ? lv : w->wood_level ? w->wood_level : 45) / 100.0f;
    for (k = 0; k < NWOOD; k++) {
        uint32_t m = WOOD_AT[k][rb & 1u], at = rb * 16u + i, salt = 0x300Du + 977u * k;
        float vel, hz;
        if (!(set >> k & 1u))
            continue;
        if (m >> i & 1u) {
            if (dens < 50 && (m & ((1u << i) - 1u)) && vary_u(at, salt) >= (float)dens / 50.0f)
                continue;
            vel = i % 4u == 0u || k == 5u ? 1.0f : 0.78f;
            if (k == 5u && (i & 1u))
                vel = 0.55f;
        } else if (dens > 50 && vary_u(at, salt) < 0.008f * (float)(dens - 50))
            vel = 0.38f;
        else
            continue;
        hz = WOOD_SND[k][WS_HZ] * fm_exp2f((float)par[P_WOOD_TUNE] / 12.0f);
        wd.inc[k] = hz / PS_SR;
        wd.e[k] = 1.0f;
        wd.d[k] = fm_expf(-1.0f / (WOOD_SND[k][WS_FALL] * PS_SR));
        wd.b[k] = WOOD_SND[k][WS_BEND];
        wd.v[k] = vel;
        if (wd.g[k] < 0.001f)          /* (still sounding: on from where its wave is, no click) */
            wd.ph[k][0] = wd.ph[k][1] = 0.0f;
        wd.on |= (uint8_t)(1u << k);
#ifdef PLAT_HOST
        wdh.hits++;
        wdh.sounds |= 1 << k;
        wdh.hz = hz;
#endif
    }
}

/* the bass's turns: at a phrase's end, two beats a few notes off the root (semitones, by the sixteenth; the offbeat's
 * one note takes the last). Up only: below the root is too low to hear. The second beat is the last the bass sounds
 * (before a fill or ROLL: a beat earlier) */
static const int8_t TURN[NTURN][2][4] = {
    {{0, 0, 0, 0}, {1, 1, 1, 1}},      /* STEP: a semitone up, leaning back on the root */
    {{3, 3, 3, 3}, {1, 1, 1, 1}},      /* FALL: a minor third, a semitone, and home */
    {{1, 1, 1, 1}, {3, 3, 3, 3}},      /* CLIMB: the other way */
    {{0, 0, 0, 0}, {7, 7, 7, 12}},     /* FIFTH: a fifth, and the octave last */
    {{0, 0, 0, 12}, {0, 0, 0, 12}},    /* JUMP: each beat's last an octave up */
};

static int bass_turn(uint32_t rb, uint32_t beat, uint32_t t, uint32_t pat)   /* the semitones a turn lifts this note */
{
    uint32_t last;
    if (!s.turn || s.sec != SEC_MAIN || rb % 8u != 7u)
        return 0;
    last = fill_now(rb, 3u) || kick_fill(rb) == KF_ROLL ? 2u : 3u;
    if (beat > last || beat + 1u < last)
        return 0;
    return TURN[(s.turn - 1u) % NTURN][beat + 1u - last][pat == 3u ? 3u : t / 6u];
}

static void turn_draw(const world_t *w, uint32_t rb)   /* a phrase begins: its end turned, and how (dice of their own:
                                                        * the music's stay as they were) */
{
    uint32_t sum = 0, r, i;
    s.turn = 0;
    if (vary_u(rb / 8u, 0x7012Eu + (uint32_t)world) * 100.0f >= (float)w->turn)
        return;
    for (i = 0; i < NTURN; i++)
        sum += w->tk[i];
    r = (uint32_t)(vary_u(rb / 8u, 0x70C1Du + (uint32_t)world) * (float)sum);
    for (i = 0; i < NTURN - 1u && r >= w->tk[i]; i++)
        r -= w->tk[i];
    s.turn = (uint8_t)(1u + i);
}

/* FUNK over 75 on HALF's and DUB's grooves (their notes on the eighths, which swing does not move): an octave pop on
 * a bar's last odd sixteenth, from 88 on its eighth sixteenth too */
static int pop_at(uint32_t rb, uint32_t tick)
{
    uint32_t p = tick % TPBAR;
    uint32_t pat = bass_pat(rb);       /* (CHILL's further grooves: none, their own sixteenths swing) */
    return m.groove > 0.0f && (p == 15u * 6u || (p == 7u * 6u && m.groove >= 0.5f)) && pat < PAT_CHILL0 &&
           (fx.half || fx.auto_half || half_build() || pat >= 4u);
}
static void bass_go(const world_t *w, float len, float room, int note)   /* the bass strikes: its gate of len ticks,
                                        * its room room ticks (the tempo's, as swung), its note over the root */
{
#ifdef PLAT_HOST
    hf.cuts += s.b_t >= 0.0f;
#endif
    s.b_t = 0.0f;
    s.b_cph = s.b_mph = 0.0f;          /* every note from the same place: the roll is tight */
    s.b_gate = w->gate * cf.b_len * s.tick_len * len / PS_SR;   /* (LENGTH) */
    {   /* room for its 3 ms release before the next */
        float most = fm_minf(0.95f * s.tick_len * room / PS_SR, s.tick_len * room / PS_SR - 0.0035f);
        if (s.b_gate > most)
            s.b_gate = most;
    }
    s.b_inc = note_hz(m.root + s.lift + note) / PS_SR;
#ifdef PLAT_HOST
    hf.bass_gate = (int)(100.0f * s.b_gate * PS_SR / (s.tick_len * len) + 0.5f);
#endif
    ps_ui.hits[HIT_BASS]++;
}
static void bass_pop(const world_t *w)   /* (a short sixteenth, an octave up; no dice) */
{
    float room = ticks_in(s.tick, 6u);
    bass_go(w, fm_minf(room, 4.0f), room, 12);
#ifdef PLAT_HOST
    hf.pops++;
#endif
}

static void bass_note(const world_t *w, uint32_t span, int turn)   /* the bass strikes, its room span ticks; turn: semitones
                                                                    * up (a jump then not) */
{
    int jump = w->jump && rnd() % 100u < w->jump ? ((rnd() & 1u) ? 12 : 7) : 0;
    uint32_t k, rb = s.tick / TPBAR - s.origin;
    float room;
    int up = turn ? turn : jump;
    for (k = 1; k < span; k++)         /* (FUNK: a pop coming: the note ends before it) */
        if (pop_at(rb, s.tick + k)) {
            span = k;
            break;
        }
    room = ticks_in(s.tick, span);     /* (swung: a short sixteenth's is less) */
    /* FUNK over 50: now and then an octave up and clipped, the same places two bars on (a hash of the place) */
    if (m.tone > 0.0f && !up && !acid_build() && vary_u(s.tick % (2u * TPBAR), 0x0C7A5Eu) < 0.35f * m.tone) {
        bass_go(w, 0.6f * (float)span, room, 12);
#ifdef PLAT_HOST
        hf.octpops++;
#endif
        return;
    }
    bass_go(w, (float)span, room, up);
}

static void step(const world_t *w)     /* a tick begins: what strikes on it */
{
    uint32_t t = s.tick % TPB, beat = s.tick / TPB % 4u, bar = s.tick / TPBAR, rb;
    int groove, on, bass_rests, kick_rests, bass;
    uint32_t kf;
    if (s.tick == 0u) {                /* a start: nothing waits */
        unsigned k;
        for (k = 0; k < sizeof LATE; k++)
            par_used[k] = par[LATE[k]];
        build_used = build_want;
        end_used = end_want;
        vpick_used = vpick;
    }
    if (s.tick % TPBAR == 0u) {
        if (par_at_any && bar >= par_at_bar) {   /* the values waiting for this bar: from its first tick */
            unsigned k;
            par_at_any = 0;
            for (k = 0; k < P_NPARAMS; k++)
                if (par_at_on[k]) {
                    par[k] = par_at[k];
                    par_at_on[k] = 0;
                }
#ifdef PLAT_HOST
            host_at_tick = s.tick;
#endif
        }
        section_bar(w, bar);
    }
    ag_step();                         /* AUTO PLAY's hands */
    {   /* STUTTER: the music repeated, a quarter, then an eighth, a sixteenth, a 32nd of it (the buffer's, fx.c) */
        static const uint8_t SL[4] = {24, 12, 6, 3};
        fx.auto_slice = s.sec == SEC_BUILD && s.bk == PS_BUILD_STUTTER && !build_breath(beat)
                      ? SL[clampi((int)((s.sec_bar * 4u + beat) / build_len()), 0, 3)] : 0u;
    }
    {   /* STAIRS: a minor third higher each quarter of it; GATE: all of it cut, quarters to 32nds (not under TAPE's
         * or REVERSE's ending) */
        static const uint8_t SL[4] = {24, 12, 6, 3};
        uint32_t q = s.sec == SEC_BUILD && build_len() ? (uint32_t)clampi((int)((s.sec_bar * 4u + beat) / build_len()), 0, 3)
                                                       : 0u;   /* (no build, no length: nothing divided by it) */
        s.lift = (int8_t)(s.sec == SEC_BUILD && s.bk == PS_BUILD_STAIRS ? 3u * q : 0u);
        fx.auto_gate = (uint8_t)(s.sec == SEC_BUILD && s.bk == PS_BUILD_GATE && !build_breath(beat) &&
                                 !(build_end(beat) && (s.be == PS_END_TAPE || s.be == PS_END_REVERSE)) ? SL[q] : 0u);
        if (fx.auto_gate && s.tick % fx.auto_gate == 0u) {
            fx.ag_el = 0.0f;           /* (a slice begins) */
            fx.ag_len = fx.auto_gate;
        }
    }
    /* the ending's: TAPE, REVERSE the buffer's (from its first beat's tick); ECHO thrown into the echo, as DUB */
    fx.auto_buf = (uint8_t)(!build_end(beat) ? 0 : s.be == PS_END_TAPE ? FX_TAPE : s.be == PS_END_REVERSE ? FX_REVERSE : 0);
    fx.auto_dub = (uint8_t)(build_end(beat) && s.be == PS_END_ECHO);
    if (t % 6u == 0u)
        fx_sixteenth(t == 0u);
    if (t == 0u) {                     /* a fill cued (a black key): this beat */
        s.fill_beat = fx.fill_req;
        fx.fill_req = 0;
    }
    rb = bar - s.origin;
    groove = s.sec == SEC_MAIN;
    on = groove || (build_grooves() && !build_breath(beat)) || (build_fake() && beat == 0u);   /* the kick and the bass */
    bass_rests = !on || fill_now(rb, beat) || s.fill_beat || (!groove && !filter_in(PART_BASS, beat));
    kick_rests = !on;
    kf = beat == 3u ? kick_fill(rb) : KF_NONE;   /* a twist on the last beat: DOUBLE, ROLL */
    s.strip = strip_mask(beat);
    if (s.throw_n)
        s.throw_n--;
    if (s.splash_n)
        s.splash_n--;
    perc_step(w, t, beat, bar, rb, groove && bass_rests && kf != KF_ROLL);   /* (ROLL: the kick's the fill) */
    fx.auto_throw = s.throw_n != 0;
    fx.auto_spring = s.splash_n != 0;
    if (kf == KF_ROLL)
        bass_rests = 1;
    wood_step(w, t, beat, bar, rb);
#ifdef PLAT_HOST
    {
        int was = ps_stat(0);
#endif
    ev_step(w, t, rb, (uint32_t)((s.tick - s.origin * TPBAR) / 6u),
            (bar < 4u && !s.drops) || (s.sec == SEC_BUILD && (s.ib || !chill_heard())));   /* (CHILL: the events
            * play on; an intro's build: as quiet as ever) */
#ifdef PLAT_HOST
        if (s.sec == SEC_BUILD)
            hb.events += (uint32_t)(ps_stat(0) - was);
    }
#endif
    ln_step(w, t, bar, rb, (uint32_t)((s.tick - s.origin * TPBAR) / 6u));
    if (t == 0u && beat == 0u && rb % 8u == 0u && groove && mtg.on) {   /* a phrase in a MODE turn's glide: the old
                                        * world's shape on, no bar of triplets, turn or twist drawn */
        s.trip_at = 255;
        s.turn = 0;
        s.kf = KF_NONE;
    } else if (t == 0u && beat == 0u && rb % 8u == 0u && groove) {   /* a phrase: the bass's shape, now and then another */
        uint32_t r = rnd() % 100u, g = w->gallop, o = g + w->off, h = o + w->half, d = h + w->dub;
        s.pat = (uint8_t)(rb == 0u ? first_pat(w) : r < g ? 1 : r < o ? 3 : r < h ? 4 : r < d ? 5
                          : r < d + w->gpct ? w->groove : 0);
        r = rnd() % 100u;              /* a bar of triplets: the half's end, the 4th bar or the 8th */
        s.trip_at = (uint8_t)(rb != 0u && r < w->trip ? (r & 1u ? 3u : 7u) : 255u);
        s.turn = 0;                    /* the bass's turn as it ends (not in the intro, nor a drop's first phrase) */
        if (bar >= 16u && rb != 0u)
            turn_draw(w, rb);
        s.kf = KF_NONE;                /* the kick's twist as it ends (not in the intro, nor where the 32nd bar's is) */
        if (bar >= 16u && rb != 0u && par[P_FILLS] && rb % 32u != 24u) {
            static const float F[5] = {0.0f, 0.4f, 0.7f, 1.0f, 1.4f};
            float f = F[clampi(par[P_FILLS], 0, 4)], half = w->bpm >= 168.0f ? 40.0f : 20.0f;
            float u = (float)(rnd() % 1000u);
            s.kf = (uint8_t)(u < 80.0f * f ? KF_DOUBLE : u < 130.0f * f ? KF_ROLL : u < 160.0f * f ? KF_BARE
                             : u < (160.0f + half) * f ? KF_HALF : KF_NONE);
            s.kf_bars = (uint8_t)(1u + (rnd() & 1u));
        }
    }
    if (t == 0u && beat == 0u && shape_want != PS_SHAPE_AUTO) {   /* a shape held (GROOVE's ALGORITHM): from this bar */
        static const uint8_t PAT[PS_NSHAPE] = {0, 0, 1, 3, 4, 5, 6, 7, 8, 9, 10, 11};
        s.pat = PAT[(unsigned)shape_want % PS_NSHAPE];
        if (s.pat >= PAT_CHILL0 && !ps_world_is_chill(world))   /* (CHILL's only) */
            s.pat = 0;
        s.trip_at = 255;
    }
    ps_ui.section = (int8_t)s.sec;
    ps_ui.sec_bar = (uint8_t)(groove ? rb % 8u : s.sec_bar);
    ps_ui.sec_len = (uint8_t)(s.sec == SEC_BUILD || s.intro ? s.sec_len : 0u);   /* (a break's: open, 0) */
    ps_ui.drops = s.drops;
    ps_ui.cued = (int8_t)(drop_n != s.drop_seen     ? PS_CUE_DROP
                          : build_n != s.build_seen ? PS_CUE_BUILD
                          : intro_n != s.intro_seen && s.sec == SEC_MAIN ? PS_CUE_INTRO
                          : cue_n != s.cue_seen && s.sec == SEC_MAIN ? PS_CUE_BREAK : 0);
    if (intro_n != s.intro_seen && s.sec == SEC_BREAK && !s.intro && s.sec_bar == 0u) {   /* a break's first bar: it
                                        * becomes the intro, its bars from its start */
        s.intro_seen = intro_n;
        s.cue_seen = cue_n;
        enter_intro((uint32_t)intro_len);
    }
    if (t == 0u)
        vp_beat(beat);                 /* (an intro's clips) */
    if (t == 0u && beat == 3u && fx.gap_req) {   /* GAP (a black key): this bar's last beat silent */
        fx.gap_req = 0;
        s.gap = 1;
    } else if (t == 0u && beat == 0u)
        s.gap = 0;
    if (s.be == PS_END_PICKUP && build_end(beat) && t == 18u) {   /* PICKUP: its last sixteenth, the kick and the bass */
        s.k_t = 0.0f;
        s.k_ph = 0.0f;
        kick_long(0);
        ps_ui.hits[HIT_KICK]++;
        bass_note(w, 6u, 0);
        return;
    }
    if (acid_build()) {                /* ACID: the bass alone, every sixteenth, an octave up every third (its breath:
                                        * none) */
        if (t % 6u == 0u && !build_breath(beat)) {
            bass_note(w, 6u, 0);
            if ((s.sec_bar * 16u + beat * 4u + t / 6u) % 3u == 2u)
                s.b_inc *= 2.0f;
        }
        return;
    }
    if (pop_at(rb, s.tick)) {          /* (FUNK's: a tick HALF's and DUB's grooves strike nothing on) */
        if (!bass_rests)
            bass_pop(w);
        return;
    }
    if (half_slow(rb)) {               /* CHILL's HALF on HALF's or DUB's groove: that groove over two bars, at every
                                        * other tick of these; its notes twice as long, the kick ringing to the bass */
        uint32_t p = (rb & 1u) * TPBAR + s.tick % TPBAR, i;
        if (p % 12u)                   /* (its sixteenths: every 12th tick of the pair) */
            return;
        i = p / 6u % 16u;
        if (slow_at(rb, i, 0)) {
            if (!kick_rests) {
                s.k_t = 0.0f;
                s.k_ph = 0.0f;
                kick_long(2);
                ps_ui.hits[HIT_KICK]++;
            }
        } else if (slow_at(rb, i, 1) && !bass_rests && !(w->skip && rnd() % 100u < w->skip)) {
            uint32_t span = bass_pat(rb) == 4u ? 24u : 48u, gap = 1u, ev;
            if (bass_pat(rb) >= PAT_CHILL0) {   /* (a further groove's: up to its next stroke, the pair's end at most) */
                const uint16_t *g = GROOVE[(bass_pat(rb) - PAT_CHILL0) % 6u];
                ev = (uint32_t)g[0] | g[1];
                i = p / 12u;
                while (i + gap < 16u && !(ev >> (i + gap) & 1u))
                    gap++;
                span = 12u * gap;
            }
            bass_note(w, span, 0);
        }
        return;
    }
    {
        uint32_t gk, gb;
        if (!(fx.half || fx.auto_half || half_build()) && groove_bar(rb, &gk, &gb)) {   /* a further groove, or a bar
                                        * with the kick varied: each stroke's room up to the next one (the bar's end
                                        * at most, for a note) */
            uint32_t six = beat * 4u + t / 6u, ev = gk | gb, gap = 1u, pat = bass_pat(rb);
            if (t % 6u || !(ev >> six & 1u))
                return;
            while (gap < 16u && !(ev >> ((six + gap) & 15u) & 1u))
                gap++;
            if (gk >> six & 1u) {
                if (!kick_rests) {
                    s.k_t = 0.0f;
                    s.k_ph = 0.0f;
                    kick_long(pat >= 4u && gap >= 2u);
                    ps_ui.hits[HIT_KICK]++;
                }
            } else if (!bass_rests && !(w->skip && rnd() % 100u < w->skip))
                bass_note(w, 6u * (six + gap > 16u ? 16u - six : gap), pat < 4u ? bass_turn(rb, beat, t, pat) : 0);
            return;
        }
    }
    if (fx.half || fx.auto_half || half_build() || bass_pat(rb) == 4u) {   /* HALF (a black key held, a build, or the
                                        * shape): half time, the kick on 1 and 3, the bass's roll over two beats (K-B-B-B,
                                        * an eighth each); the kick's twists not */
        uint32_t ht = (beat & 1u) * TPB + t;
        if (ht == 0u) {
            if (!kick_rests) {
                s.k_t = 0.0f;
                s.k_ph = 0.0f;
                kick_long(bass_pat(rb) == 4u);   /* (the shape's: it rings to the bass) */
                ps_ui.hits[HIT_KICK]++;
            }
        } else if (ht % 12u == 0u && !bass_rests && !(w->skip && rnd() % 100u < w->skip))
            bass_note(w, 12u, 0);
        return;
    }
    if (bass_pat(rb) == 5u) {          /* DUB: the kick on 1 and on 3's "and" (sixteenths 0, 10), the bass between (2, 6,
                                        * 12), each note long (to the next kick or note: 24 ticks); the kick's twists not */
        uint32_t six = beat * 4u + t / 6u;
        if (t % 6u)
            return;
        if (six == 0u || six == 10u) {
            if (!kick_rests) {
                s.k_t = 0.0f;
                s.k_ph = 0.0f;
                kick_long(1);
                ps_ui.hits[HIT_KICK]++;
            }
        } else if ((six == 2u || six == 6u || six == 12u) && !bass_rests && !(w->skip && rnd() % 100u < w->skip))
            bass_note(w, 24u, 0);
        return;
    }
    if (t == 0u || (t % 6u == 0u && kf != KF_NONE && kick_at(rb, beat, t))) {   /* (a twist's: its tick the kick's) */
        if (!kick_rests && kick_at(rb, beat, t)) {
            s.k_t = 0.0f;
            s.k_ph = 0.0f;
            kick_long(0);
            ps_ui.hits[HIT_KICK]++;
        }
        return;
    }
    {
        uint32_t pat = kf == KF_DOUBLE ? 0u : bass_pat(rb), roll = pat == 2u ? 4u : 6u;   /* (DOUBLE: K-B-B-K) */   /* triplets: K-b-b-b-b-b; a gallop: K-.-B-B; an
                                                                    * offbeat: K-.-B-. */
        uint32_t span = pat == 3u ? 12u : roll;   /* the room a note has (the offbeat's: to the next kick) */
        bass = t % roll == 0u && !(pat == 1u && t == 6u) && !(pat == 3u && t != 12u);
        if (!bass || bass_rests)
            return;
        if (w->skip && rnd() % 100u < w->skip)   /* a stutter: this one rests */
            return;
        bass_note(w, span, bass_turn(rb, beat, t, pat));
    }
}

static float kick(float dt)
{
    float f0, f, env, x, t = s.k_t, punch = (float)par[P_KICK_PUNCH] / 50.0f * cf.kick_bright;
    const float *ty;
    if (t < 0.0f)
        return 0.0f;
    if (t == 0.0f) {                                /* its type and DRIVE, as it strikes */
        s.k_ty = KICK_TYPE[s.type[PART_KICK]];
        s.k_mph = 0.0f;
        s.k_dr = s.k_ty[KT_DRIVE];
        s.k_cmp = 1.0f;
        if (cf.k_drive != 1.0f) {                   /* its peak kept the type's (and driven harder, denser: a little
                                                     * under it, the loudness about the same) */
            s.k_dr *= cf.k_drive;
            s.k_cmp = fm_tanhf(s.k_ty[KT_DRIVE]) / fm_tanhf(s.k_dr);
            if (cf.k_drive > 1.0f)
                s.k_cmp *= fm_powf(cf.k_drive, -0.32f);
        }
    }
    ty = s.k_ty;
    if (t >= s.k_len) {
        s.k_t = -1.0f;
        return 0.0f;
    }
    f0 = cf.kick_f0;                                /* tuned to the key */
    f = f0 + f0 * (4.0f + 5.0f * punch) * ty[KT_SWEEP] * dec(&s.k_dfall, t, ty[KT_FALL], dt);   /* the pitch falls: Punch,
                                                     * from how high */
    s.k_ph += f * dt;
    if (s.k_ph >= 1.0f)
        s.k_ph -= 1.0f;
    env = dec(&s.k_dbody, t, s.k_len * ty[KT_BODY] * cf.k_body, dt);   /* (DECAY: the body; its end stays the bass's) */
    env *= 1.0f - (cf.k_fade == 1.0f ? t / s.k_len : fm_powf(t / s.k_len, cf.k_fade));   /* to nothing by its end: the
                                                     * bass's place stays clear (DECAY over 50: later) */
    if (t < 0.0002f)                                /* its first 0.2 ms a slope, not a step (the click too) */
        env *= t / 0.0002f;
    if (ty[KT_FM] > 0.0f) {                         /* KNOCK: a modulator a little off the note, its depth falling fast */
        float mo = fm_sin_turns(s.k_mph) * ty[KT_FM] * dec(&s.k_dfm, t, 0.004f, dt) * 0.159155f;
        if ((s.k_mph += f * 1.53f * dt) >= 1.0f)
            s.k_mph -= 1.0f;
        x = fm_sin_turns(s.k_ph + mo) * env;
    } else
        x = fm_sin_turns(s.k_ph) * env;
    x += (t < 0.002f ? 0.35f * punch * ty[KT_CLICK] * (1.0f - t / 0.002f) : 0.0f) * fm_sin_turns(s.k_ph * 7.0f) *   /* the click */
         (t < 0.0002f ? t / 0.0002f : 1.0f);
    if (ty[KT_NOISE] > 0.0f && t < 0.012f) {       /* CRACK: noise, its lows taken off, gone in a few ms (its own dice) */
        float n;
        s.k_nz = s.k_nz * 1664525u + 1013904223u;
        n = (float)(int32_t)s.k_nz * (1.0f / 2147483648.0f);
        s.k_nb += 0.45f * (n - s.k_nb);           /* (its very top rounded: ~4 kHz up, not a sample's steps) */
        x += 0.6f * ty[KT_NOISE] * (0.6f + 0.4f * punch) * (s.k_nb - s.k_nl) * dec(&s.k_dnz, t, 0.0022f, dt) *
             (t < 0.0005f ? t / 0.0005f : 1.0f);
        s.k_nl = s.k_nb;
    }
    s.k_t = t + dt;
    x = tanh_l(x * s.k_dr) * ty[KT_LEVEL] * s.k_cmp;
    return cf.k_cut > 0.0f ? x * fm_expf(-t * cf.k_cut) : x;   /* (DECAY under 50: cut short after the drive) */
}

/* the bass's colours: ratio, bite, how fast the bite closes, and a blip of pitch as it strikes (octaves, gone in ~3 ms)
 *   ROUND BITTEN METAL HOLLOW  as they were
 *   SNAP   bitten hard and closing four times as fast, the pitch knocked up an instant: a click on each note, round
 *          under it
 *   NASAL  the modulator an octave over the note: odd harmonics only, a hollow buzz */
static const float COLOUR[PS_NTYPE][4] = {{1.0f, 1.0f, 1.0f, 0.0f}, {1.0f, 1.35f, 1.0f, 0.0f}, {1.5f, 0.8f, 1.0f, 0.0f},
                                          {0.5f, 1.25f, 1.0f, 0.0f}, {1.0f, 1.9f, 4.0f, 0.6f}, {2.0f, 0.95f, 1.0f, 0.0f}};

/* FUNK's auto-wah over the bass's low-pass: a resonant band sweeping down from each note's strike (its share gliding:
 * the knob turned, no step) */
static float bass_wah(float t, float dt)
{
    float f, x = s.lp;
    s.wah_g += (cf.b_wah - s.wah_g) * 0.002f;
    if (cf.b_wah <= 0.0f && s.wah_g < 0.001f) {
        s.wah_g = s.wah_lo = s.wah_bp = 0.0f;
        return x;
    }
    f = 6.2831853f / PS_SR * (250.0f + 1900.0f * (t >= 0.0f ? dec(&s.b_dwah, t, 0.055f, dt) : 0.0f));
    s.wah_bp += f * (x - s.wah_lo - 0.3f * s.wah_bp);
    s.wah_lo += f * s.wah_bp;
    return (x + 0.45f * s.wah_g * s.wah_bp) * (1.0f + 0.3f * s.wah_g);   /* (the lows whole; the shorter notes' level
                                        * made up) */
}

static float bass(const world_t *w, float dt)
{
    float t = s.b_t, idx, env, x, mo, bite = (float)par[P_BASS_BITE] / 50.0f * COLOUR[s.type[PART_BASS]][1];
    float depth = 0.5f * m.drift * 2.0f;           /* the slow movement's depth: Drift (50: as the world has it) */
    bite *= cf.b_bite;                 /* (FUNK; else 1) */
    if (t < 0.0f) {
        s.lp *= 0.99f;
        return cf.b_wah > 0.0f || s.wah_g > 0.0f ? bass_wah(-1.0f, dt) : s.lp;
    }
    if (t < s.b_gate)
        env = t < 0.001f ? t / 0.001f : 1.0f;
    else {
        env = 1.0f - (t - s.b_gate) / 0.003f;      /* a 3 ms release */
        if (env <= 0.0f) {
            s.b_t = -1.0f;
            env = 0.0f;
        }
    }
    idx = w->index * bite * (1.0f - 0.5f * depth + depth * s.drift);   /* the slow movement opens and closes it */
    idx = idx * dec(&s.b_didx, t, 1.0f / (cf.b_idx_k * COLOUR[s.type[PART_BASS]][2] * (1.0f - 0.8f * cf.acid)), dt) +
          w->floor * bite * cf.b_floor;   /* (DECAY: how fast it closes; ACID: slower, staying open) */
    idx *= 1.0f + 2.5f * cf.acid;      /* (ACID: opening, screaming) */
    mo = fm_sin_turns(s.b_mph);
    x = fm_sin_turns(s.b_cph + idx * mo * 0.159155f) * env;
    {
        float inc = s.b_inc, blip = COLOUR[s.type[PART_BASS]][3];
        if (blip > 0.0f && t < 0.015f)             /* SNAP: the pitch knocked up as it strikes */
            inc *= fm_exp2f(blip * dec(&s.b_dblip, t, 0.003f, dt));
        s.b_cph += inc;
        if (s.b_cph >= 1.0f)
            s.b_cph -= 1.0f;
        s.b_mph += inc * w->ratio * COLOUR[s.type[PART_BASS]][0];
    }
    if (s.b_mph >= 1.0f)
        s.b_mph -= 1.0f;
    if (s.b_t >= 0.0f)
        s.b_t = t + dt;
    x = tanh_l(x * w->drive * (0.5f + (float)par[P_BASS_DRIVE] / 100.0f) * (1.0f + 1.5f * cf.acid));
    s.lp += (x - s.lp) * (cf.b_lp + (1.0f - cf.b_lp) * cf.acid);   /* (Dark: darker; ACID: opening) */
    return cf.b_wah > 0.0f || s.wah_g > 0.0f ? bass_wah(t, dt) : s.lp;
}

#define MASTER_TRIM 0.65f
static float soft(float x)             /* as it is below 0.7, then rounding off towards 1 (never past it) */
{
    float a = fm_fabsf(x), y;
    if (a <= 0.7f)
        return x;
    y = 0.7f + 0.3f * tanh_l((a - 0.7f) * (1.0f / 0.3f));
    return x < 0.0f ? -y : y;
}

static float noise(void) { return (float)(int32_t)rnd() * (1.0f / 2147483648.0f); }

/* the percussion, a sample: l and r added to */
static void perc(const world_t *w, float dt, float *l, float *r)
{
    const float *pt = PERC_TYPE[s.type[PART_PERC]];
    float n = noise(), hp, x, a, src, cn;
    int i;
    for (i = 0; i < 4; i++)            /* the source, moving to the type's over ~3 ms (the hats ring through it) */
        s.p_w[i] += (pt[PT_NOISE + i] - s.p_w[i]) * 0.008f;
    a = fm_clampf(w->hat_hp - cf.p_thin - 0.05f * m.dark + pt[PT_THIN], 0.4f, 0.97f);   /* (TONE over 50: thinner) */
    if (m.round > 0.0f)                /* (FUNK under 50: rounder) */
        a = fm_maxf(a - 0.08f * m.round, 0.4f);
    src = n * s.p_w[0];
    if (s.p_w[1] > 0.0005f) {          /* TIN: six squares, inharmonic */
        static const float SQ[6] = {307.9f, 456.6f, 554.4f, 784.0f, 810.0f, 1200.0f};
        float sq = 0.0f;
        for (i = 0; i < 6; i++) {
            if ((s.p_ph[i] += SQ[i] / PS_SR) >= 1.0f)
                s.p_ph[i] -= 1.0f;
            sq += s.p_ph[i] < 0.5f ? 1.0f : -1.0f;
        }
        src += sq * (1.0f / 6.0f) * s.p_w[1];
    }
    if (s.p_w[2] > 0.0005f) {          /* GRIT: the noise held six samples (about 7 kHz) */
        if (s.p_hc++ % 6u == 0u)
            s.p_nh = n;
        src += s.p_nh * s.p_w[2];
    }
    cn = (n * (1.0f - s.p_w[2]) + s.p_nh * s.p_w[2]) * s.p_w[3];   /* the clap's noise: GRIT's too */
    src *= s.p_w[3];
    /* the hats: noise through two high-passes */
    s.h_hp1 = a * (s.h_hp1 + src - s.h_x1);
    s.h_x1 = src;
    s.h_hp2 = a * (s.h_hp2 + s.h_hp1 - s.h_x2);
    s.h_x2 = s.h_hp1;
    hp = s.h_hp2;
    s.p_sw += ((pt[PT_ATTACK] > 0.0f ? 1.0f : 0.0f) - s.p_sw) * 0.008f;
    if (s.p_sw > 0.0005f) {            /* SEED: the hats from a band round 4.5 kHz instead */
        float hi = src - s.p_slow - 0.4f * s.p_sband;   /* (~4.5 kHz, narrow) */
        s.p_sband += 0.63f * hi;
        s.p_slow += 0.63f * s.p_sband;
        hp += s.p_sw * (0.6f * s.p_sband - hp);
    }
    if (s.h_t == 0.0f) {               /* (each takes its type's decay as it strikes) */
        s.h_k = pt[PT_HAT];
        s.h_a = fm_maxf(pt[PT_ATTACK], 0.0001f);
        s.h_e = 1.0f;
        s.h_d = fm_expf(-dt * 1000.0f / (w->hat_ms * s.h_k));
    }
    if (s.o_t == 0.0f) {
        s.o_k = pt[PT_OPEN] * cf.o_len;  /* (OPEN: longer or shorter) */
        s.o_a = fm_maxf(pt[PT_ATTACK], 0.0001f);
        s.o_e = 1.0f;
        s.o_d = fm_expf(-dt * 1000.0f / (w->open_ms * s.o_k));
    }
    if (s.p_bc++ % 40u == 0u)          /* SEED's grain: each ~0.9 ms a seed or nearly none, by the noise's size (the
                                        * music's dice as they are), */
        s.p_bt = fm_fabsf(n) > 0.55f ? 1.7f : 0.2f;
    s.p_bead += (s.p_bt - s.p_bead) * 0.03f;   /* reached in ~0.8 ms */
    if (s.c_t == 0.0f) {
        s.c_k = pt[PT_CLAP];
        s.c_tail = 0;
        s.c_u = 1.0f;                  /* (its first burst begins) */
        s.c_bd = fm_expf(-dt / 0.0025f);
    }
    if (s.r_t == 0.0f) {
        s.r_k = pt[PT_RIDE];
        s.r_e = 1.0f;
        s.r_d = fm_expf(-dt / (0.16f * s.r_k));
    }
    if (s.h_t >= 0.0f) {
        x = hp * s.h_v * s.h_e * 0.20f * (s.h_t < s.h_a ? s.h_t / s.h_a : 1.0f);
        s.h_e *= s.h_d;
        if (s.h_a > 0.001f)            /* (SEED: swelling slower at first, grainy) */
            x *= (s.h_t < s.h_a ? s.h_t / s.h_a : 1.0f) * s.p_bead;
        *l += 0.8f * x;
        *r += 1.1f * x;
        if ((s.h_t += dt) > w->hat_ms * s.h_k * 0.008f)
            s.h_t = -1.0f;
    }
    if (s.o_t >= 0.0f) {
        x = hp * s.o_v * s.o_e * 0.22f * (s.o_t < s.o_a ? s.o_t / s.o_a : 1.0f);
        s.o_e *= s.o_d;
        if (s.o_a > 0.001f)
            x *= (s.o_t < s.o_a ? s.o_t / s.o_a : 1.0f) * s.p_bead;
        *l += 1.05f * x;
        *r += 0.85f * x;
        if ((s.o_t += dt) > w->open_ms * s.o_k * 0.008f)
            s.o_t = -1.0f;
    }
    /* the clap: a band of noise, three quick bursts, then its tail */
    if (s.c_t >= 0.0f) {
        float t = s.c_t, f = cf.clap_f, hi, env;
        (void)w;
        hi = cn - s.c_low - 0.9f * s.c_band;
        s.c_band += f * hi;
        s.c_low += f * s.c_band;
        if (t < 0.024f) {
            float u = t - 0.008f * fm_floorf(t * 125.0f);
            if (u < s.c_u)             /* a burst begins: its decay from its start */
                s.c_e = fm_expf(-u / 0.0025f);
            else
                s.c_e *= s.c_bd;
            s.c_u = u;
            env = s.c_e * (u < 0.0001f ? u / 0.0001f : 1.0f);   /* (each burst from a slope) */
        } else {
            float u = t - 0.024f;      /* (from a slope as the bursts are: no step out of the third) */
            if (!s.c_tail) {
                s.c_tail = 1;
                s.c_e = 0.8f * fm_expf(-u / (0.045f * s.c_k));
                s.c_d = fm_expf(-dt / (0.045f * s.c_k));
            } else
                s.c_e *= s.c_d;
            env = s.c_e * (u < 0.0001f ? u / 0.0001f : 1.0f);
        }
        x = s.c_band * env * s.c_v * 1.4f * (t < 0.0001f ? t / 0.0001f : 1.0f);   /* (its first 0.1 ms a slope) */
        s.c_out = x;
        *l += x;
        *r += x;
        if ((s.c_t += dt) > 0.3f)
            s.c_t = -1.0f;
    } else
        s.c_out = 0.0f;
    /* the ride: three inharmonic partials and a little of the hats' noise */
    if (s.r_t >= 0.0f) {
        static const float RH[3] = {3120.0f, 4617.0f, 7394.0f};
        float mo = 0.0f, env = s.r_e;
        int i;
        for (i = 0; i < 3; i++) {
            s.r_ph[i] += RH[i] * dt;
            if (s.r_ph[i] >= 1.0f)
                s.r_ph[i] -= 1.0f;
            mo += fm_sin_turns(s.r_ph[i]);
        }
        x = (0.35f * mo + 0.6f * hp) * env * s.r_v * 0.05f;
        s.r_e *= s.r_d;
        *l += 1.15f * x;
        *r += 0.75f * x;
        if ((s.r_t += dt) > 0.9f)
            s.r_t = -1.0f;
    }
    /* the drop's crash: the hats' noise, long */
    if (s.x_t >= 0.0f) {
        if (s.x_t == 0.0f) {
            s.x_e = chill_heard() ? 0.4f : 1.0f;   /* (CHILL: a softer crash, as struck) */
            s.x_d = fm_expf(-dt / 0.6f);
#ifdef PLAT_HOST
            hb.crash = s.x_e;
#endif
        }
        x = hp * s.x_e * 0.30f;
        s.x_e *= s.x_d;
        *l += 0.9f * x;
        *r += 1.1f * x;
        if ((s.x_t += dt) > 3.0f)
            s.x_t = -1.0f;
    }
}

/* the woody percussion, a sample: l and r added to (only while a voice sounds) */
static void wood(float *l, float *r)
{
    uint32_t k;
    float n;
    if (!wd.rng)
        wd.rng = 0x3C6EF372u;
    wd.rng ^= wd.rng << 13;
    wd.rng ^= wd.rng >> 17;
    wd.rng ^= wd.rng << 5;
    n = (float)(int32_t)wd.rng * (1.0f / 2147483648.0f);
    wd.lp += (n - wd.lp) * 0.55f;      /* (its top rounded, its lows off: a band up high) */
    wd.hp += (wd.lp - wd.hp) * 0.22f;
    n = wd.lp - wd.hp;
    for (k = 0; k < NWOOD; k++) {
        const float *q = WOOD_SND[k];
        float x, inc;
        if (!(wd.on >> k & 1u))
            continue;
        /* its level reaches a stroke's in about a millisecond (the shaker's in ten: its swish), and follows its fall */
        wd.g[k] += (wd.e[k] * wd.v[k] - wd.g[k]) * (k == 5u ? 0.004f : 0.04f);
        wd.e[k] *= wd.d[k];
        if (wd.e[k] < 0.0004f && wd.g[k] < 0.0006f) {
            wd.on &= (uint8_t)~(1u << k);
            wd.g[k] = wd.e[k] = 0.0f;
            continue;
        }
        x = q[WS_NOISE] > 0.0f ? q[WS_NOISE] * n * (k == 5u ? 1.0f : wd.e[k] * wd.e[k]) : 0.0f;
        if (k != 5u) {
            inc = wd.inc[k];
            if (wd.b[k] != 0.0f) {
                inc *= 1.0f + 0.69f * wd.b[k];
                wd.b[k] *= 0.9991f;
                if (fm_fabsf(wd.b[k]) < 0.0005f)
                    wd.b[k] = 0.0f;
            }
            x += fm_sin_turns(wd.ph[k][0]);
            if (q[WS_PART] > 0.0f)
                x += q[WS_PART] * fm_sin_turns(wd.ph[k][1]);
            if ((wd.ph[k][0] += inc) >= 1.0f)
                wd.ph[k][0] -= 1.0f;
            if ((wd.ph[k][1] += inc * q[WS_RATIO]) >= 1.0f)
                wd.ph[k][1] -= 1.0f;
        }
        x *= wd.g[k] * q[WS_LEVEL] * wd.lvl;
        *l += x * (1.0f - q[WS_PAN]) * 1.6f;
        *r += x * q[WS_PAN] * 1.6f;
#ifdef PLAT_HOST
        wdh.peak = fm_maxf(wdh.peak, fm_fabsf(x));
#endif
    }
}

/* the build's riser: a band of noise rising over its bars, gone for the breath; returns what goes to the echo. An
 * intro brings it in over its last four bars, up to where a build has it at 0.35, and its build goes on from there */
static float build_progress(void)      /* 0..1 through a build's bars (FAKE's last: 1) */
{
    uint32_t tk = s.tick ? s.tick - 1u : 0u;   /* (the tick sounding: s.tick is the next's) */
    return s.sec == SEC_BUILD ? fm_minf(((float)s.sec_bar + (float)(tk % TPBAR) / (float)TPBAR) / (float)build_len(), 1.0f)
                              : 0.0f;
}

static float riser(float n, float *l, float *r)
{
    float p = build_progress(), target = 0.0f, f, x;
    uint32_t beat = (s.tick ? s.tick - 1u : 0u) / TPB % 4u;
    if (s.sec == SEC_BUILD && !s.ib && !(build_breath(beat) && (s.be != PS_END_VOID || beat == 3u)) && !build_fake())
        target = p * p;   /* (VOID's: on through its bar, but its last beat; an intro's build: none) */
    if (chill_heard())
        target *= 0.45f;               /* CHILL's: quieter */
    s.z_g += (target - s.z_g) * (target > s.z_g ? 0.0005f : 0.004f);
    if (s.z_g < 0.0003f)
        return 0.0f;
    f = cf.z_f;
    s.z_band += f * (n - s.z_low - 0.5f * s.z_band);
    s.z_low += f * s.z_band;
    x = s.z_band * s.z_g * 0.35f;
    *l += x;
    *r += x;
    return x;
}

/* the second core (fm1.toml cpu2): the atmos a block ahead, and the events a block behind. The block is cut at its
 * ticks; for each piece, from one tick to the next (the first from the block's start), one job: the events' samples
 * of that piece of this block (what the first core's steps and keys began or cut before it: ev_q, done at the
 * piece's start), heard in the next block (5.8 ms late), and the atmos's of that piece of the next block (atj: what
 * it needs, written down as the block begins, the ticks to come counted ahead). The first core hands a piece over as
 * its tick has passed, renders on, and waits for it as the next tick comes (or the block ends): one job at a time,
 * none outstanding as a block begins. The jobs alone touch the events' voices and their high-passes and the atmos's
 * state (s.a_*). Without the second core (off, given up, the host's tools) each job runs on the first in its turn:
 * the same sound */
#define ATM_N 256u                     /* a block's samples at most (APP_BLOCK) */
typedef struct {
    float target;                      /* its level's target (the section's, LEVEL, AUTO PLAY's ride; resting: 0) */
    float colour, depth, air, wash;    /* COLOUR (the build's opening in it), DEPTH, AIR, WASH */
    float rate, more, inc[3];          /* MOTION's (cf.a_rate, cf.a_more), the chord's notes (cf.a_inc) */
    float next, tick_len;              /* the ticks (PULSE): the next's in samples, their length (the jobs count on) */
    float f;                           /* the air's band (as the block begins) */
    float swing;                       /* (FUNK's: the ticks') */
    uint32_t tick;                     /* the tick sounding */
    int type, shed, playing;
} atm_job_t;
static atm_job_t atj;
typedef struct {
    uint32_t a, b;                     /* the piece: samples a..b of the block */
    uint32_t nq;                       /* the events begun or cut at a (q) */
    ev_cmd_t q[EV_QN];
} c2_job_t;
static c2_job_t c2j;                   /* the piece handed over (written only with none outstanding) */
static float atm_buf[2][3][ATM_N];     /* the atmos's l, r and echo: [atm_rd] this block's, the other the next's
                                        * being made */
static PLAT_POOL float ev_buf[2][2][ATM_N];    /* the events' l and r (their echo's: the mean): [atm_rd] the last
                                                * block's (heard now), the other this block's being made */
static uint8_t c2_out;                 /* a job on the second core, not yet waited for */
static int (*core2_run)(void (*fn)(uint32_t), uint32_t arg);   /* the second core's (ps_cores); 0: one core */
static int (*core2_wait)(void);
static int (*core2_on)(void);

void ps_cores(int (*run)(void (*fn)(uint32_t), uint32_t arg), int (*wait)(void), int (*on)(void))
{
    core2_run = run;
    core2_wait = wait;
    core2_on = on;
}
static int lb_two(void) { return core2_on && core2_on(); }

static void atm_reset(void)            /* the atmos from nothing (ps_init; a block made wrong: c2_check) */
{
    int k;
    s.a_lvl = s.a_lfo = s.a_pg = s.a_genv = s.a_gtar = s.a_low = s.a_band = 0.0f;
    s.a_lp[0] = s.a_lp[1] = 0.0f;
    for (k = 0; k < 3; k++) {
        s.a_ph[k][0] = s.a_ph[k][1] = s.a_mph[k] = 0.0f;
        s.a_vg[k] = 1.0f;
    }
    for (k = 0; k < AM_N; k++)
        s.a_m[k] = ATMOS_TYPE[s.type[PART_ATMOS]][k];
    s.a_gn = 0u;
    s.a_rng = 0x2545F491u;
    s.a_nz = 0x6C8E9CF5u;
}
static void ev_reset(void)             /* the events silent, from nothing (a block made wrong) */
{
    static const evoice_t Z;
    int k;
    for (k = 0; k < EV_NVOICE; k++) {
        ev.v[k] = Z;
        ev.v[k].t = -1.0f;
    }
    for (k = 0; k < 2; k++)
        ev_hp[k][0] = ev_hp[k][1] = ev_hx[k][0] = ev_hx[k][1] = 0.0f, ev_hp2[k] = (hp2_t){0};
}

/* the atmos's samples a..b into atm_buf[which] */
static void atmos_range(uint32_t which, uint32_t a, uint32_t b)
{
    atm_job_t *j = &atj;
    const float *tt;
    float *bl = atm_buf[which][0], *br = atm_buf[which][1], *bw = atm_buf[which][2];
    float colour = j->colour, air = j->air, nx = j->next, f;
    uint32_t i, tick = j->tick;
    int k;
    if ((unsigned)j->type >= ntypes(PART_ATMOS))   /* (a misread on the second core kept inside the table) */
        j->type = 0;
    tt = ATMOS_TYPE[j->type];
    if (a == 0u) {                     /* as the block begins: what decays reaches nothing; the air's band, its centre
                                        * wandering with the sway and opening with COLOUR */
        s.a_lvl = fm_flush(s.a_lvl), s.a_lp[0] = fm_flush(s.a_lp[0]), s.a_lp[1] = fm_flush(s.a_lp[1]);
        s.a_low = fm_flush(s.a_low), s.a_band = fm_flush(s.a_band);
        j->f = 2.0f * fm_sinf(3.14159265f * (1200.0f + 900.0f * fm_sin_turns(s.a_lfo) + 1500.0f * colour) / PS_SR);
    }
    f = j->f;
    for (i = a; i < b; i++) {
        float wob, al = 0.0f, ar = 0.0f, kk, x, n;
        if (j->playing) {              /* the ticks as the render counts them (PULSE's pattern) */
            if (nx <= 0.0f) {
                nx += tick_sw(tick, j->tick_len, j->swing);
                tick++;
            }
            nx -= 1.0f;
        }
        s.a_lvl += (j->target - s.a_lvl) * (j->target > s.a_lvl ? 1.0f / (2.5f * PS_SR) : 1.0f / (1.5f * PS_SR));
        if (s.a_lvl < 0.0005f) {
            bl[i] = br[i] = bw[i] = 0.0f;
            continue;
        }
        s.a_nz ^= s.a_nz << 13;        /* its own noise (the music's dice stay as they were) */
        s.a_nz ^= s.a_nz >> 17;
        s.a_nz ^= s.a_nz << 5;
        n = (float)(int32_t)s.a_nz * (1.0f / 2147483648.0f);
        if ((s.a_lfo += j->rate) >= 1.0f)   /* MOTION: how fast it sways (50: 0.05 Hz) */
            s.a_lfo -= 1.0f;
        wob = fm_sin_turns(s.a_lfo) * j->depth * (1.0f + 0.6f * j->more);   /* DEPTH: how far (0..2, 50: 1; MOTION past
                                                                             * 50: more) */
        for (k = 0; k < AM_N; k++)     /* the type: each of its values moving to the type's over ~45 ms (a held
                                        * chord: no step) */
            s.a_m[k] += (tt[k] - s.a_m[k]) * 0.0005f;
        for (k = 0; k < 3; k++) {      /* the chord: each note a little apart left and right, its modulator shared
                                        * (lighter: its root alone, the others fading over ~20 ms, their phases on) */
            float inc = j->inc[k], idx = (0.15f + 1.2f * colour) * (0.75f + 0.25f * wob) * s.a_m[AM_IDX], mo,
                  g = (s.a_vg[k] += ((k && j->shed ? 0.0f : 1.0f) - s.a_vg[k]) * 0.0012f);
            if (g > 0.0005f) {
                mo = fm_sin_turns(s.a_mph[k]) * idx * 0.159155f;
                al += fm_sin_turns(s.a_ph[k][0] + mo) * g;
                ar += fm_sin_turns(s.a_ph[k][1] + mo) * g;
            }
            if ((s.a_mph[k] += s.a_m[AM_RATIO] * inc) >= 1.0f)
                s.a_mph[k] -= 1.0f;
            if ((s.a_ph[k][0] += inc * (1.0f - s.a_m[AM_DET] * (float)(k + 1))) >= 1.0f)
                s.a_ph[k][0] -= 1.0f;
            if ((s.a_ph[k][1] += inc * (1.0f + s.a_m[AM_DET] * (float)(k + 1))) >= 1.0f)
                s.a_ph[k][1] -= 1.0f;
        }
        kk = fm_minf(fm_clampf(0.03f + 0.35f * colour, 0.02f, 0.6f) * s.a_m[AM_LP] *
                     (j->more > 0.0f ? fm_exp2f(0.6f * j->more * wob) : 1.0f), 0.9f);   /* (MOTION past 50: opening and
                                                                                         * closing with the sway) */
        s.a_lp[0] += (al - s.a_lp[0]) * kk;
        s.a_lp[1] += (ar - s.a_lp[1]) * kk;
        /* the air: a band of noise, wandering, swaying left and right */
        s.a_band += f * (n - s.a_low - 0.7f * s.a_band);
        s.a_low += f * s.a_band;
        x = s.a_band * air * 0.5f * s.a_m[AM_AIR];
        {   /* GRAIN: the chord in grains, 15..60 ms each, each at its own level (often none), their edges ~2 ms */
            float g = s.a_m[AM_GRAIN], gate;
            if (g > 0.0005f) {
                if (s.a_gn == 0u) {
                    s.a_rng = s.a_rng * 1664525u + 1013904223u;
                    s.a_gn = 660u + (s.a_rng >> 8) % 2000u;
                    s.a_gtar = (s.a_rng >> 24) < 90u ? 0.0f : (float)((s.a_rng >> 16) & 255u) / 170.0f;   /* (to 1.5:
                                                                                     * the gaps' level back) */
                }
                s.a_gn--;
                s.a_genv += (s.a_gtar - s.a_genv) * 0.01f;
            }
            gate = 1.0f - g + g * s.a_genv;
            if (s.a_m[AM_PULSE] > 0.0005f) {   /* PULSE: on the sixteenths of 1101 1010 1101 1011, each its first 60% */
                uint32_t q = tick % TPBAR, st = q * 16u / TPBAR, in = q * 16u % TPBAR;
                float on = (0xDADBu >> (15u - st) & 1u) && in < TPBAR * 6u / 10u ? 1.0f : 0.0f;
                s.a_pg += (on - s.a_pg) * 0.006f;
                gate *= 1.0f - s.a_m[AM_PULSE] + s.a_m[AM_PULSE] * 1.7f * s.a_pg;   /* (the gaps' level back) */
            }
            al = s.a_lp[0] * 0.10f * gate + x * (0.6f + fm_clampf(0.35f * wob, -0.6f, 0.6f));
            ar = s.a_lp[1] * 0.10f * gate + x * (0.6f - fm_clampf(0.35f * wob, -0.6f, 0.6f));
        }
        bl[i] = al * s.a_lvl;
        br[i] = ar * s.a_lvl;
        bw[i] = (al + ar) * s.a_lvl * j->wash;
    }
    j->tick = tick;                    /* (the next piece counts on from here) */
    j->next = nx;
}

/* the events' samples a..b into ev_buf[which] (the voices together, EV_CHUNK at a time) */
static void ev_range(uint32_t which, uint32_t a, uint32_t b)
{
    float *bl = ev_buf[which][0], *br = ev_buf[which][1];
    const float dt = 1.0f / PS_SR;
    uint32_t i, k, m;
    for (i = a; i < b; i += m) {
        m = b - i < EV_CHUNK ? b - i : EV_CHUNK;
        ev_chunk(m, dt);
        for (k = 0; k < m; k++) {
            float l = 0.0f, r = 0.0f;
            (void)ev_render(k, &l, &r);
            bl[i + k] = l;
            br[i + k] = r;
        }
    }
}

static void core2_job(uint32_t which)  /* a piece (c2j): the events begun or cut, their samples; the atmos's */
{
    uint32_t a = c2j.a, b = c2j.b, nq = c2j.nq, k;   /* (read once: and kept in bounds, a misread on the second core
                                                      * never reaching past its buffers) */
    which &= 1u;
    if (b > ATM_N)
        b = ATM_N;
    if (a > b)
        a = b;
    if (nq > EV_QN)
        nq = EV_QN;
    for (k = 0; k < nq; k++) {         /* (in the order they came) */
        const ev_cmd_t *c = &c2j.q[k];
        if (c->kind == EVC_CUT)
            ev_cut_go(c->live);
        else if (c->kind == EVC_START && c->type < 6u && c->r.type < EV_NTYPE)
            ev_voice_go(c);
    }
    ev_range(which, a, b);
    atmos_range(which, a, b);
}

static uint32_t c2_which;              /* (the buffers the job handed over writes) */
static void c2_wait(void)              /* the job handed over, done (dropped by a second core given up: here) */
{
    if (c2_out) {
        c2_out = 0;
        if (core2_wait() != 0)
            core2_job(c2_which);
    }
}
static void c2_go(uint32_t a, uint32_t b)   /* the piece a..b handed over, with B's note this tick chose */
{
    c2_wait();
    c2j.a = a;
    c2j.b = b;
    for (c2j.nq = 0; c2j.nq < ev_qn; c2j.nq++)
        c2j.q[c2j.nq] = ev_q[c2j.nq];
    ev_qn = 0;
    c2_which = atm_rd ^ 1u;
    c2_out = (uint8_t)(core2_run && core2_run(core2_job, c2_which));
    if (!c2_out)                       /* one core: here, now */
        core2_job(c2_which);
}

/* what the next block's atmos needs, written down (from tick and next on) */
static void atm_snap(const world_t *w, uint32_t tick, float next)
{
    float lvl = (float)par[P_ATMOS_LEVEL] / 70.0f;
    int k;
    atj.target = playing ? (s.sec == SEC_MAIN || s.intro || s.ib ? w->atmos : 1.0f) * lvl * fx.auto_atm : 0.0f;
    /* (resting: it fades away. An intro and its build's bar: the world's own level, the groove's) */
    atj.colour = (float)par[P_ATMOS_COLOUR] / 100.0f + 0.4f * (s.ib ? 0.0f : build_progress());   /* it opens as the
                                        * build rises */
    atj.depth = (float)par[P_ATMOS_DEPTH] / 50.0f;
    atj.air = (float)par[P_ATMOS_AIR] / 100.0f;
    atj.wash = (float)par[P_ATMOS_WASH] / 100.0f;
    atj.rate = cf.a_rate;
    atj.more = cf.a_more;
    for (k = 0; k < 3; k++)
        atj.inc[k] = cf.a_inc[k];
    atj.next = next;
    atj.tick_len = s.tick_len;
    atj.swing = swing_now();
    atj.tick = tick;
    atj.type = s.type[PART_ATMOS];
    atj.shed = shed;
    atj.playing = playing;
}

#ifdef PLAT_HOST
int ps_host_rise(int which)
{
    return (int)((which == 0 ? s.z_g * 100.0f : which == 1 ? cf.z_f * 1000.0f : which == 2 ? atj.colour * 100.0f
                                                                          : atj.target * 100.0f) + 0.5f);
}
#endif

/* a block the jobs made, looked over: a value not a number or far out of bounds (the second core misreads on some
 * FM-1s) and that part's block is silence, the part begun again */
static int buf_bad(float (*b)[ATM_N], uint32_t nc, uint32_t n)
{
    uint32_t i, c;
    for (c = 0; c < nc; c++)
        for (i = 0; i < n; i++)
            if (!(fm_fabsf(b[c][i]) <= 4.0f)) {
                for (c = 0; c < nc; c++)
                    for (i = 0; i < ATM_N; i++)
                        b[c][i] = 0.0f;
                return 1;
            }
    return 0;
}
static void c2_check(uint32_t which, uint32_t n)
{
    if (buf_bad(atm_buf[which], 3u, n))
        atm_reset();
    if (buf_bad(ev_buf[which], 2u, n))
        ev_reset();
}

static void c2_init(void)              /* (ps_init) */
{
    uint32_t w, c, i;
    for (w = 0; w < 2u; w++)
        for (c = 0; c < 3u; c++)
            for (i = 0; i < ATM_N; i++) {
                atm_buf[w][c][i] = 0.0f;
                if (c < 2u)
                    ev_buf[w][c][i] = 0.0f;
            }
    atm_reset();
    atm_rd = atm_have = 0u;
    c2_out = 0;
    ev_qn = 0;
}

static void flush_states(void)         /* as a block begins: what decays towards nothing reaches it (no denormals) */
{
    s.lp = fm_flush(s.lp);
    s.wah_lo = fm_flush(s.wah_lo), s.wah_bp = fm_flush(s.wah_bp);
    s.z_g = fm_flush(s.z_g), s.z_low = fm_flush(s.z_low), s.z_band = fm_flush(s.z_band);   /* (the atmos's: its job) */
    s.e_lp[0] = fm_flush(s.e_lp[0]), s.e_lp[1] = fm_flush(s.e_lp[1]);
    s.eh_lp[0][0] = fm_flush(s.eh_lp[0][0]), s.eh_lp[0][1] = fm_flush(s.eh_lp[0][1]);
    s.eh_lp[1][0] = fm_flush(s.eh_lp[1][0]), s.eh_lp[1][1] = fm_flush(s.eh_lp[1][1]);
    s.eh_prev[0] = fm_flush(s.eh_prev[0]), s.eh_prev[1] = fm_flush(s.eh_prev[1]);
    {   /* (PHASER's: a block's end) */
        int k;
        for (k = 0; k < 6; k++) {
            fx.ph_x[0][k] = fm_flush(fx.ph_x[0][k]), fx.ph_x[1][k] = fm_flush(fx.ph_x[1][k]);
            fx.ph_y[0][k] = fm_flush(fx.ph_y[0][k]), fx.ph_y[1][k] = fm_flush(fx.ph_y[1][k]);
        }
        fx.ph_fb[0] = fm_flush(fx.ph_fb[0]), fx.ph_fb[1] = fm_flush(fx.ph_fb[1]);
        fx.pan_g = fm_flush(fx.pan_g), fx.ph_g = fm_flush(fx.ph_g);
        fx.throw_g = fm_flush(fx.throw_g), fx.splash_g = fm_flush(fx.splash_g);   /* (a DUB build's) */
        fx.sp_lp = fm_flush(fx.sp_lp), fx.sp_g = fm_flush(fx.sp_g), fx.sp_env = fm_flush(fx.sp_env);
        for (k = 0; k < 12; k++) {     /* (SPRING's) */
            uint32_t j;
            for (j = 0; j < SP_K; j++)
                sp_ap[k][j] = fm_flush(sp_ap[k][j]);
        }
    }
    s.c_low = fm_flush(s.c_low), s.c_band = fm_flush(s.c_band), s.p_lp[0] = fm_flush(s.p_lp[0]), s.p_lp[1] = fm_flush(s.p_lp[1]);
    LNA.lp = fm_flush(LNA.lp), LNB.lp = fm_flush(LNB.lp), LNA.dlp = fm_flush(LNA.dlp), LNB.dlp = fm_flush(LNB.dlp);
    LNA.slp = fm_flush(LNA.slp), LNB.slp = fm_flush(LNB.slp);
    LNA.wbl = fm_flush(LNA.wbl), LNB.wbl = fm_flush(LNB.wbl), LNA.wbb = fm_flush(LNA.wbb), LNB.wbb = fm_flush(LNB.wbb);
    fx.wet = fm_flush(fx.wet), fx.lo_g = fm_flush(fx.lo_g), fx.hi_g = fm_flush(fx.hi_g);
    fx.band_g = fm_flush(fx.band_g), fx.fl_g = fm_flush(fx.fl_g), fx.riser_g = fm_flush(fx.riser_g), fx.gate_g = fm_flush(fx.gate_g);
    fx.wash_g = fm_flush(fx.wash_g), fx.dub_g = fm_flush(fx.dub_g), fx.frz_g = fm_flush(fx.frz_g), fx.ret_lift = fm_flush(fx.ret_lift);
}


/* the line's DRIVE (A's; B's, from it): its layer's share, its shaper's gain, the voice's level kept */
static void line_drive(int v, float *wet, float *k, float *g)
{
    *wet = (float)v / 100.0f;
    *k = 1.0f + 3.0f * *wet;           /* x1 .. x4 into the tanh */
    *g = 1.0f / (1.0f + *wet * (0.4f + 0.6f * *wet));   /* (the layer's adding: by RMS, a riff alone) */
}
static void coefs(const world_t *w)    /* as a block begins: what changes slowly */
{
    static const int8_t IV[2][3] = {{24, 31, 36}, {24, 30, 25}};   /* the atmos over the root: fifths; dark, a tritone and a second */
    static const int8_t M9[3] = {27, 34, 38};   /* FUNK from 63: the minor third, seventh and ninth (the bass: the root) */
    int i;
    float bp = s.sec == SEC_BUILD ? build_progress() : 0.0f;
    cf.kick_f0 = note_hz(m.root + par[P_KICK_TUNE]) * (s.bk == PS_BUILD_KICK ? fm_exp2f(bp) : 1.0f);   /* (KICK: an
                                                                                                       * octave up) */
    cf.kick_bright = w->kick_bright;
    if (m.round > 0.0f)                /* (FUNK under 50: rounder) */
        cf.kick_bright *= 1.0f - 0.5f * m.round;
    cf.clap_f = 2.0f * fm_sinf(3.14159265f * w->clap_hz * fm_exp2f((float)(par[P_HAT_TONE] - 50) / 50.0f * 0.8f) *   /* (TONE:
                                                     * x0.57 .. x1.74; TRIPLET: rising; SINK: falling an octave) */
                               (s.bk == PS_BUILD_TRIP ? fm_exp2f(1.3f * bp) : s.bk == PS_BUILD_SINK ? fm_exp2f(-bp) : 1.0f) / PS_SR);
    cf.z_f = 2.0f * fm_sinf(3.14159265f * 300.0f *   /* 300 Hz to 6.8 kHz (SINK: down; CHILL: to 2.4 kHz) */
                            fm_exp2f((chill_heard() ? 3.0f : 4.5f) * (s.bk == PS_BUILD_SINK && s.sec == SEC_BUILD ? 1.0f - bp : bp)) / PS_SR);
    cf.lp_f = 2.0f * fm_sinf(3.14159265f * 6000.0f * fm_exp2f(-4.3f * bp) / PS_SR);   /* SINK: 6 kHz down to ~300 Hz */
    for (i = 0; i < 3; i++)
        cf.a_inc[i] = note_hz(m.root + s.lift + (m.funk >= 0.25f ? M9[i] : IV[m.dark > 0.3f][i])) / PS_SR;
    cf.acid = acid_build() ? bp : 0.0f;
    {   /* the kick's DECAY: its body x0.4 .. x2.5; under 50 cut short after its drive too (its drive flattens the body:
         * the cut is heard), over 50 its end's fade held off (fuller to the bass) */
        float d = (float)(par[P_KICK_DECAY] - 50) / 50.0f;
        cf.k_body = fm_exp2f(d * 1.3f);
        kick_cut();
        cf.k_fade = d > 0.0f ? 1.0f + 3.0f * d : 1.0f;
    }
    cf.b_lp = fm_clampf(0.45f - 0.2f * m.dark, 0.06f, 0.95f);
    {   /* the percussion's TONE: 0 a low-pass at 1.8 kHz over all of it, 50 none, 100 the hats thinner (and the clap's
         * band higher: cf.clap_f) */
        int v = par[P_HAT_TONE];
        cf.p_thin = v > 50 ? 0.007f * (float)(v - 50) : 0.0f;
        cf.p_lp = v < 50 ? 1.0f - fm_expf(-6.2831853f * 1800.0f * fm_exp2f(3.3f * (float)v / 50.0f) / PS_SR) : 1.0f;
    }
    {   /* the bass's DECAY: how long its bite stays, of the world's: x0.25 .. x5 */
        float d = (float)(par[P_BASS_DECAY] - 50) / 50.0f;
        cf.b_idx_k = 1000.0f / (w->index_ms * fm_exp2f(d * (d < 0.0f ? 2.0f : 2.3f)));
        cf.b_floor = d < 0.0f ? 1.0f + 0.7f * d : 1.0f;   /* (under 50 what stays of it less too: a rounder body) */
    }
    {   /* the bass's LENGTH: 0 a quarter of the world's, 50 the world's, 100 as long as a note can be (0.95) */
        int v = par[P_BASS_LEN];
        cf.b_len = v <= 50 ? fm_exp2f((float)(v - 50) / 25.0f) : 1.0f + (0.95f / w->gate - 1.0f) * (float)(v - 50) / 50.0f;
    }
    cf.o_len = fm_exp2f((float)(par[P_PERC_OPEN] - 50) / 25.0f);   /* x0.25 .. x4 */
    cf.b_bite = 1.0f;
    cf.b_wah = m.tone;
    if (m.funk != 0.0f) {              /* FUNK: the bass over 50 snappier, shorter, brighter; under, rounder, longer */
        cf.b_bite = 1.0f + 0.35f * m.tone - 0.4f * m.round;
        cf.b_idx_k *= 1.0f + m.tone - 0.4f * m.round;
        cf.b_len *= 1.0f - 0.45f * m.tone + 0.35f * m.round;
        cf.b_lp = fm_clampf(0.45f + 0.25f * m.tone - 0.2f * m.round, 0.06f, 0.95f);
    }
    line_drive(par[P_LINE_DRIVE], &cf.l_wet, &cf.l_k, &cf.l_g);
    {   /* LINE 2 SOUND, B's from A's (50: as A's): TONE x0.42 .. x2.4; MOD (its own) 1..59 a swing on a beat's
         * divisions (1/8, 1/8T, 1/16, 1/16T, 1/32), deeper as it turns, 60..100 from 1/32's rate up two octaves (20 ..
         * 80 Hz at 150 bpm), the level swung too, more: a buzz; DRIVE: LINE's, 0 100 less .. 100 100 more */
        static const uint8_t DIV[5] = {2, 3, 4, 6, 8};
        int t = par[P_LB_TONE], mo = par[P_LB_MOD], d = par[P_LB_DRIVE];
        float beat = (float)TPB * s.tick_len;
        cf.lb_tone = t == 50 ? 1.0f : fm_exp2f((float)(t - 50) / 40.0f);
        cf.lb_dep = cf.lb_am = 0.0f;
        cf.lb_sync = 0;
        if (mo > 0 && mo < 60) {
            cf.lb_inc = (float)DIV[(mo - 1) * 5 / 59] / beat;
            cf.lb_dep = 0.3f + 0.7f * (float)mo / 59.0f;
            cf.lb_sync = 1;
        } else if (mo >= 60) {
            cf.lb_inc = 8.0f / beat * fm_exp2f(2.0f * (float)(mo - 60) / 40.0f);
            cf.lb_dep = 1.0f;
            cf.lb_am = 0.15f + 0.6f * (float)(mo - 60) / 40.0f;
        }
        line_drive(clampi(par[P_LINE_DRIVE] + 2 * (d - 50), 0, 100), &cf.lb_wet, &cf.lb_k, &cf.lb_g);
    }
    {   /* MOTION: 0.0125 .. 0.05 Hz (50) .. 0.8 Hz; past 50 the sway deeper and opening and closing it too */
        int v = par[P_ATMOS_MOTION];
        cf.a_rate = 0.05f * fm_exp2f((float)(v - 50) / (v <= 50 ? 25.0f : 12.5f)) / PS_SR;
        cf.a_more = v > 50 ? (float)(v - 50) / 50.0f : 0.0f;
    }
    fx_block(s.tick_len);
}

static void tempo(const world_t *w)
{
#ifdef PLAT_HOST
    float was = s.k_len;
#endif
    mods(w);
    s.tick_len = PS_SR * 60.0f / m.bpm / (float)TPB;
    {   /* DRIVE: of the type's, half (0) to three times (100); 50 as it is */
        int v = par[P_KICK_DRIVE];
        cf.k_drive = v == 50 ? 1.0f : fm_exp2f((float)(v - 50) / 50.0f * (v < 50 ? 1.0f : 1.585f));
    }
    if (!(mtg.on && s.k_t >= 0.0f && s.k_t < s.k_len))   /* (a MODE turn's glide: a kick sounding keeps its length,
                                        * the next one takes the tempo's; as kick_long, never while it sounds) */
        kick_len(w);
#ifdef PLAT_HOST
    if (s.k_t >= 0.0f && s.k_t < was && s.k_len != was)
        ps_ui.kick_jumps++;
#endif
    coefs(w);
}

#ifdef PLAT_HOST
static struct { uint32_t cur, last, seen[32]; int n, run, best; uint8_t ok; } kv;
int ps_host_kv(int which)
{
    if (which == 0)
        kv.n = kv.run = kv.best = kv.ok = 0;
    return which == 1 ? kv.n : which == 2 ? kv.best : 0;
}
static void kv_step(void)              /* (before a tick's step) a bar begins: the last one counted, if whole */
{
    int i;
    if (s.tick % TPBAR)
        return;
    if (kv.ok && s.sec == SEC_MAIN && kv.cur) {
        for (i = 0; i < kv.n && kv.seen[i] != kv.cur; i++)
            ;
        if (i == kv.n && kv.n < 32)
            kv.seen[kv.n++] = kv.cur;
        kv.run = kv.run && kv.cur == kv.last ? kv.run + 1 : 1;
        if (kv.run > kv.best)
            kv.best = kv.run;
        kv.last = kv.cur;
    }
    kv.cur = 0;
    kv.ok = 1;
}
#endif

void ps_render(float *outl, float *outr, uint32_t n)
{
    const world_t *w = &W[world];
    const float *abl, *abr, *abw;      /* this block's atmos (made a block ago) */
    const float *ebl, *ebr;            /* the events', the last block's (made then) */
    float dt = 1.0f / PS_SR;
    /* the levels: targets, the gains gliding to them sample by sample (a knob turned quickly does not zip) */
    float tg[NG] = {0.85f * (float)par[P_KICK_LEVEL] / 80.0f, 0.55f * (float)par[P_BASS_LEVEL] / 80.0f,
                    (float)par[P_PERC_LEVEL] / 80.0f, (float)par[P_EV_LEVEL] / 80.0f, (float)par[P_LINE_LEVEL] / 70.0f,
                    (float)par[P_EV_ECHO] / 50.0f, 0.7f * (float)par[P_ECHO_LEVEL] / 50.0f};
    float *g = s.g, kick_g, bass_g, perc_g, ev_g, line_g, send_g, ret_g;
    float pk[NPART] = {0};             /* the parts' peaks this block (the meters) */
    float perc_send = 0.4f * (float)par[P_PERC_SEND] / 100.0f, line_send = (float)par[P_LINE_SEND] / 50.0f;
    float kick_send, bass_send;          /* (set below, once CHILL is as this block has it) */
    float fb = (float)par[P_ECHO_FB] / 100.0f, tone = 0.12f + 0.46f * (float)par[P_ECHO_TONE] / 100.0f;
    uint32_t i;
    float e_fade = 1.0f, e_step;       /* the echo's return as CHILL is turned: down to 0 over the block (else 1) */
    int frz, cr_lim;                   /* FREEZE on; FEEDBACK over 95: the loop held (the render's echo, below) */
    float cr_lv;                       /* (over 100: the crusher's levels a unit) */
    uint32_t cr_hold;                  /* (its samples held; 0: none) */
    static float fx_send;              /* what the effects sent to the echo (the next frame takes it) */
    float hp_to, hp_g;                 /* FILTER's cutoff, the block's target (0: none); its share now */
    int lp_on;                         /* SINK's low-pass, the block's */
    if (n > ATM_N) {                   /* (a longer block: in pieces of the atmos's buffers' length) */
        ps_render(outl, outr, ATM_N);
        ps_render(outl + ATM_N, outr + ATM_N, n - ATM_N);
        return;
    }
    if (want_play != playing || restart_n != restart_seen) {
        restart_seen = restart_n;
        playing = want_play;
        s.tick = 0;
        s.next = 0.0f;
        enter(SEC_MAIN, 0);            /* from the top: the groove, the phrases from bar 0, the cues forgotten */
        s.origin = s.last_drop = 0;
        s.cue_seen = cue_n;
        s.drop_seen = drop_n;
        s.build_seen = build_n;
        s.intro_seen = intro_n;
        vp_new_set();                  /* (the clips heard: none) */
        vp.n_intro = 0;                /* (an intro's clips counted anew: one stopped before it not counted on) */
        vp.planned = 0;
        vp.fb_left = 0;
        vp.hold = vp.shut = vp.cut = 0.0f;
        vp.flush = 0;
        if (playing && play_intro > 0) {   /* asked for (PLAY armed or its first, AUTO's set): in an intro */
            enter_intro((uint32_t)play_intro);
            s.sec_bar = 0xFFFFFFFFu;   /* (its bar 0 the set's: the first bar's section_bar counts it up to 0) */
        }
        play_intro = 0;
        s.drops = 0;                   /* (the intro again: the events quiet its first bars) */
        s.builds = 0;
        s.out = s.pat = s.fill_beat = s.gap = 0;   /* (a GAP cued or sounding: forgotten) */
        fx.gap_req = 0;
        s.trip_at = 255;
        s.turn = 0;
        s.kf = KF_NONE;
        wd.on = 0;
        {
            uint32_t k;
            for (k = 0; k < NWOOD; k++)
                wd.g[k] = wd.e[k] = 0.0f;
        }
        mtg.on = 0;
        ev.pending = 0;                /* (keys pressed while resting are not thrown in a heap) */
        take.n = take.arm = take.rec = 0;   /* (the keys' loop gone) */
        stage = 0;
        ag_reset();
    }
    while (cmd_r != cmd_w) {           /* the keys, the effects, the parts */
        uint32_t c = cmd_q[cmd_r % CMD_N];
        cmd_r++;
        cmd_do(c);
    }
    ag_drain();
    if (chill_fade) {                  /* faded out: CHILL in or out, the echo at the other rate, cleared (its tail
                                        * gone; turned back meanwhile, cleared all the same: its return came down) */
        uint32_t k;
        chill_fade = 0;
        chill_on = want_chill;
        for (k = 0; k < ECHO_N; k++)
            echo_buf[0][k] = echo_buf[1][k] = 0;
        s.e_lp[0] = s.e_lp[1] = s.eh_prev[0] = s.eh_prev[1] = 0.0f;
        s.eh_lp[0][0] = s.eh_lp[0][1] = s.eh_lp[1][0] = s.eh_lp[1][1] = 0.0f;
        s.echo_d = 0.0f;               /* (taken anew, at once, below) */
    } else if (want_chill != chill_on && /* CHILL turned: this block the echo's return fades out first (no click); */
               (!playing || s.tick == 0u || ext_bpm > 0.0f || ps_world_is_chill(world) == want_chill))
        chill_fade = 1;                  /* (while it plays, as a world of that mode is heard: after MODE's glide) */
    /* MIX's sends of the kick and the bass: CHILL's only, as the render has it (PSY: none, whatever is kept) */
    kick_send = chill_on ? KICK_INTO * (float)par[P_KICK_SEND] / 100.0f : 0.0f;
    bass_send = chill_on ? BASS_INTO * (float)par[P_BASS_SEND] / 100.0f : 0.0f;
    e_step = chill_fade ? 1.0f / (float)n : 0.0f;
    tempo(w);
    if (!playing) {                    /* resting: no STUTTER's repeat going on */
        fx.auto_slice = fx.auto_buf = fx.auto_dub = fx.auto_gate = 0;
        fx.auto_throw = fx.auto_spring = 0;
        s.strip = s.throw_n = s.splash_n = 0;
        s.tail = 0.0f;
        if (fx.cur.id == FX_AUTO || (fx.cur.id >= 0 && fx.buf_want < 0))
            fx.buf_on = 0;
    }
    if (dub_on()) {                    /* DUB: the echo longer and darker (its time stretching: below); FREEZE: it
                                        * takes in the music for one echo's time, then keeps it (below) */
        fb = fm_maxf(fb, 0.9f);        /* (at least: FEEDBACK goes higher, to 120) */
        tone = fx_on(FX_DUB) ? 0.16f : fm_maxf(tone, 0.4f);   /* (an ending's throw: not so dark) */
    }
    fx.auto_lift = playing && s.sec == SEC_BUILD && s.bk == PS_BUILD_DUB;
    if (fx.auto_lift)                  /* DUB: the repeats piling up (its echo's time as it is) */
        s.tail = 0.66f + 0.27f * build_progress();
    else if (s.tail > 0.0f)            /* and after it falling away, ~0.1 a second: the drop lands in the tail */
        s.tail = fm_maxf(s.tail - (float)n * (0.1f / PS_SR), 0.0f);
    fb = fm_maxf(fb, s.tail);
    if (fx_on(FX_FREEZE)) {
        fb = 1.0f;
        tone = 1.0f;
        send_g = 0.0f;
    }
    frz = fx_on(FX_FREEZE);
    if (vp.fb_left && !frz)             /* a voice's throw: the echo holding it on, a bar past it */
        fb = fm_maxf(fb, 0.7f);
    fb = vp_hold(fb, n, frz);         /* the intro's last words: held */
    {   /* an intro's mix by degrees: over a bar into it, and out again */
        float st = (float)n * fm_maxf(m.bpm, PS_BPM_MIN) / (240.0f * PS_SR);
        s.intro_g = s.intro ? fm_minf(s.intro_g + st, 1.0f) : fm_maxf(s.intro_g - st, 0.0f);
    }
    vp_poll();                         /* (the UI's asks of the voice) */
    {   /* FEEDBACK over 100: the crusher, 0 (just over) to 1 (120): 12 bits down to 4 (its levels halving as it goes:
         * the first steps fine), held 1 to 8 samples */
        float c = fb > 1.0f && !frz ? fm_minf((fb - 1.0f) * 5.0f, 1.0f) : 0.0f;
        cr_lim = fb > 0.95f && !frz;
        cr_lv = fm_exp2f(11.0f - 8.0f * c);
        cr_hold = c > 0.0f ? 1u + (uint32_t)(7.0f * c * c + 0.5f) : 0u;
#ifdef PLAT_HOST
        host_cr_bits = c > 0.0f ? (int)(12.0f - 8.0f * c + 0.5f) : 0;
        host_cr_hold = (int)cr_hold;
#endif
    }
#ifdef PLAT_HOST
    host_fb = fb;
#endif
    flush_states();
    {   /* FILTER's high-pass, its cutoff now: 30 Hz rising to ~680 Hz through the build; its breath and after, down */
        uint32_t tk = s.tick ? s.tick - 1u : 0u;
        hp_to = s.sec == SEC_BUILD && s.bk == PS_BUILD_FILTER && !build_breath(tk / TPB % 4u)
              ? 30.0f * fm_exp2f(4.5f * build_progress()) : 0.0f;
        lp_on = s.sec == SEC_BUILD && s.bk == PS_BUILD_SINK && !build_breath(tk / TPB % 4u);
    }
    wind_sync();
    if (!playing)                      /* stopped: the kit at once */
        kit_step();
    {   /* the second core's pieces (core2_job): this block's atmos and the last block's B from their buffers; the
         * first piece, to the first tick, handed over */
        uint32_t tick = s.tick, t0 = n;
        float nx = s.next;
        if (atm_have != n) {           /* (the first block, or one of another length: this one's atmos here, now; B
                                        * none) */
            uint32_t c;
            atm_snap(w, tick, nx);
            atmos_range(atm_rd, 0u, n);
            for (c = 0; c < 2u; c++)
                for (i = 0; i < ATM_N; i++)
                    ev_buf[atm_rd][c][i] = 0.0f;
            c2_check(atm_rd, n);
        }
        if (playing)                   /* the ticks this block will count: its first, and where the next begins */
            for (i = 0; i < n; i++) {
                if (nx <= 0.0f) {
                    if (t0 == n)
                        t0 = i;
                    nx += tick_at(tick, s.tick_len);
                    tick++;
                }
                nx -= 1.0f;
            }
        atm_snap(w, tick, nx);
        ev_sp = (float)par[P_EV_SPREAD] / 50.0f;
        abl = atm_buf[atm_rd][0], abr = atm_buf[atm_rd][1], abw = atm_buf[atm_rd][2];
        ebl = ev_buf[atm_rd][0], ebr = ev_buf[atm_rd][1];
        if (t0 > 0u)
            c2_go(0u, t0);
    }
    for (i = 0; i < n; i++) {
        {
            int k;
            for (k = 0; k < NG; k++)
                g[k] += (tg[k] - g[k]) * 0.002f;
            kick_g = g[0], bass_g = g[1], perc_g = g[2], ev_g = g[3], line_g = g[4], send_g = g[5], ret_g = g[6];
        }
        if (playing) {
#ifdef PLAT_HOST
            hf.frame++;
#endif
            if (s.next <= 0.0f) {                  /* a tick begins on this sample */
                if (s.tick % TPBAR == 0u && stage && (drop_next() || stage >> 31)) {   /* AUTO PLAY's next world and
                                                                                        * root, together, and two turns
                                                                                        * of the kit */
                    uint32_t st = stage;
                    want_world = (int)((st & 255u) - 1u);
                    auto_root = (int)(st >> 8 & 255u);
                    stage = 0;
                    kit.fwd_seen -= 2u;
                    tempo(w);
                }
                if (s.tick % TPBAR == 0u && want_world != world) {   /* a world changes as a bar begins */
                    int to = want_world;
                    int other = ps_world_is_chill(to) != ps_world_is_chill(world);
                    /* MODE turned while it plays: the tempo first, over two bars, the old world on (a MIDI clock: none;
                     * as PLAY begins: none, the world the engine held never played) */
                    int glide = other && s.tick > 0u && ext_bpm <= 0.0f;
                    if (glide && (!mtg.on || ps_world_is_chill(mtg.to) != ps_world_is_chill(to)))
                        mtg_begin();
                    if (!glide || s.tick >= mtg.t1) {
                        vp_end();      /* (a voice playing: gone, and the intro's voice with it) */
                        if (other) {   /* (into the other MODE's: no shape of a phrase from these, the kit's or a bar of
                                        * triplets; no dice) */
                            s.kit_bars = 0;
                            s.trip_at = 255;
                            if (shape_want == PS_SHAPE_AUTO)
                                s.pat = (uint8_t)first_pat(&W[to]);
                            if (s.sec == SEC_BUILD) {   /* a build whose kind, ending the new mode has not */
                                if (!ps_build_ok(s.bk, ps_world_is_chill(to)))
                                    ps_ui.build_kind = (int8_t)(s.bk = PS_BUILD_FILTER);
                                if (!ps_end_ok(s.be, ps_world_is_chill(to)))
                                    ps_ui.build_end = (int8_t)(s.be = PS_END_BREATH);
                            }
                        }
#ifdef PLAT_HOST
                        if (glide)
                            host_mtg_bars = (int)((s.tick - mtg.t0) / TPBAR);
#endif
                        if (!other && ps_world_is_chill(to) && s.tick > 0u) {   /* (from a chill world to another) */
                            if (ext_bpm <= 0.0f && auto_bpm <= 0.0f && W[to].bpm != w->bpm) {
                                wtg.from = m.bpm;
                                wtg.t0 = s.tick;
                                wtg.t1 = s.tick + 2u * TPBAR;
                                wtg.on = 1;
                            }
                            if (shape_want == PS_SHAPE_AUTO && (w->groove || W[to].groove))   /* (a part's groove: with it) */
                                s.pat = (uint8_t)first_pat(&W[to]);
                        }
                        world = to;
                        w = &W[world];
                        wind_sync();   /* (before the kit and the first notes) */
                        tempo(w);      /* (a glide ends here) */
                    }
                }
                if (s.tick % TPBAR == 0u)          /* the kit, as a bar begins */
                    kit_step();
#ifdef PLAT_HOST
                if (s.tick % 12u == 0u) {
                    if (s.tick && hf.at6 > hf.at0)
                        hf.swing_pct = (int)((100u * (hf.at6 - hf.at0) + (hf.frame - hf.at0) / 2u) / (hf.frame - hf.at0));
                    hf.at0 = hf.frame;
                } else if (s.tick % 12u == 6u)
                    hf.at6 = hf.frame;
#endif
                s.drift = 0.5f - 0.5f * fm_cosf((float)(s.tick % (16u * TPBAR)) / (float)(16u * TPBAR) * 6.2831853f);
#ifdef PLAT_HOST
                {
                    uint32_t kicks = ps_ui.hits[HIT_KICK];
                    kv_step();
                    step(w);
                    if (ps_ui.hits[HIT_KICK] != kicks)
                        kv.cur |= 1u << (s.tick % TPBAR / 6u);
                }
#else
                step(w);
#endif
                s.tick++;
                ps_ui.tick = s.tick;
                s.next += tick_at(s.tick - 1u, s.tick_len);   /* (FUNK: swung) */
                s.next -= 1.0f;
                {   /* the second core's next piece: from here to the next tick (or the block's end) */
                    uint32_t e;
                    float x = s.next;
                    for (e = i + 1u; e < n; e++) {
                        if (x <= 0.0f)
                            break;
                        x -= 1.0f;
                    }
                    c2_go(i, e);
                }
            } else
                s.next -= 1.0f;
        }
        {
            float s_kick = kick(dt), s_bass = bass(w, dt), c, l = 0.0f, r = 0.0f, el = 0.0f, er = 0.0f, send, xl, xr;
            float al = 0.0f, ar = 0.0f, ll = 0.0f, lr = 0.0f, n = noise(), *pg = s.part_g, ml, mr;
            float ecap = ECHO_CAP(chill_on);
            float dt_e = fm_minf(s.tick_len * (float)ECHO_TICKS[(unsigned)par[P_ECHO_TIME] < 6u ? par[P_ECHO_TIME] : 0], ecap), ef;
            uint32_t d;
            int k;
            for (k = 0; k < NPART; k++)        /* the parts' gains glide to their mutes (~3 ms) */
                pg[k] += (((fx.muted | fx.out | fx.auto_out | s.strip) >> k & 1u ? 0.0f : 1.0f) - pg[k]) * 0.008f;
            s.hp_hz += (hp_to - s.hp_hz) * 0.001f;   /* ~23 ms */
            hp_g = fm_clampf((s.hp_hz - 10.0f) / 30.0f, 0.0f, 1.0f);   /* (in and out by degrees: no step) */
            if (s.hp_hz > 10.0f) {     /* FILTER: the bass thinned from under (a Chamberlin's high, 12 dB an octave) */
                float f = 6.2831853f * s.hp_hz / PS_SR, hi = s_bass - s.hp_b[0] - s.hp_b[1];
                s.hp_b[1] += f * hi;
                s.hp_b[0] += f * s.hp_b[1];
                s_bass += (hi - s_bass) * hp_g;
            } else
                s.hp_b[0] = s.hp_b[1] = 0.0f;
            c = kick_g * pg[PART_KICK] * s_kick + bass_g * pg[PART_BASS] * s_bass;
            perc(w, dt, &l, &r);
            if (wd.on)                 /* (the woody percussion: PERC's level, mute, TONE and send over it too) */
                wood(&l, &r);
            if (cf.p_lp < 1.0f) {      /* TONE under 50: darker */
                s.p_lp[0] += (l - s.p_lp[0]) * cf.p_lp;
                s.p_lp[1] += (r - s.p_lp[1]) * cf.p_lp;
                l = s.p_lp[0];
                r = s.p_lp[1];
            } else
                s.p_lp[0] = s.p_lp[1] = 0.0f;
            l *= pg[PART_PERC];
            r *= pg[PART_PERC];
            el = ebl[i];                   /* the events: a block late, from the second core */
            er = ebr[i];
            send = 0.5f * (el + er) * ev_g * send_g * pg[PART_EVENTS] + perc_g * (l + r) * perc_send;
            if (kick_send > 0.0f)      /* (post-mute, as all of them; at 0 nothing added: as before) */
                send += kick_g * pg[PART_KICK] * s_kick * kick_send;
            if (bass_send > 0.0f)
                send += bass_g * pg[PART_BASS] * s_bass * bass_send;
            el *= pg[PART_EVENTS];
            er *= pg[PART_EVENTS];
            {   /* the line: softer in a break, and more of it into the echo */
                float lg = line_g * pg[PART_LINE] * (s.sec == SEC_BREAK ? (s.intro ? 0.3f : 0.6f) : s.ib ? 0.3f : 1.0f);
                send += ln_render(w, dt, &ll, &lr) * lg * (s.sec == SEC_MAIN ? 0.5f : 1.2f) * line_send;
                if (LNB.t >= 0.0f) {   /* B (LINE 2) */
                    ln_par_t bp;
                    bp.wet = cf.lb_wet, bp.k = cf.lb_k, bp.g = cf.lb_g;
                    bp.dep = cf.lb_dep, bp.inc = cf.lb_inc, bp.am = cf.lb_am;
                    send += lb_render(&bp, (float)par[P_LB_LEVEL] / 70.0f, dt, &ll, &lr) * lg *
                            (s.sec == SEC_MAIN ? 0.5f : 1.2f) * line_send;
                }
                ll *= lg;
                lr *= lg;
            }
            {   /* the meters: each part's peak as heard (the percussion's before the riser joins it) */
                float a = pg[PART_ATMOS];
                pk[PART_KICK] = fm_maxf(pk[PART_KICK], fm_fabsf(kick_g * pg[PART_KICK] * s_kick));
                pk[PART_BASS] = fm_maxf(pk[PART_BASS], fm_fabsf(bass_g * pg[PART_BASS] * s_bass));
                pk[PART_PERC] = fm_maxf(pk[PART_PERC], perc_g * fm_maxf(fm_fabsf(l), fm_fabsf(r)));
                pk[PART_EVENTS] = fm_maxf(pk[PART_EVENTS], ev_g * fm_maxf(fm_fabsf(el), fm_fabsf(er)));
                pk[PART_LINE] = fm_maxf(pk[PART_LINE], fm_maxf(fm_fabsf(ll), fm_fabsf(lr)));
                send += perc_g * riser(n, &l, &r) * 0.5f + abw[i] * a;
                al = abl[i] * a;
                ar = abr[i] * a;
                pk[PART_ATMOS] = fm_maxf(pk[PART_ATMOS], fm_maxf(fm_fabsf(al), fm_fabsf(ar)));
            }
            /* the last words held: nothing else into the echo (the loop first emptied: its feedback off for one
             * echo's time); in and out by degrees, exactly 1 and 0 at rest */
            vp.shut += (vp.hold - vp.shut) * 0.005f;
            vp.ret += (vp.ret_to - vp.ret) * 0.002f;
            if (vp.ret_to >= 1.0f && vp.ret > 0.9999f)
                vp.ret = 1.0f;
            if (vp.hold <= 0.0f && vp.shut < 0.001f)
                vp.shut = 0.0f;
            vp.cut += ((vp.flush ? 1.0f : 0.0f) - vp.cut) * 0.01f;
            if (vp.flush)
                vp.flush--;
            else if (vp.cut < 0.001f)
                vp.cut = 0.0f;
            send *= 1.0f - vp.shut;
            if (vp.act) {              /* an intro's voice (vox.c): beside the atmos, its throws into the echo */
                float vl, vr;
                send += vp_frame(&vl, &vr);
#ifdef PLAT_HOST
                if (vp.on)
                    vp.sum_v += (double)(vl * vl + vr * vr), vp.sum_a += (double)(al * al + ar * ar);
#endif
                al += vl;
                ar += vr;
            }
            if (s.echo_d < 1.0f)
                s.echo_d = dt_e;
            {   /* the echo's kind, by degrees (~45 ms) */
                int ek = echo_kind;
                s.e_route += ((ek == PS_ECHO_STRAIGHT ? 1.0f : 0.0f) - s.e_route) * 0.0005f;
                s.e_smear += ((ek == PS_ECHO_SMEAR ? 1.0f : 0.0f) - s.e_smear) * 0.0005f;
                s.e_tape += ((ek == PS_ECHO_TAPE ? 1.0f : 0.0f) - s.e_tape) * 0.0005f;
            }
            if (s.e_tape > 0.0005f) {  /* TAPE: wow (0.6 Hz) and flutter (6.3 Hz), ~0.5 % and ~0.15 % */
                if ((s.e_wow += 0.6f / PS_SR) >= 1.0f)
                    s.e_wow -= 1.0f;
                if ((s.e_flut += 6.3f / PS_SR) >= 1.0f)
                    s.e_flut -= 1.0f;
                dt_e = fm_minf(dt_e * (1.0f + s.e_tape * (0.005f * fm_sin_turns(s.e_wow) + 0.0015f * fm_sin_turns(s.e_flut))),
                               ecap);
            }
            if (dub_on()) {            /* DUB: half again as long over ~2 s, wavering ~0.9 % at 0.7 Hz */
                if ((s.dub_ph += 0.7f / PS_SR) >= 1.0f)
                    s.dub_ph -= 1.0f;
                dt_e = fm_minf(dt_e * 1.5f * (1.0f + 0.009f * fm_sin_turns(s.dub_ph)), ecap);
                s.echo_d += (dt_e - s.echo_d) * 0.00002f;
            } else
                s.echo_d += (dt_e * vp.sw - s.echo_d) * 0.0002f;   /* (vp.sw: an intro's last words' echo run down) ~0.1 s: a new time a short tape-like slide, no jump (DUB
                                                            * let go: springing back) */
            d = (uint32_t)s.echo_d;
            ef = s.echo_d - (float)d;
            if (!chill_on) {   /* between two samples */
                uint32_t a0 = (echo_w - d) % ECHO_N, a1 = (echo_w - d - 1u) % ECHO_N;
                xl = ((float)echo_buf[0][a0] + ((float)echo_buf[0][a1] - (float)echo_buf[0][a0]) * ef) * (1.0f / 32768.0f);
                xr = ((float)echo_buf[1][a0] + ((float)echo_buf[1][a1] - (float)echo_buf[1][a0]) * ef) * (1.0f / 32768.0f);
            } else {   /* CHILL: a sample a pair of frames (the pair's mean: centred half a frame in), between two */
                float r = ((float)(echo_w & 1u) - 0.5f - s.echo_d) * 0.5f, fl = fm_floorf(r), f = r - fl;
                uint32_t a0 = ((echo_w >> 1) + (uint32_t)(int32_t)fl) % ECHO_N, a1 = (a0 + 1u) % ECHO_N;
                xl = ((float)echo_buf[0][a0] + ((float)echo_buf[0][a1] - (float)echo_buf[0][a0]) * f) * (1.0f / 32768.0f);
                xr = ((float)echo_buf[1][a0] + ((float)echo_buf[1][a1] - (float)echo_buf[1][a0]) * f) * (1.0f / 32768.0f);
            }
            if (!frz)
                send = hp2(&echo_hp, send + fx_send * (1.0f - vp.shut), HP150);   /* nothing under 150 Hz into the echo */
            else
                send = 0.0f;
            {   /* PING-PONG: into the left the right's and the send, into the right the left's; STRAIGHT: each its own,
                 * the send into both. TAPE darker, driven a little; SMEAR blurred */
                float rt = s.e_route, tn = (tone + (1.0f - tone) * vp.open) * (1.0f - 0.35f * s.e_tape), wl, wr, f = fb * (1.0f - vp.cut);
                s.e_lp[0] += ((xr + (xl - xr) * rt) * f + send * (0.5f - 0.15f * rt) - s.e_lp[0]) * tn;
                s.e_lp[1] += ((xl + (xr - xl) * rt) * f + send * 0.35f * rt - s.e_lp[1]) * tn;
                wl = s.e_lp[0];
                wr = s.e_lp[1];
                if (s.e_smear > 0.0005f) {
                    wl += (smear(0, wl) - wl) * s.e_smear;
                    wr += (smear(1, wr) - wr) * s.e_smear;
                }
                if (s.e_tape > 0.0005f) {
                    float g = 1.0f + 0.5f * s.e_tape;
                    wl = soft(wl * g) / g;
                    wr = soft(wr * g) / g;
                }
                if (cr_lim) {          /* FEEDBACK over 95 (over the old range): the loop held, rounding off under
                                        * about -6 dB, its lows under ~30 Hz let out (it may grow: no drift); over 100
                                        * crushed: its levels and its rate fewer, each echo again */
                    s.cr_dc[0] += (wl - s.cr_dc[0]) * (6.2831853f * 30.0f / PS_SR);
                    s.cr_dc[1] += (wr - s.cr_dc[1]) * (6.2831853f * 30.0f / PS_SR);
                    wl = 0.5f * soft(2.0f * (wl - s.cr_dc[0]));
                    wr = 0.5f * soft(2.0f * (wr - s.cr_dc[1]));
                    if (cr_hold) {
                        if (s.cr_n == 0u) {
                            s.cr_h[0] = fm_floorf(wl * cr_lv + 0.5f) / cr_lv;
                            s.cr_h[1] = fm_floorf(wr * cr_lv + 0.5f) / cr_lv;
                            s.cr_n = cr_hold;
                        }
                        s.cr_n--;
                        wl = s.cr_h[0];
                        wr = s.cr_h[1];
                    }
                }
#ifdef PLAT_HOST
                host_echo_peak = fm_maxf(host_echo_peak, fm_maxf(fm_fabsf(wl), fm_fabsf(wr)));
#endif
                if (fx_on(FX_FREEZE)) {   /* FREEZE: for one echo's time what is above the kick and the
                                                    * bass (the sample before's) taken in, both sides as they are,
                                                    * its ends ~2 ms slopes (the loop's seam: no click); then the echo
                                                    * as it is, again and again */
                    if (s.frz_t < s.echo_d) {
                        float win = fm_clampf(fm_minf(s.frz_t, s.echo_d - s.frz_t) / 88.0f, 0.0f, 1.0f);
                        wl = s.e_lp[0] = s.up[0] * win;
                        wr = s.e_lp[1] = s.up[1] * win;
                    } else {
                        wl = s.e_lp[0] = xl;
                        wr = s.e_lp[1] = xr;
                    }
                    s.frz_t += 1.0f;
                } else
                    s.frz_t = 0.0f;
                if (!chill_on) {
                    echo_buf[0][echo_w % ECHO_N] = (int16_t)(soft(wl) * 32767.0f);   /* (a throw rounded, not cut) */
                    echo_buf[1][echo_w % ECHO_N] = (int16_t)(soft(wr) * 32767.0f);
                } else {       /* CHILL: low-passed (~9 kHz, two poles: nothing folding back), a pair's mean each second
                                * frame */
                    float *a = s.eh_lp[0], *b = s.eh_lp[1];
                    a[0] += (wl - a[0]) * 0.72f;
                    a[1] += (a[0] - a[1]) * 0.72f;
                    b[0] += (wr - b[0]) * 0.72f;
                    b[1] += (b[0] - b[1]) * 0.72f;
                    if (echo_w & 1u) {
                        echo_buf[0][(echo_w >> 1) % ECHO_N] = (int16_t)(soft(0.5f * (s.eh_prev[0] + a[1])) * 32767.0f);
                        echo_buf[1][(echo_w >> 1) % ECHO_N] = (int16_t)(soft(0.5f * (s.eh_prev[1] + b[1])) * 32767.0f);
                    }
                    s.eh_prev[0] = a[1];
                    s.eh_prev[1] = b[1];
                }
            }
            echo_w++;
            ml = perc_g * l + ev_g * el + ll + al;     /* above the kick and the bass: WASH and DUB take it */
            mr = perc_g * r + ev_g * er + lr + ar;
            if (s.hp_hz > 10.0f) {     /* FILTER: the rest thinned from under too */
                float f = 6.2831853f * s.hp_hz / PS_SR, hl = ml - s.hp_u[0][0] - s.hp_u[0][1],
                      hr = mr - s.hp_u[1][0] - s.hp_u[1][1];
                s.hp_u[0][1] += f * hl;
                s.hp_u[0][0] += f * s.hp_u[0][1];
                s.hp_u[1][1] += f * hr;
                s.hp_u[1][0] += f * s.hp_u[1][1];
                ml += (hl - ml) * hp_g;
                mr += (hr - mr) * hp_g;
            } else
                s.hp_u[0][0] = s.hp_u[0][1] = s.hp_u[1][0] = s.hp_u[1][1] = 0.0f;
            s.lp_g += ((lp_on ? 1.0f : 0.0f) - s.lp_g) * 0.0005f;   /* ~45 ms */
            if (s.lp_g > 0.0005f) {    /* SINK: the rest closing from above (a Chamberlin's low, a little peak) */
                float f = cf.lp_f;
                s.lp_u[0][0] += f * s.lp_u[0][1];
                s.lp_u[0][1] += f * (ml - s.lp_u[0][0] - 0.7f * s.lp_u[0][1]);
                s.lp_u[1][0] += f * s.lp_u[1][1];
                s.lp_u[1][1] += f * (mr - s.lp_u[1][0] - 0.7f * s.lp_u[1][1]);
                ml += (s.lp_u[0][0] - ml) * s.lp_g;
                mr += (s.lp_u[1][0] - mr) * s.lp_g;
            } else
                s.lp_u[0][0] = s.lp_u[0][1] = s.lp_u[1][0] = s.lp_u[1][1] = 0.0f;
            s.up[0] = ml;              /* (FREEZE takes it in) */
            s.up[1] = mr;
            {   /* FREEZE: the return lifted (fx.c) */
                float rg = fm_maxf(ret_g, fx.ret_lift) * (e_fade = fm_maxf(0.0f, e_fade - e_step)) *
                           (1.0f + VS_LIFT * vp.shut) * (1.0f + VS_WIND * vp.open) * vp.ret;   /* (the intro's last words held: lifted, then faded) */
#ifdef PLAT_HOST
                if (vp.hold > 0.0f && !vp.release) {
                    vp.jerk = fm_maxf(vp.jerk, fm_maxf(1000.0f * fm_fabsf(s.echo_d - vp.was_d), 100000.0f * fm_fabsf(vp.ret - vp.was_g)));
                    vp.was_d = s.echo_d;
                    vp.was_g = vp.ret;
                }
                if (vp.hold > 0.0f) {  /* the held words' echo: a pass is heard if it returns over -34 dB */
                    vp.rp_pk = fm_maxf(vp.rp_pk, fm_maxf(fm_fabsf(rg * xl), fm_fabsf(rg * xr)));
                    if ((vp.rp_ph += 1.0f / fm_maxf(s.echo_d, 1.0f)) >= 1.0f) {
                        vp.rp_n += vp.rp_pk > 0.02f;
                        vp.rp_ph -= 1.0f;
                        vp.rp_pk = 0.0f;
                    }
                }
#endif
                outl[i] = c + ml + rg * xl;
                outr[i] = c + mr + rg * xr;
            }
            fx_send = fx_render(s.tick_len, &outl[i], &outr[i], ml, mr, n, perc_g * pg[PART_PERC] * s.c_out);
            {   /* the master: trimmed (the groove's peaks near 0.88), a limiter over 0.89 (at once down, back in
                 * ~90 ms, the two sides together), and a soft clip for what still gets past */
                float ol, orr, pk;
                s.gap_g += ((s.gap ? 0.0f : 1.0f) - s.gap_g) * 0.012f;   /* GAP: all of it out, ~2 ms slopes */
                ol = outl[i] * MASTER_TRIM * s.gap_g;
                orr = outr[i] * MASTER_TRIM * s.gap_g;
                pk = fm_maxf(fm_fabsf(ol), fm_fabsf(orr));
                if (pk * s.lim > 0.89f)
                    s.lim = 0.89f / pk;
                else
                    s.lim += (1.0f - s.lim) * 0.00025f;
                outl[i] = soft(ol * s.lim);
                outr[i] = soft(orr * s.lim);
            }
#ifdef PLAT_HOST
            {   /* (the host's checks: the largest step from one frame to the next, a click's size) */
                static float prev[2];
                host_step = fm_maxf(host_step, fm_maxf(fm_fabsf(outl[i] - prev[0]), fm_fabsf(outr[i] - prev[1])));
                prev[0] = outl[i];
                prev[1] = outr[i];
            }
#endif
        }
    }
#ifdef PLAT_HOST
    if (fx.cur.id >= 0)
        host_vrate = voice_rate(&fx.cur);
#endif
    {   /* the meters (the UI reads them): a peak held, falling back ~20 dB in 0.3 s */
        static float held[NPART];
        float fall = fm_expf(-(float)n / (0.13f * PS_SR));
        int k;
        for (k = 0; k < NPART; k++) {
            held[k] = fm_maxf(pk[k], held[k] * fall);
            if (held[k] < 0.0005f)
                held[k] = 0.0f;
            ps_ui.meter[k] = (uint8_t)(held[k] >= 1.0f ? 255.0f : held[k] * 255.0f);
        }
    }
    c2_wait();                         /* the last piece */
    c2_check(atm_rd ^ 1u, n);
    atm_rd ^= 1u;
    atm_have = n;
}

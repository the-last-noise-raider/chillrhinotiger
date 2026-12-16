/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 hacha
 * Started from fm1-base's template app (charlesvestal/fm1-base, template/app.c, MPL-2.0, by Charles Vestal) and
 * rewritten; a few of its idioms remain (the settings' defaults, app_say(), the keys' edges). The pages, the rule
 * over the knobs and the knob strip follow PaperLagoon's (after HYP-1's). */
/* RhinoTiger on fm1-base: the app's unity build (compiled into fm1-base's, after the platform: gfx.c and
 * announce.c are in scope), the glue to the engine (dsp/psy.c, its own -O2 unit) and the screen.
 *
 * Pages, as HYP-1's: SELECT turns through all of them, a button jumps to its own (again: the next of its own) and is
 * lit while one of its pages shows; the rule over the knobs says which page, and where it is among them. Every button
 * but PLAY and REC is a page's. HOME the groove as a whole, SEQ its phases; SEL, ENV and LFO the sounds, whatever
 * their names (the low end; the struck, the thrown and the air; the line), a part's pattern its second page; EDIT the mix. The
 * parts' levels and sends are MIX's only.
 *   1 MAIN (HOME)            the macros: K1..K4 Energy, Detail, Dark (CHILL: FUNK), Drift
 *   2 GROOVE (HOME again)    K1..K4 Tempo (the world's, moved), Root, Fills (how often), Sit out (how often a part
 *                            rests a phrase)
 *   3 BREAK (SEQ)            the breaks: K1..K3 Breaks (how often one comes on its own; 0: only when cued), Length (its
 *                            bars: the world's, 4..32), Gap (bars after a drop before one comes on its own); K4 Morph
 *                            (how often the kit changes on its own: at a drop, or a long groove's 32-bar block)
 *   4 BUILD (SEQ again)      the builds: K1 Type (AUTO, or one held), K2 Ending (their last bar's: AUTO, or one held),
 *                            K3 Length (2, 4, 8 bars). K1, K2 offer the mode's own (ps_build_ok, ps_end_ok): CHILL
 *                            DUB and STRIP, and nothing heavy
 *   5 AUTO (SEQ, a third)    AUTO PLAY (auto.h), a set played as a DJ would: K1 on or off, K2 its minutes (30, 60, 90,
 *                            endless), K3 its seed (0: a random one each time), K4 how much it plays the effects, the parts
 *                            and the keys (hands.h)
 *   6 KICK (SEL)             K1..K4 Tune, Drive, Punch, Decay (its body: short and tight, or long and full)
 *   7 BASS (SEL again)       K1..K4 Bite, Decay (how fast the bite closes), Length, Drive (as LINE's)
 *   8 PERC (ENV)             K1..K4 Hats, Open (the open hat's length), Clap, Tone (all of it brighter, darker)
 *   9 EVENTS (ENV again)     K1..K4 Density, Runs, Pitch (semitones), Spread (0 the middle; up, wider, and each
 *                            crossing to the other side)
 *  10 ATMOS (ENV, a third)   K1..K4 Colour, Air, Motion (its sway's speed; past the middle the sway also opens and
 *                            closes it, more), Depth (how far)
 *  11 LINE (LFO)             K1..K4 Bite (the modulation's height), Decay (its fall), Length, Drive
 *  12 LINE SEQ (LFO again)   K1..K4 Density, Mutate, Range (how far the notes go up), Slide (how many); ALGORITHM
 *                            its style (AUTO: each phrase one; SPARSE: the phrase as it was; RIFF: a short cell over
 *                            and over, line.c). On a riff (RIFF, or AUTO's phrase of one) the knobs are its own:
 *                            K1..K4 Density, Mutate, Jump (how far its notes jump), Hold (now and then a note held);
 *                            on AUTO its own, whichever plays: K1..K4 Riff (how often the riff), Swap (how often a
 *                            phrase turns to the other), Density and Mutate (both's, less or more)
 *  13 LINE 2 (LFO, a third)  the line's second voice, B: K1 Mode (how it shares the phrase: OFF, AUTO, FILL, ANSWER
 *                            1/2, ANSWER 1, ANSWER 2, ANSWER 4, CANON), K2 its Level, K3 its Octave (-1 one under A's,
 *                            +0 A's, +1 one over), K4 its Density;
 *                            ALGORITHM its type (A's FM voice: SAME, A's type; or ACID .. TWIN, the line's; CHILL: FLUTE, WHISTLE too)
 *  14 LINE 2 SOUND (LFO, a fourth)  B's sound, moved from A's (50: as A's): K1..K4 Tone (darker, brighter), Decay
 *                            (its fall and its notes shorter, longer), Mod (its own: 0 none; low, its modulation
 *                            swinging on the beat's divisions, a wobble; high, fast, its level too, a buzz), Drive
 *                            (LINE's, less, more); ALGORITHM its type, as on LINE 2
 *                            On any LINE page LFO acts as it is let go (tapped: the next); held, the line's
 *                            phrase drawn anew from the next bar
 *  15 MIX (EDIT)             K1 the track (the six parts, as the pages), K2 its level, K3 its send into the echo
 *                            (the kick's and the bass's: CHILL only, at first 0; in PSY not shown), K4 its mute
 *                            (right on, left off); a strip a track, its meter, its level and its send
 *  16 ECHO (FX)              K1..K4 Feedback, Tone, Time, Level (the return)
 *  17 GLOBAL (GLO)           K1..K2 Lights (the buttons' glow), Theme (the screen's colours and how they move: NEON,
 *                            ACID, INFRA, ICE, MONO); K3 shows the audio's load (CPU); K4 none; SAVE here keeps
 *                            it all (tapped: as it is let go); held 1.5 s, every knob of every page back where it
 *                            began (the world's own sound: the knobs move from it), not kept until SAVE (SAVE lit);
 *                            the world, the lights and the theme stay
 * A value set but not yet the music's (it waits for the beat, a phrase, a build) is marked: a number in a colour, green
 * for a small change, redder the bigger (pend_col); a word (a world's, a shape's, ...) blinking (pend_knob).
 * PRESETS: the world (CHILL: along its route, psy.c ROUTE; the tempo gliding to it), from the next bar (the header's name changes, till then blinking, resting white a
 * moment; no message over the BPM). PLAY:
 * play or rest. ALGORITHM: the type of the page's part (the bass's: a drop chooses another on its own); on LINE 2 the line's second voice's; on GROOVE the bass's shape, on ECHO the echo's kind; on MAIN the kit (forward: one part or a few of
 * those heard another type as the next bar begins, more turns more parts, and the groove another shape for four
 * bars, GROOVE's staying; back: the kit before); on GLOBAL none. OCT- / OCT+: the keys' events an octave down or up (-1..+2; both lit away from 0). REC tapped:
 * the keys' throws taken into a loop from the next bar, four bars at most (blinking on the eighths till then, on the
 * beats while it takes, the rule counting its bars; a key a sixteenth early begins it; tapped again: armed, not;
 * taking, it ends with that bar, the loop as long as its bars), then it loops, lit; held: the loop gone.
 * SAVE and ARP, side by side, the sections (but on GLOBAL, where SAVE keeps the settings): SAVE down, a break from
 * the next bar (in a break or a build: nothing); ARP up, a build from the next bar (from the groove or a break), the
 * drop after it (in a build: the drop at the next bar); ARP held, the drop at the next bar. SAVE lit in a break, ARP
 * quick in a build; either lit while its cue waits. SAVE twice within 400 ms: an intro (play_begin below); resting,
 * it arms one for the next PLAY or MIDI start or continue (SAVE lit), twice again not; the first PLAY or MIDI start
 * after power-on begins in one by itself, a voice bank on it and AUTO PLAY off.
 * The keys play no notes: each throws an event into the music on the next sixteenth (dsp/events.c); the screen
 * names it at once. On ECHO (FX) they are the performance instead (dsp/fx.c), and the screen
 * shows them: the white keys a grid of sixteen effects, four rows of four (REPEAT, FILTER, SPACE, MOTION; each row's
 * first key glows, the glow's high there), each while held; the black keys the parts, F#3 G#3 A#3 C#4 D#4 F#4 muted
 * (tapped, again: back; lit while sounding: KICK, BASS, PERC, EVENTS, ATMOS, LINE, the sounds' pages' order), G#4 a
 * fill on the next beat, A#4 half time while held (the kick on 1 and 3, the bass's roll in eighths), C#5 a gap (the
 * last beat to come of a bar silent: before a drop), D#5 the kick and the bass out while held (a break), F#5 every
 * part back. A key does what it did when pressed until let go. */
#include "fastmath.h"
#include "psy.h"
#include "logo.h"
#include "face.h"

#define SET_MAGIC 0x46544852u            /* "RHTF": the settings record (2: the atmos's four; 3: the line's, 8 worlds;
                                          * 4: PHASE's four, the breaks' switch gone into BREAKS; 5: MIX's TOP; 6: the
                                          * percussion's and the line's sends, TOP gone; 7: the sounds' new eight; 8:
                                          * BREAK's MORPH, the last; 9: AUTO's two, after the parameters: a 7's and an
                                          * 8's taken, what they lack at its default; A: PERFORM, the last: a 9's too;
                                          * B: LINE 2's four parameters, AUTO's three after them: an A's taken too;
                                          * C: the riff's four: a B's taken too; D: LINE 2 SOUND's four: a C's
                                          * taken too; E: LINE SEQ AUTO's four: a D's taken too; F: the kick's and
                                          * the bass's sends, the wood's four: an E's taken too) */
#define SET_MAGICE 0x45544852u           /* "RHTE" */
#define P_NPARAMS_E P_KICK_SEND          /* the parameters an E's record holds */
#define SET_MAGICD 0x44544852u           /* "RHTD" */
#define P_NPARAMS_D P_LA_RIFF            /* the parameters a D's record holds */
#define SET_MAGICC 0x43544852u           /* "RHTC" */
#define P_NPARAMS_C P_LB_TONE            /* the parameters a C's record holds */
#define SET_MAGICB 0x42544852u           /* "RHTB" */
#define P_NPARAMS_B P_RF_DENSITY         /* the parameters a B's record holds */
#define SET_MAGICA 0x41544852u           /* "RHTA" */
#define P_NPARAMS_A P_LB_MODE            /* the parameters an A's record holds (a 9's, an 8's; a 7's one fewer) */
#define SET_MAGIC7 0x37544852u           /* "RHT7" */
#define SET_MAGIC8 0x38544852u           /* "RHT8" */
#define SET_MAGIC9 0x39544852u           /* "RHT9" */
typedef struct {
    uint32_t magic;
    uint8_t world;
    uint8_t lights;                      /* the buttons' glow: 0 off, 1 low, 2 high */
    uint8_t theme;                       /* THEME (the screen's colours and their movement) */
    uint8_t flags;                       /* SET_MIDI (no longer read), SET_CHILL */
    int16_t par[P_NPARAMS];
    uint8_t auto_len, auto_set;          /* AUTO PLAY's: 30, 60, 90 minutes, without end; its seed (0: a random one) */
    uint8_t auto_perf;                   /* its hands, how much (0..100) */
} settings_t;
static settings_t set;
_Static_assert(sizeof(settings_t) <= 4096u - 256u, "the settings fit their flash sector's payload (base storage.c)");
#define SET_MIDI 2u                      /* v1.0's MIDI IN (GLOBAL's K4): MIDI in always on now; a save with it
                                          * still read */
#define SET_CHILL 4u                     /* MODE (GLOBAL's K4): CHILL, the chill worlds (PS_WORLD_CHILL0 on) */
static uint8_t last_world[2] = {2, PS_WORLD_CHILL0};   /* the world last played in each mode, PSY's and CHILL's (not
                                                        * kept: at first COLD SIGNAL, and the boot's world) */
static int mode_chill(void) { return (set.flags & SET_CHILL) != 0u; }
static uint8_t set_dirty;                /* changed since the last save: SAVE is lit */
#define NTHEME 5                         /* THEME's (the screen's): NEON, ACID, INFRA, ICE, MONO */
static void theme_apply(void);
static const char *theme_name(int t);


/* ------------------------------------------------------------------ audio --- */
static float eng_l[APP_BLOCK], eng_r[APP_BLOCK];
static float gain_now;                   /* glides to MASTER: no step at a block's edge */
static volatile float au_fade = 1.0f;    /* AUTO PLAY's set ending (auto.h) */

static volatile uint8_t boot_hold;       /* at boot, till the logo goes (or PLAY or MIDI's start, stop or continue):
                                         * the engine held, silent; it rests after (ChillRhinoTiger starts paused:
                                         * PLAY or MIDI's start plays) */
static uint8_t intro_armed;              /* an intro waiting for the next PLAY (SAVE twice, resting) */
static uint8_t played;                   /* a PLAY since power-on (the first one: the intro, a voice bank there) */
static volatile uint32_t cpu_peak;       /* the render's longest block these 3 seconds so far, % of its time */
static uint32_t cpu_peak_shown, cpu_peak_at;   /* (the last 3 seconds', shown; when they began) */
static volatile uint32_t shed_n;         /* how often it went lighter since the start */
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t i, t0 = plat_ticks24(), pc;
    float gain = au_fade * (float)master_q12 / 4096.0f * 8388000.0f;   /* MASTER, read once a block: the engine's 1.0 (its
                                                                * limit) is full scale at the top */
    if (boot_hold) {                         /* the logo: silence, the engine not yet begun (it starts as it went) */
        for (i = 0; i < 2u * n; i++)
            lr[i] = 0;
        return;
    }
    ps_render(eng_l, eng_r, n);
    for (i = 0; i < n; i++) {
        gain_now += (gain - gain_now) * 0.004f;                  /* ~5 ms: turning MASTER does not click */
        lr[2 * i] = (int32_t)(eng_l[i] * gain_now);
        lr[2 * i + 1] = (int32_t)(eng_r[i] * gain_now);
    }
    pc = (plat_ticks24() - t0) * 441u / (n * 2400u);   /* (ticks of 24 MHz, of n frames' at 44.1 kHz) */
#ifdef PLAT_HOST
    pc = plat_cpu_pct();                 /* (the host's clock is the simulation's: its own reading) */
#endif
    if (pc > cpu_peak)
        cpu_peak = pc;
}

static void theme_dark(void);
void app_panic(void)                     /* (base: before its own screens, an update's, a restore's) silence; the theme's
                                          * dark palette, which their grey and white on black are drawn in (CHILL's light
                                          * one would leave them dim or unseen; app_ui_init brings it back) */
{
    ps_play(0);
    theme_dark();
}

static volatile uint32_t shed_at;        /* the render last over its time (plat_ms; 0: not lately) */
void app_overload(void)                  /* the render over 90 % of its time: lighter, for 8 seconds after the last */
{
    if (!shed_at)
        shed_n++;
    ps_shed(1);
    shed_at = plat_ms() | 1u;
}

/* --------------------------------------------------------------- settings --- */
/* power-on: always CHILL, the route's first world (STILL WATER 1), whatever was saved; the knobs, Lights and THEME stay
 * as they are */
static void boot_world(void)
{
    set.world = (uint8_t)ps_route_world(0);
    set.flags = (uint8_t)(set.flags | SET_CHILL);
}

static void settings_defaults(void)
{
    int p;
    set.magic = SET_MAGIC;
    set.lights = 1;
    set.flags = 0;
    boot_world();                        /* (ChillRhinoTiger starts in CHILL; RhinoTiger's: COLD SIGNAL, PSY) */
    set.theme = 0;                       /* NEON */
    for (p = 0; p < P_NPARAMS; p++)
        set.par[p] = ps_param(p)->def;
    set.auto_len = 1;                    /* AUTO: 60 minutes, a random seed */
    set.auto_set = 0;
    set.auto_perf = 50;
}

static int32_t par_hi(int p)             /* a parameter's highest in the mode now: PSY's echo TIME RhinoTiger's (to
                                          * 1/4T), CHILL's longer (1/4, 3/8: its echo at half the rate); FEEDBACK to 120 in
                                          * both (over 100 held and crushed) */
{
    if (!mode_chill() && p == P_ECHO_TIME)
        return 3;
    return ps_param(p)->hi;
}
static void par_fit(void)                /* the parameters inside the mode's (into PSY; a load) */
{
    int p;
    for (p = 0; p < P_NPARAMS; p++)
        if (set.par[p] > par_hi(p)) {
            set.par[p] = (int16_t)par_hi(p);
            ps_set(p, set.par[p]);
        }
}

/* SAVE held while it plays: the knobs glide back to where they began (at once was too abrupt), from then to the first
 * beat of the bar after next (one to two bars, ending on a one). The wide ones (a span of 50 or more: the levels, TEMPO,
 * FEEDBACK ...) step there as the ticks go (knobs_glide); the stepped ones (ROOT, TIME, the lengths, LINE 2's MODE and
 * OCTAVE ...) change on that beat, the engine's (ps_set_at_bar). A knob turned meanwhile, or AUTO PLAY's, leaves it;
 * resting, they are there at once (knobs_default) */
enum { KG_WIDE = 1, KG_STEP = 2 };
static struct {
    uint8_t on;
    uint8_t mv[P_NPARAMS];               /* each knob: gliding (KG_*), or not (0) */
    int16_t from[P_NPARAMS];             /* where it began */
    uint32_t t0, t1;                     /* the glide's ticks: began, ends (a bar's first) */
} kg;

/* MAIN's third knob is PSY's DARK and CHILL's FUNK (one parameter, P_DARK): each mode keeps its own value, as it keeps
 * its world, changed over as the other mode's world begins (the settings keep the one of the mode saved) */
static int16_t dark_of[2] = {50, 50};    /* (PSY's, CHILL's: while the other's is in the parameter) */
static uint8_t dark_mode = 1;            /* (whose the parameter is) */
static void settings_apply(void)
{
    int p;
    kg.on = 0;                           /* (a glide going on: given up, these instead) */
    for (p = 0; p < P_NPARAMS; p++)
        ps_set(p, set.par[p]);
    ps_chill(mode_chill());
    par_fit();
    ps_world(set.world);
    theme_apply();
}

void app_init(void)
{
    int p, ok;
    ps_init();
    if (plat_cpu2_set(1) == 0)           /* the second core (only now, at power-on): the atmos renders there */
        ps_cores(plat_cpu2_run, plat_cpu2_wait, plat_cpu2_on);
    {   /* (an E's: without the kick's and the bass's sends and the wood's four; a D's: without LINE SEQ AUTO's four too; a C's: without LINE 2 SOUND's four too; a B's: without the riff's four too, AUTO's three after its parameters; an A's: without LINE 2's four too; a 9's: without PERFORM too; an 8's:
         * without AUTO's two too; a 7's: without MORPH too, the last parameter) */
        int n = plat_store_load(OBJ_SETTINGS, &set, sizeof set);
        uint32_t end8 = (uint32_t)((char *)&set.par[P_NPARAMS_A] - (char *)&set), end7 = end8 - (uint32_t)sizeof set.par[0];
        int old7 = n == (int)((end7 + 3u) & ~3u) && set.magic == SET_MAGIC7,
            old8 = n == (int)((end8 + 3u) & ~3u) && set.magic == SET_MAGIC8,
            old9 = n == (int)((end8 + 2u + 3u) & ~3u) && set.magic == SET_MAGIC9,
            oldA = n == (int)((end8 + 3u + 3u) & ~3u) && set.magic == SET_MAGICA;
        uint32_t endB = (uint32_t)((char *)&set.par[P_NPARAMS_B] - (char *)&set),
                 endC = (uint32_t)((char *)&set.par[P_NPARAMS_C] - (char *)&set),
                 endD = (uint32_t)((char *)&set.par[P_NPARAMS_D] - (char *)&set),
                 endE = (uint32_t)((char *)&set.par[P_NPARAMS_E] - (char *)&set);
        int oldB = n == (int)((endB + 3u + 3u) & ~3u) && set.magic == SET_MAGICB,
            oldC = n == (int)((endC + 3u + 3u) & ~3u) && set.magic == SET_MAGICC,
            oldD = n == (int)((endD + 3u + 3u) & ~3u) && set.magic == SET_MAGICD,
            oldE = n == (int)((endE + 3u + 3u) & ~3u) && set.magic == SET_MAGICE;
        ok = old7 || old8 || old9 || oldA || oldB || oldC || oldD || oldE ||
             (n == (int)sizeof set && set.magic == SET_MAGIC);
        if (old7 || old8 || old9 || oldA || oldB || oldC || oldD || oldE) {   /* AUTO's (what there is of them) where they are now,
                                                               * the new parameters' defaults (LINE 2's, the riff's,
                                                               * LINE 2 SOUND's, LINE SEQ AUTO's, the sends,
                                                               * the wood's) */
            uint32_t end = oldE ? endE : oldD ? endD : oldC ? endC : oldB ? endB : end8;
            for (p = 0; p < 3; p++)          /* (no memmove on the device; apart, the new place after the old) */
                (&set.auto_len)[p] = ((uint8_t *)&set)[end + (uint32_t)p];
            for (p = oldE ? P_NPARAMS_E : oldD ? P_NPARAMS_D : oldC ? P_NPARAMS_C : oldB ? P_NPARAMS_B : P_NPARAMS_A;
                 p < P_NPARAMS; p++)
                set.par[p] = ps_param(p)->def;
            set.magic = SET_MAGIC;
        }
        if (old7)
            set.par[P_MORPH] = ps_param(P_MORPH)->def;
        if (old7 || old8) {
            set.auto_len = 1;
            set.auto_set = 0;
        }
        if (old7 || old8 || old9) {
            set.magic = SET_MAGIC;
            set.auto_perf = 50;
        }
    }
    ok = ok && set.world < PS_NWORLD && set.lights <= 2u && set.theme < NTHEME &&
         (set.flags & ~(SET_MIDI | SET_CHILL)) == 0u && set.auto_len < 4u && set.auto_set <= 99u && set.auto_perf <= 100u;
    for (p = 0; ok && p < P_NPARAMS; p++)
        ok = set.par[p] >= ps_param(p)->lo && set.par[p] <= ps_param(p)->hi;
    if (!ok)
        settings_defaults();
    dark_of[0] = dark_of[1] = 50;
    dark_mode = 1;
    if (!mode_chill()) {                     /* (saved in PSY: its DARK is not CHILL's FUNK; kept for PSY) */
        dark_of[0] = set.par[P_DARK];
        set.par[P_DARK] = 50;
    }
    boot_world();                            /* (not the saved world and mode; nothing marked unsaved) */
    last_world[0] = 2;                       /* (PSY's at power-on COLD SIGNAL, as RAM starts: the host's "reboot" keeps it) */
    last_world[mode_chill()] = set.world;
    boot_hold = 1;                           /* (the boot's waits and the logo in silence: app_frame lets it go) */
    intro_armed = played = 0;
    vox_check();                             /* (the voice bank, if one is there: checked whole) */
    settings_apply();
    ps_play_now(0);                          /* paused from the first (a MODE turned in the logo: at once): PLAY, or
                                              * MIDI's start, plays */
}

/* ------------------------------------------------------------------ pages --- */
/* the pages in the panel's order: HOME the whole (MAIN, GROOVE); SEQ the sections (BREAK, BUILD) and AUTO PLAY (AUTO); the top row's middle three the sounds (SEL the
 * kick and the bass, ENV the percussion, the events and the atmos, LFO the line's four); EDIT the mix; FX the echo; GLO the global.
 * A button with two or three pages steps through them */
enum { PG_MAIN, PG_GROOVE, PG_BREAK, PG_BUILD, PG_AUTO, PG_KICK, PG_BASS, PG_PERC, PG_EVENTS, PG_ATMOS, PG_LINE, PG_LINE_SEQ,
       PG_LINE_B, PG_LINE_BS, PG_MIX, PG_ECHO, PG_GLOBAL, PG_WOOD, NPAGE };
static const char *const PAGE_NAME[NPAGE] = {"MAIN", "GROOVE", "BREAK", "BUILD", "AUTO", "KICK", "BASS", "PERC", "EVENTS", "ATMOS",
                                             "LINE", "LINE SEQ", "LINE 2", "LINE 2 SOUND", "MIX", "ECHO", "GLOBAL", "WOOD"};
static const uint8_t PAGE_BTN[NPAGE] = {B_HOME, B_HOME, B_SEQ, B_SEQ, B_SEQ, B_SEL, B_SEL, B_ENV, B_ENV, B_ENV, B_LFO, B_LFO, B_LFO, B_LFO, B_EDIT,
                                        B_FX, B_GLO, B_ENV};
/* the pages in their order: WOOD, PERC's second page, is CHILL's only, and stands after PERC (last in the enum: the
 * other pages keep their numbers) */
static int page_count(void) { return mode_chill() ? NPAGE : NPAGE - 1; }
static int page_at(int i)                /* the i-th page */
{
    if (!mode_chill() || i <= PG_PERC)
        return i;
    return i == PG_PERC + 1 ? PG_WOOD : i - 1;
}
static int page_pos(int p)               /* where page p stands */
{
    if (p == PG_WOOD)
        return PG_PERC + 1;
    return mode_chill() && p > PG_PERC ? p + 1 : p;
}
/* MIX's tracks: the parts (PART_*), each its level, its send into the echo and its mute. The kick's and the bass's
 * sends are CHILL's only (track_send; the echo's high-pass keeps their low end out of it) */
#define NTRACK NPART
/* (in the sounds' pages' order: the events, the atmos, then the line) */
static const int8_t TRACK_PART[NTRACK] = {PART_KICK, PART_BASS, PART_PERC, PART_EVENTS, PART_ATMOS, PART_LINE};
static const char *const TRACK_NAME[NTRACK] = {"KICK", "BASS", "PERC", "EVENTS", "ATMOS", "LINE"};
static const int8_t TRACK_LEVEL[NTRACK] = {P_KICK_LEVEL, P_BASS_LEVEL, P_PERC_LEVEL, P_EV_LEVEL, P_ATMOS_LEVEL,
                                           P_LINE_LEVEL};
static const int8_t TRACK_SEND[NTRACK] = {P_KICK_SEND, P_BASS_SEND, P_PERC_SEND, P_EV_ECHO, P_ATMOS_WASH,
                                          P_LINE_SEND};
static uint8_t mix_track;                /* MIX's K1: the track K2 and K3 act on */
static int track_send(int i)             /* track i's send now; -1: none, not shown (the kick's, the bass's in PSY) */
{
    int pt = TRACK_PART[i];
    return (pt == PART_KICK || pt == PART_BASS) && !mode_chill() ? -1 : TRACK_SEND[i];
}
/* the performance's keys (ECHO), and the parts muted (ECHO's black keys, MIX's K4) */
enum { ROLE_EVENT, ROLE_FX, ROLE_BLACK };
static struct {
    uint8_t role[NKEYS];                 /* what a key does, as it was pressed */
    uint16_t fx_held;
    uint8_t muted;                       /* as the UI asked (the engine's is ps_ui.muted) */
} pf;
/* a page's knobs: K1..K4's parameters (P_*; -1 none) */
static int page_par(int p, int k)
{
    static const int8_t PAR[NPAGE][4] = {
        {P_ENERGY, P_DETAIL, P_DARK, P_DRIFT},
        {P_TEMPO, P_ROOT, P_FILLS, P_SITOUT},
        {P_BREAKS, P_BREAK_LEN, P_GAP, P_MORPH},         /* BREAK: the breaks, and the kit changing on its own */
        {-1, -1, P_BUILD_LEN, -1},                       /* BUILD: K1 the builds' type, K2 their ending, K3 their bars */
        {-1, -1, -1, -1},                                /* AUTO: K1 on, K2 the set's minutes, K3 its seed, K4 PERFORM */
        {P_KICK_TUNE, P_KICK_DRIVE, P_KICK_PUNCH, P_KICK_DECAY},   /* (the levels and the sends: MIX's) */
        {P_BASS_BITE, P_BASS_DECAY, P_BASS_LEN, P_BASS_DRIVE},   /* (as LINE's) */
        {P_HATS, P_PERC_OPEN, P_CLAP, P_HAT_TONE},   /* (TONE: all of it, the clap's too) */
        {P_EV_DENSITY, P_EV_RUNS, P_EV_PITCH, P_EV_SPREAD},
        {P_ATMOS_COLOUR, P_ATMOS_AIR, P_ATMOS_MOTION, P_ATMOS_DEPTH},
        {P_LINE_BITE, P_LINE_DECAY, P_LINE_LEN, P_LINE_DRIVE},
        {P_LINE_DENSITY, P_LINE_MUTATE, P_LINE_RANGE, P_LINE_SLIDE},
        {P_LB_MODE, P_LB_LEVEL, P_LB_OCT, P_LB_DENSITY},   /* LINE 2: the line's second voice */
        {P_LB_TONE, P_LB_DECAY, P_LB_MOD, P_LB_DRIVE},   /* LINE 2 SOUND: its sound */
        {-1, -1, -1, -1},                                /* MIX: K1 the track, K2 its level, K3 its send, K4 its mute */
        {P_ECHO_FB, P_ECHO_TONE, P_ECHO_TIME, P_ECHO_LEVEL},
        {-1, -1, -1, -1},
        {P_WOOD_PATTERN, P_WOOD_LEVEL, P_WOOD_TUNE, P_WOOD_DENSITY},   /* WOOD (CHILL) */
    };
    static const int8_t RIFF[4] = {P_RF_DENSITY, P_RF_MUTATE, P_RF_JUMP, P_RF_HOLD};   /* LINE SEQ on a riff */
    static const int8_t AUTO[4] = {P_LA_RIFF, P_LA_SWAP, P_LA_DENSITY, P_LA_MUTATE};  /* LINE SEQ on AUTO */
    if (p == PG_MIX)
        return k == 1 ? TRACK_LEVEL[mix_track % NTRACK] : k == 2 ? track_send(mix_track % NTRACK) : -1;
    if (p == PG_LINE_SEQ && ps_line_style_now() == 0)   /* (AUTO: its own, whichever plays) */
        return AUTO[k & 3];
    if (p == PG_LINE_SEQ && ps_line_riff_now())
        return RIFF[k & 3];
    return PAR[clamp(p, 0, NPAGE - 1)][k & 3];
}
static const char *const LANE_NAME[NLANE] = {"KICK", "BASS", "PERC", "LINE", "EVENTS"};
static int page_lane(int p)              /* the lane a page acts on (the screen brightens it), or -1 */
{
    return p == PG_KICK ? LANE_KICK : p == PG_BASS ? LANE_BASS : p == PG_PERC || p == PG_WOOD ? LANE_PERC : p == PG_EVENTS ? LANE_EVENTS
         : p >= PG_LINE && p <= PG_LINE_BS ? LANE_LINE : -1;
}

enum { MSG_MODE = 1, MSG_SHAPE, MSG_KIT, MSG_KNOB };   /* ui.msg_pend */

static struct {
    char msg[2][32];
    uint32_t msg_until;
    uint32_t world_until;                /* PRESETS turned: resting, the header's name white till (0: none) */
    uint32_t keys, btn;
    uint32_t klit;                       /* the keys lit (the host's checks) */
    uint32_t touched_at;                 /* the hand's latest touch (a key, a button, a knob) */
    uint32_t au_at;                      /* AUTO PLAY's latest effect (or half time, fill, gap, the kick or the bass out) */
    uint32_t au_since;                   /* its effects on the screen switched on or off, the last time */
    uint32_t au_flips;                   /* ... and how many times (the host's checks) */
    uint32_t au_tap[NPART];              /* a part out or back by AUTO PLAY: when its key's light began (if au_tapped) */
    uint32_t au_tapped;                  /* the parts whose key is lit so (bits) */
    uint8_t au_gone;                     /* its effects on the screen have gone off once (the first time is not held back) */
    uint8_t au_out;                      /* its parts out, as last seen */
    uint8_t au_show;                     /* its effects on the screen: the grid's picture, whatever the page */
    uint32_t turned_at[4];               /* each knob's last turn (the strip lights it) */
    uint32_t last_draw;
    uint32_t seen[NHIT];                 /* the engine's counts as last drawn */
    uint32_t struck_at[NLANE];           /* each lane's last note (the playhead's step flares) */
    uint32_t thrown_at;                  /* a key's event named on the screen since (0: none) */
    uint32_t arp_at;                     /* ARP pressed at (tapped: a build, or in one the drop; held: the drop) */
    uint8_t arp_held;                    /* ARP held long enough: the drop cued */
    uint32_t rec_at;                     /* REC pressed at (tapped: a take from the next bar; held: the loop gone) */
    uint8_t rec_held;                    /* REC held long enough: the loop gone */
    uint32_t lfo_at;                     /* LFO pressed on a LINE page at (tapped: the next page; held: a phrase anew) */
    uint8_t lfo_wait;                    /* LFO down on a LINE page, neither yet */
    uint32_t save_at;                    /* SAVE pressed on GLOBAL at (tapped: saved; held: the knobs' defaults) */
    uint8_t save_wait;                   /* SAVE down on GLOBAL, neither yet */
    uint32_t brk_at;                     /* SAVE's break cued at (again within 400 ms: the intro) */
    uint8_t brk_armed;
    uint32_t arm_at;                     /* resting, SAVE tapped at (again within 400 ms: the intro armed) */
    uint8_t arm_tap;                     /* that tap waiting */
    uint8_t kits_seen;                   /* the engine's kits as last said */
    float meter_s[NPART];                /* the mix's meters as drawn (falling back) */
    uint8_t msg_kit;                     /* the message a kit's: its words its parts' types, in their hues (the parts) */
    uint8_t msg_pend;                    /* the message's second part a value that may wait for the beat (MSG_*) */
    uint8_t msg_page, msg_k;             /* (MSG_KNOB: the knob it says) */
    int8_t thrown_type;
    uint8_t page;
    uint8_t redraw;
    int8_t oct;                          /* the keys' events' octave (OCT- / OCT+) */
    uint32_t logo_until;                 /* the logo stays until (the keys and knobs already work) */
    uint32_t logo_at;                    /* the logo began (its layers come one by one: LOGO_STEP) */
    uint8_t logo_layers;                 /* its layers drawn (LOGO_FACE ...) */
} ui;
static int page_part(int p)              /* the part a page shows (PART_*), or -1 */
{
    switch (p) {
    case PG_KICK: return PART_KICK;
    case PG_BASS: return PART_BASS;
    case PG_PERC:
    case PG_WOOD: return PART_PERC;
    case PG_LINE:
    case PG_LINE_SEQ:
    case PG_LINE_B:
    case PG_LINE_BS: return PART_LINE;
    case PG_EVENTS: return PART_EVENTS;
    case PG_ATMOS: return PART_ATMOS;
    default: return -1;
    }
}
static int algo_part(void)              /* ALGORITHM's part: the page's; on MIX, the track's (-1: none) */
{
    return ui.page == PG_MIX ? TRACK_PART[mix_track % NTRACK] : page_part(ui.page);
}

static int grid_mode(void) { return ui.page == PG_ECHO; }   /* the keys the performance's */

/* s copied into d (cap bytes with the terminator); returns the length written */
static uint32_t str_put(char *d, uint32_t cap, const char *s)
{
    uint32_t k = 0;
    if (!cap)
        return 0;
    for (; s && s[k] && k + 1 < cap; k++)
        d[k] = s[k];
    d[k] = 0;
    return k;
}

/* a whole number in decimal, a minus sign when below zero (b: 12 bytes). 32-bit only */
static void int_text(int32_t v, char *b)
{
    char t[10];
    uint32_t x = v < 0 ? 0u - (uint32_t)v : (uint32_t)v;
    int n = 0;
    if (v < 0)
        *b++ = '-';
    do {
        t[n++] = (char)('0' + x % 10u);
        x /= 10u;
    } while (x);
    while (n)
        *b++ = t[--n];
    *b = 0;
}

static void note_text(int note, char *b)  /* "F#" */
{
    static const char *const N[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    str_put(b, 4, N[((note % 12) + 12) % 12]);
}

void app_say(const char *a, const char *b)
{
    char line[50];
    uint32_t k;
    str_put(ui.msg[0], sizeof ui.msg[0], a);
    str_put(ui.msg[1], sizeof ui.msg[1], b);
    ui.msg_kit = 0;
    ui.msg_pend = 0;
    ui.msg_until = plat_ms() + 1300u;
    ui.redraw = 1;
    if (!ann_on())
        return;
    k = str_put(line, sizeof line, ui.msg[0]);
    if (ui.msg[1][0] && k + 1 < sizeof line) {
        line[k++] = ' ';
        str_put(line + k, sizeof line - k, ui.msg[1]);
    }
    ann_say(line, 0, ANN_NOW);
}

/* a page: the rule shows it (its name, and where it is among the pages); a screen reader hears "name n of m" */
static void page_go(int p)
{
    char t[32];
    uint32_t k;
    p = clamp(p, 0, NPAGE - 1);
    if (p == ui.page)
        return;
    ui.page = (uint8_t)p;
    ui.redraw = 1;
    if (!ann_on())
        return;
    k = str_put(t, sizeof t, PAGE_NAME[p]);
    k += str_put(t + k, sizeof t - k, " ");
    int_text(page_pos(p) + 1, t + k);
    k += 1;
    k += str_put(t + k, sizeof t - k, " of ");
    int_text(page_count(), t + k);
    ann_say(t, 0, ANN_NOW);
}

static void page_button(int b)           /* a page's button: its first page, or (on one of its pages) the next */
{
    int i, p, first = -1, n = page_count();
    for (i = 0; i < n; i++)
        if (PAGE_BTN[page_at(i)] == b && first < 0)
            first = page_at(i);
    if (first < 0)
        return;
    i = page_pos(ui.page) + 1;
    p = i < n ? page_at(i) : first;
    page_go(PAGE_BTN[ui.page] == b && PAGE_BTN[p] == b ? p : first);
}

#ifdef PLAT_HOST
static uint8_t host_auto_log;            /* "autolog on" */
static uint8_t host_jitter, host_skew;   /* "jitter on": a millisecond more, on every other frame (odd and even ms both) */
#endif
/* the ms for what is stamped and aged in the same frame; the host's can be jittered */
static uint32_t app_ms(void)
{
#ifdef PLAT_HOST
    return plat_ms() + host_skew;
#else
    return plat_ms();
#endif
}
#include "auto.h"                        /* AUTO PLAY */

/* the knobs of a page: K1..K4's names, values and positions ("": none) */
static int mode_waits(void);
static const char *knob_name(int page, int k)
{
    if (page == PG_MAIN && k == 2 && (mode_waits() ? !mode_chill() : mode_chill()))   /* (the world heard) */
        return "FUNK";
    if (page == PG_GLOBAL)
        return k == 0 ? "LIGHTS" : k == 1 ? "THEME" : k == 2 ? (plat_cpu2_on() ? "2 CORES" : "1 CORE") : "MODE";   /* (one
                                                         * core: the second given up, or never started) */
    if (page == PG_BUILD)
        return k == 0 ? "TYPE" : k == 1 ? "ENDING" : k == 2 ? "LENGTH" : "VOICE";
    if (page == PG_AUTO)
        return k == 0 ? "AUTO PLAY" : k == 1 ? "MINUTES" : k == 2 ? "SEED" : "PERFORM";
    if (page == PG_MIX)
        return k == 0 ? "TRACK" : k == 1 ? "LEVEL" : k == 2 ? (track_send(mix_track % NTRACK) < 0 ? "" : "SEND")
             : "MUTE";                   /* (no send: no SEND) */
    return page_par(page, k) < 0 ? "" : ps_param(page_par(page, k))->name;
}

static void par_text(int p, int v, char *t)   /* a parameter's value as the screen says it */
{
    static const char *const FILLS[5] = {"OFF", "32", "16", "8", "4"};
    if (p == P_TEMPO)
        int_text(ps_bpm_now(), t);
    else if (p == P_ROOT)
        note_text(ps_root(), t);
    else if (p == P_FILLS)
        str_put(t, 12, FILLS[clamp(v, 0, 4)]);
    else if (p == P_ECHO_TIME)
        str_put(t, 12, ps_echo_time_name(v));
    else if (p == P_LB_MODE)
        str_put(t, 12, ps_lb_mode_name(v));
    else if (p == P_WOOD_PATTERN)
        str_put(t, 12, ps_wood_name(v));
    else if (p == P_WOOD_LEVEL && !v)
        str_put(t, 12, "WORLD");
    else if (p == P_LB_OCT)
        str_put(t, 12, v > 0 ? "+1 OCT" : v < 0 ? "-1 OCT" : "+0 OCT");
    else if (p >= P_BREAKS && p <= P_GAP && ps_phase_name(p, v))
        str_put(t, 12, ps_phase_name(p, v));
    else if ((p == P_KICK_TUNE || p == P_EV_PITCH || p == P_WOOD_TUNE) && v > 0) {
        t[0] = '+';
        int_text(v, t + 1);
    } else
        int_text(v, t);
}

static int32_t tempo_lo(void)            /* TEMPO's lowest for the world now: where it meets the floor (no turns that do
                                          * nothing in a slow world; the ring shows only what it reaches) */
{
    const ps_param_t *pi = ps_param(P_TEMPO);
    return clamp((int32_t)PS_BPM_MIN - ps_world_bpm(ps_world_now()), pi->lo, pi->hi);
}

static int build_has(int k, int j)     /* BUILD's K1 (k 0: kinds), K2 (endings): the mode chosen has j */
{
    return k == 0 ? ps_build_ok(j, mode_chill()) : ps_end_ok(j, mode_chill());
}
static void knob_value(int page, int k, char *t, int32_t *pos, int32_t *span)   /* text, and where in its range */
{
    if (page == PG_GLOBAL) {
        static const char *const LIGHTS[3] = {"OFF", "LOW", "HIGH"};
        *t = 0;
        *pos = 0;
        *span = 0;
        if (k == 0) {
            str_put(t, 12, LIGHTS[set.lights]);
            *pos = set.lights;
            *span = 2;
        } else if (k == 1) {
            str_put(t, 12, theme_name(set.theme));
            *pos = set.theme;
            *span = NTHEME - 1;
        } else if (k == 2) {             /* the audio's load, of its budget (the device's), and the render's longest
                                          * block in the last 3 seconds (read only) */
            uint32_t c = plat_cpu_pct(), pk = cpu_peak_shown;
            uint32_t k = 0;
            int_text((int32_t)c, t);
            while (t[k])
                k++;
            t[k++] = '/';
            int_text((int32_t)pk, t + k);
            while (t[k])
                k++;
            str_put(t + k, 4, ps_shedding() ? "%!" : "%");   /* (!: lighter, the render was near its time) */
            *pos = (int32_t)(c > 100u ? 100u : c);
            *span = 100;
        } else {                         /* MODE: PSY, CHILL */
            str_put(t, 12, mode_chill() ? "CHILL" : "PSY");
            *pos = mode_chill();
            *span = 1;
        }
        return;
    }
    if (page == PG_BUILD && k == 3) {    /* an intro's voice: AUTO, or a clip of the bank by its name (none: NO VOICES) */
        int n = vox_n(), v = ps_voice_pick_now();
        str_put(t, 12, !n ? "NO VOICES" : v ? vox_name(v - 1) : "AUTO");
        *pos = v;
        *span = n > 0 ? n : 1;
        return;
    }
    if (page == PG_BUILD && k < 2) {     /* the builds' type, their ending (AUTO, or one held) */
        str_put(t, 12, k == 0 ? ps_build_name(ps_build_kind_now()) : ps_end_name(ps_build_end_now()));
        {                                /* (the ring: of those the mode has) */
            int j, now = k == 0 ? ps_build_kind_now() : ps_build_end_now(), all = k == 0 ? PS_NBUILD : PS_NEND;
            *pos = *span = 0;
            for (j = 1; j < all; j++)
                if (build_has(k, j)) {
                    ++*span;
                    *pos += j <= now;
                }
        }
        return;
    }
    if (page == PG_AUTO && k == 3) {     /* its hands */
        int_text(set.auto_perf, t);
        *pos = set.auto_perf;
        *span = 100;
        return;
    }
    if (page == PG_AUTO && k < 3) {      /* AUTO PLAY: on, how long, which set (on: the one that plays) */
        static const char *const LEN[AU_NLEN] = {"30", "60", "90", "ENDLESS"};
        int n = au.on ? au.nset : set.auto_set, l = au.on ? au.len : set.auto_len;
        if (k == 0)
            str_put(t, 12, au.on ? "ON" : "OFF");
        else if (k == 1)
            str_put(t, 12, LEN[l]);
        else if (n)
            int_text(n, t);
        else
            str_put(t, 12, "RANDOM");
        *pos = k == 0 ? au.on : k == 1 ? l : n;
        *span = k == 0 ? 1 : k == 1 ? AU_NLEN - 1 : 99;
        return;
    }
    if (page == PG_MIX && k == 0) {      /* the track */
        str_put(t, 12, TRACK_NAME[mix_track % NTRACK]);
        *pos = mix_track;
        *span = NTRACK - 1;
        return;
    }
    if (page == PG_MIX && k == 3) {      /* its mute */
        int mu = pf.muted >> TRACK_PART[mix_track % NTRACK] & 1u;
        str_put(t, 12, mu ? "ON" : "OFF");
        *pos = mu;
        *span = 1;
        return;
    }
    {
        int p = page_par(page, k);
        const ps_param_t *d;
        if (p < 0) {
            *t = 0;
            *pos = *span = 0;
            return;
        }
        d = ps_param(p);
        par_text(p, ps_get(p), t);       /* (AUTO PLAY's, while it holds it) */
        {
            int32_t lo = p == P_TEMPO ? tempo_lo() : d->lo;
            *pos = ps_get(p) > lo ? ps_get(p) - lo : 0;
            *span = par_hi(p) - lo;
            *pos = *pos > *span ? *span : *pos;
        }
    }
}

#ifdef PLAT_HOST
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint8_t host_knobs_live;          /* "knobs live": the knobs' speed as the device's (else fixed) */
static uint32_t host_hit_mark[10];       /* "hits mark": the kicks', the basses', the percussion's, the voice's and the
                                          * intros' count then */
static uint32_t host_vc_used;            /* "vchoose": its own clips heard, treatments, and what it chose */
static uint8_t host_vc_fx[VOX_MAX + 1];
static int host_vc_clip = -1, host_vc_tail, host_vc_fx_same;
static uint8_t *host_vox_file;           /* "voices load": the bank file, as USB would bring it */
static uint32_t host_vox_len;
static int host_vox_rc;                  /* (what vox_store answered: vox_rc) */
static int host_vox_fetch(uint32_t off, uint8_t *dst, uint32_t n)   /* (vox_store's: from the file) */
{
    if (!host_vox_file || off + n > host_vox_len)
        return -1;
    memcpy(dst, host_vox_file + off, n);
    return 0;
}
int app_host_cmd(const char *cmd, const char *a, const char *b, const char *c, const char *d)
{
    (void)b, (void)c, (void)d;
    if (!strcmp(cmd, "autolog")) {       /* AUTO PLAY, a line a bar (a probe's) */
        host_auto_log = !strcmp(a, "on");
        return 1;
    }
    if (!strcmp(cmd, "jitter")) {        /* the frames' ms odd and even by turns (an age is never a wrapped one) */
        host_jitter = !strcmp(a, "on");
        host_skew = 0;
        return 1;
    }
    if (!strcmp(cmd, "oldset")) {        /* the settings saved as an older version's (E, D, C, B, A, 9, 8, 7): a reboot
                                          * takes them */
        settings_t o = set;
        int v7 = !strcmp(a, "7"), vB = !strcmp(a, "B"), vC = !strcmp(a, "C"), vD = !strcmp(a, "D"),
            vE = !strcmp(a, "E"), k;
        uint32_t end = (uint32_t)((char *)&o.par[vE ? P_NPARAMS_E : vD ? P_NPARAMS_D : vC ? P_NPARAMS_C
                                  : vB ? P_NPARAMS_B : P_NPARAMS_A - v7] - (char *)&o);
        for (k = 0; k < 3; k++)              /* (AUTO's, after the parameters it had) */
            ((uint8_t *)&o)[end + (uint32_t)k] = (&o.auto_len)[k];
        o.magic = v7 ? SET_MAGIC7 : SET_MAGIC8;
        if (!strcmp(a, "9")) {
            o.magic = SET_MAGIC9;
            end += 2u;
        }
        if (!strcmp(a, "A") || vB || vC || vD || vE) {
            o.magic = vE ? SET_MAGICE : vD ? SET_MAGICD : vC ? SET_MAGICC : vB ? SET_MAGICB : SET_MAGICA;
            end += 3u;
        }
        plat_store_save(OBJ_SETTINGS, &o, (end + 3u) & ~3u);
        return 1;
    }
    if (!strcmp(cmd, "mode_world")) {    /* (a script's: the world a MODE turn into its mode goes to, whatever the boot's) */
        int w = atoi(a) % PS_NWORLD;
        last_world[ps_world_is_chill(w)] = (uint8_t)w;
        return 1;
    }
    if (!strcmp(cmd, "builds") && !strcmp(a, "reset")) {   /* the builds' counts from here (ps_host_build) */
        ps_host_build(0);
        return 1;
    }
    if (!strcmp(cmd, "echopeak") && !strcmp(a, "reset")) {   /* the echo loop's highest from here (echo_peak) */
        ps_host_echo_peak(1);
        return 1;
    }
    if (!strcmp(cmd, "voice")) {          /* an intro's voice: pick N (BUILD's VOICE), play CLIP FX, tail CLIP FX */
        if (!strcmp(a, "pick"))
            ps_voice_pick(atoi(b));
        else if (!strcmp(a, "echo"))
            ps_host_voice_echo(atoi(b));
        else if (!strcmp(a, "play") || !strcmp(a, "tail"))
            ps_voice_play(atoi(b) - 1, a[0] == 't', atoi(c));
        else
            return 0;
        return 1;
    }
    if (!strcmp(cmd, "vchoose")) {        /* vox_choose on its own: vchoose GROUP, or reset (its clips heard none) */
        int k, fx = 0;
        if (!strcmp(a, "reset")) {
            host_vc_used = 0;
            for (k = 0; k <= VOX_MAX; k++)
                host_vc_fx[k] = 0;
            return 1;
        }
        {
            uint8_t before[VOX_MAX + 1];
            for (k = 0; k <= VOX_MAX; k++)
                before[k] = host_vc_fx[k];
            host_vc_clip = vox_choose(atoi(a), &host_vc_used, host_vc_fx, &host_vc_tail, &fx);
            host_vc_fx_same = host_vc_clip >= 0 && before[host_vc_clip] == fx;
        }
        return 1;
    }
    if (!strcmp(cmd, "introlen")) {       /* the next intro's bars, as AUTO PLAY asks them: introlen N */
        ps_intro_len(atoi(a));
        return 1;
    }
    if (!strcmp(cmd, "voicepeak") && !strcmp(a, "reset")) {   /* the voice's highest from here (voice_peak) */
        ps_host_voice(6);
        return 1;
    }
    if (!strcmp(cmd, "cue")) {            /* a section's cue, as the keys give it: cue break|intro|build|drop */
        ps_cue(!strcmp(a, "intro") ? PS_CUE_INTRO : !strcmp(a, "build") ? PS_CUE_BUILD
                                   : !strcmp(a, "drop") ? PS_CUE_DROP : PS_CUE_BREAK);
        return 1;
    }
    if (!strcmp(cmd, "usbcmd") && !strcmp(a, "voices")) {   /* the voice bank's USB command: usbcmd voices LEN CRC
                                          * (the simulator answers no read: the fetch fails) */
        uint8_t f[15] = {0x00, 0x59, VOX_CMD, 8, 0, 0};
        uint32_t len = (uint32_t)strtoul(b, 0, 10), crc = (uint32_t)strtoul(c, 0, 10), k;
        for (k = 0; k < 4u; k++) {
            f[6u + k] = (uint8_t)(len >> 8u * k);
            f[10u + k] = (uint8_t)(crc >> 8u * k);
        }
        app_usb_cmd(f, sizeof f);
        return 1;
    }
    if (!strcmp(cmd, "voices")) {         /* the voice bank: load FILE (as USB would write it), erase, corrupt (a bit
                                          * of its payload cleared), patch CLIP FIELD VALUE (below), say N (its Nth
                                          * name on the screen: said) */
        if (!strcmp(a, "load")) {
            FILE *f = fopen(b, "rb");
            long n = 0;
            free(host_vox_file);
            host_vox_file = 0;
            if (f && !fseek(f, 0, SEEK_END) && (n = ftell(f)) > 0 && !fseek(f, 0, SEEK_SET) &&
                (host_vox_file = malloc((size_t)n)) != 0 && fread(host_vox_file, 1, (size_t)n, f) == (size_t)n) {
                host_vox_len = (uint32_t)n;
                host_vox_rc = vox_store(host_vox_len, vox_crc32(0u, host_vox_file, host_vox_len), host_vox_fetch);
            } else
                host_vox_rc = -1;
            if (f)
                fclose(f);
        } else if (!strcmp(a, "erase")) {
            plat_data_erase(VOX_BASE);
            vox_check();
        } else if (!strcmp(a, "corrupt")) {
            const uint8_t *p = plat_data(VOX_BASE + VOX_HEAD);
            uint32_t i = 100u;
            uint8_t v;
            while (p && !p[i])
                i++;
            v = p ? (uint8_t)(p[i] & (p[i] - 1u)) : 0u;   /* (its lowest bit cleared: as the flash can) */
            plat_data_write(VOX_BASE + VOX_HEAD + i, &v, 1u);
            vox_check();
        } else if (!strcmp(a, "patch")) {   /* patch CLIP off|nsamp|tail|gain VALUE: a field of the loaded file's
                                          * entry changed, its header's CRC made anew, written again as USB would (a
                                          * bank that passes both CRCs, a field of it odd) */
            uint32_t i = (uint32_t)atoi(b) - 1u, v = (uint32_t)strtoul(d, 0, 10), e = 16u + 24u * i, k;
            int at = !strcmp(c, "off") ? 0 : !strcmp(c, "nsamp") ? 4 : !strcmp(c, "tail") ? 12 : !strcmp(c, "gain") ? 11 : -1;
            if (!host_vox_file || host_vox_len < VOX_HEAD || i >= VOX_MAX || at < 0)
                return 0;
            if (at == 11)
                host_vox_file[e + 11u] = (uint8_t)v;
            else
                for (k = 0; k < 4u; k++)
                    host_vox_file[e + (uint32_t)at + k] = (uint8_t)(v >> 8u * k);
            v = vox_crc32(0u, host_vox_file, 1020u);
            for (k = 0; k < 4u; k++)
                host_vox_file[1020u + k] = (uint8_t)(v >> 8u * k);
            host_vox_rc = vox_store(host_vox_len, vox_crc32(0u, host_vox_file, host_vox_len), host_vox_fetch);
        } else if (!strcmp(a, "say"))
            app_say(vox_name(atoi(b) - 1), "");
        else
            return 0;
        return 1;
    }
    if (!strcmp(cmd, "hits") && !strcmp(a, "mark")) {   /* the kicks and the basses counted from here (kicks, basses) */
        host_hit_mark[0] = ps_ui.hits[HIT_KICK];
        host_hit_mark[1] = ps_ui.hits[HIT_BASS];
        host_hit_mark[2] = ps_ui.hits[HIT_PERC];
        host_hit_mark[3] = (uint32_t)ps_host_voice(4);
        host_hit_mark[4] = (uint32_t)ps_intros();
        host_hit_mark[5] = (uint32_t)ps_stat(31);   /* (FUNK's: ghosts, pops, octpops, bass_cut, off_scale) */
        host_hit_mark[6] = (uint32_t)ps_stat(32);
        host_hit_mark[7] = (uint32_t)ps_stat(33);
        host_hit_mark[8] = (uint32_t)ps_stat(36);
        host_hit_mark[9] = (uint32_t)ps_stat(38);
        return 1;
    }
    if (!strcmp(cmd, "wood") && !strcmp(a, "mark")) {   /* the woody percussion's strokes counted from here (wood_*) */
        ps_host_wood(0);
        return 1;
    }
    if (!strcmp(cmd, "kv") && !strcmp(a, "mark")) {   /* the kicks' bars compared from here (kick_kinds, kick_run) */
        ps_host_kv(0);
        return 1;
    }
    if (strcmp(cmd, "knobs"))
        return 0;
    host_knobs_live = !strcmp(a, "live");
    return 1;
}
#endif

/* a detent's step on a wide knob (0..100, FEEDBACK's 0..120): one, faster as it turns faster (two a detent under 80 ms
 * apart, four under 35) */
static int knob_step(uint32_t since, int32_t d, int range)
{
    uint32_t per = (since > 250u ? 250u : since) / (uint32_t)(d < 0 ? -d : d);
    int step = per < 35u ? 4 : per < 80u ? 2 : 1;
#ifdef PLAT_HOST
    if (!host_knobs_live)                /* (the scripts' default: as they were, two a detent on 0..100; FEEDBACK one) */
        step = range == 100 ? 2 : 1;
    else if (plat_host_exact)            /* (live, a script's spin: one a detent) */
        step = 1;
#endif
    (void)range;
    return step;
}

/* MODE turned: the mode's world (the last played in it), the bass's shape AUTO. While it plays: from the next bar the
 * tempo glides to that world's over two bars while the old world goes on (psy.c mtg), then the new world begins; resting:
 * at once. TEMPO back to 0 as the glide begins (turned during it: kept), AUTO PLAY, if it played, on again in the mode,
 * planned anew, as the glide ends. Till the glide the music goes on as it was (a set's: its tempo, its knobs, kept) */
static uint8_t mode_pend, mode_au;       /* (a turn waiting: 1 for its glide, 2 for its world; AUTO PLAY to go on) */
static void dark_fit(void)
{
    int to = mode_chill();
    if (to == dark_mode)
        return;
    dark_of[dark_mode] = set.par[P_DARK];
    dark_mode = (uint8_t)to;
    kg.mv[P_DARK] = 0;                   /* (SAVE's glide: it was the other's) */
    set.par[P_DARK] = dark_of[to];
    ps_set(P_DARK, set.par[P_DARK]);
}
static void mode_set(int chill)
{
    int w;
    if (chill == mode_chill())
        return;
    if (ps_world_is_chill(ps_world_now()) == mode_chill())
        last_world[mode_chill()] = (uint8_t)ps_world_now();   /* (a set's world too: before it stops) */
    if (au.on) {
        au_stop(1);
        mode_au = 1;
    }
    set.flags = (uint8_t)(chill ? set.flags | SET_CHILL : set.flags & ~SET_CHILL);
    theme_apply();                       /* (the scheme at once: CHILL's light) */
    if (pf.fx_held) {                    /* the effects held let go (a key held meant the other mode's) */
        int id;
        for (id = 0; id < 16; id++)
            if (pf.fx_held >> id & 1u)
                ps_fx(id, 0);
        pf.fx_held = 0;
    }
    ps_chill(chill);                     /* (its effects and its echo: with its world, psy.c) */
    w = last_world[chill != 0];
    set.world = (uint8_t)w;
    ps_bass_shape(PS_SHAPE_AUTO);
    if (!chill && ui.page == PG_WOOD)    /* (CHILL's page) */
        page_go(PG_PERC);
    ps_world(w);
    mode_pend = 1;
    ui.world_until = plat_ms() + 400u;   /* (as PRESETS does; playing, the name blinks) */
}
static void mode_frame(void)             /* each frame: a MODE turned, its glide begun, then over (resting: at once) */
{
    int there, glide;
    if (!mode_pend)
        return;
    glide = ps_tempo_glide();            /* (before the world: the render ends it as its world begins) */
    there = !ps_playing() || ps_world_is_chill(ps_world_playing()) == mode_chill();
    if (!there && !glide)                /* (before its bar: as it was) */
        return;
    if (mode_pend == 1) {
        mode_pend = 2;
        kg.mv[P_TEMPO] = 0;              /* (SAVE's glide: TEMPO the new world's at once) */
        set.par[P_TEMPO] = 0;
        ps_set(P_TEMPO, 0);
    }
    if (!there || glide)
        return;
    mode_pend = 0;
    dark_fit();                          /* (before AUTO PLAY takes the knobs up again) */
    par_fit();                           /* (the mode's ranges: only now, the old world's echo time kept till then) */
    if (mode_au) {
        mode_au = 0;
        au_start();
    }
}

static int save_lit_now(void)            /* SAVE's light: on GLOBAL, unsaved; elsewhere a break (an intro too) cued or on,
                                          * resting an intro armed */
{
    return ui.page == PG_GLOBAL ? set_dirty
         : !ps_playing() ? intro_armed
         : ps_ui.section == SEC_BREAK || ps_ui.cued == PS_CUE_BREAK || ps_ui.cued == PS_CUE_INTRO;
}

/* a knob's value said in the header (pending: marked there too) */
static void say_knob(int page, int k, const char *t)
{
    app_say(knob_name(page, k), t);
    ui.msg_pend = MSG_KNOB;
    ui.msg_page = (uint8_t)page;
    ui.msg_k = (uint8_t)k;
}

static void knob_turn(int k, int32_t d)
{
    int page = ui.page;
    char t[16];
    int32_t pos, span;
    uint32_t since = plat_ms() - ui.turned_at[k];   /* (since its last detent: how fast it turns) */
    if (page == PG_GLOBAL && k == 2)     /* (CPU: read only, not lit by a turn) */
        return;
    ui.turned_at[k] = plat_ms();
    ui.redraw = 1;
    if (page == PG_GLOBAL) {
        if (k == 0)
            set.lights = (uint8_t)clamp(set.lights + d, 0, 2);
        else if (k == 1) {
            set.theme = (uint8_t)clamp(set.theme + d, 0, NTHEME - 1);
            theme_apply();
        } else
            mode_set(d > 0);
    } else if (page == PG_BUILD && k == 3) {   /* VOICE: AUTO at the left, then the bank's clips (not kept; no bank: it
                                          * stays, saying so) */
        int32_t c = clamp(ps_voice_pick_now() + d, 0, vox_n());
        if (vox_n() && c == ps_voice_pick_now())
            return;
        ps_voice_pick((int)c);
        knob_value(page, k, t, &pos, &span);
        say_knob(page, k, t);
        return;
    } else if (page == PG_BUILD && k < 2) {   /* the builds' type (K1), their ending (K2): AUTO at the left */
        int now = k == 0 ? ps_build_kind_now() : ps_build_end_now(), all = k == 0 ? PS_NBUILD : PS_NEND;
        int c = now, j = now, step = d > 0 ? 1 : -1, left = d > 0 ? (int)d : -(int)d;
        while (left && (j += step) >= 0 && j < all)   /* a step: the next the mode has */
            if (build_has(k, j))
                c = j, left--;
        if (c == now)
            return;
        if (k == 0)
            ps_build_kind(c);
        else
            ps_build_end(c);
        knob_value(page, k, t, &pos, &span);
        say_knob(page, k, t);
        return;
    } else if (page == PG_AUTO) {        /* AUTO PLAY: on, off; its minutes and its seed, while off */
        if (k == 0) {
            if ((d > 0) == au.on)
                return;
            if (d > 0)
                au_start();
            else
                au_stop(ps_playing());       /* (resting: all the hand's again) */
            app_say("AUTO PLAY", !au.on ? "OFF" : ps_playing() ? "ON" : "PLAY: BEGIN");
            return;
        }
        if (au.on && k < 3) {
            app_say("AUTO PLAY", "IS ON");
            return;
        }
        if (k == 3) {
            set.auto_perf = (uint8_t)clamp(set.auto_perf + knob_step(since, d, 100) * d, 0, 100);
            if (!set.auto_perf)
                hd_clear(255u);
        } else if (k == 1)
            set.auto_len = (uint8_t)clamp(set.auto_len + d, 0, AU_NLEN - 1);
        else
            set.auto_set = (uint8_t)clamp(set.auto_set + d, 0, 99);
    } else if (page == PG_MIX && k == 0) {   /* the track */
        int32_t tr = clamp(mix_track + d, 0, NTRACK - 1);
        if (tr == mix_track)
            return;
        mix_track = (uint8_t)tr;
        knob_value(page, k, t, &pos, &span);
        app_say("TRACK", t);
        return;
    } else if (page == PG_MIX && k == 3) {   /* its mute: right on, left off (the same as ECHO's black keys) */
        int tr = mix_track % NTRACK, pt = TRACK_PART[tr], mu = pf.muted >> pt & 1u;
        if ((d > 0) == mu)
            return;
        hd_hand_part(pt);
        ps_mute(pt);
        pf.muted ^= (uint8_t)(1u << pt);
        app_say(TRACK_NAME[tr], mu ? "BACK" : "MUTED");
        return;
    } else {
        int p = page_par(page, k);
        const ps_param_t *pi = ps_param(p < 0 ? 0 : p);
        int step = 1;                    /* one a detent; the wide ones (0..100, FEEDBACK's 0..120) faster as they turn
                                          * faster: two a detent under 80 ms apart, four under 35 */
        int32_t v;
        if (pi->hi - pi->lo >= 50)
            step = knob_step(since, d, pi->hi - pi->lo);
        if (p < 0)
            return;
        if (au_owns(p)) {                /* AUTO PLAY's: the hand's a while, the settings as they were */
            if (!au_turn(p, step * d))
                return;
            knob_value(page, k, t, &pos, &span);
            say_knob(page, k, t);
            return;
        }
        {
            int32_t lo = pi->lo, cur = set.par[p];
            if (p == P_TEMPO) {          /* (from the floor, never under it: tempo_lo) */
                lo = tempo_lo();
                cur = cur < lo ? lo : cur;
            }
            v = clamp(cur + step * d, lo, par_hi(p));
        }
        kg.mv[p] = 0;                    /* (SAVE's glide: this one the hand's now) */
        if (v == set.par[p])
            return;
        set.par[p] = (int16_t)v;
        ps_set(p, (int)v);
        if (p == P_ATMOS_LEVEL)
            hd_hand_part(PART_ATMOS);    /* (its fader the hand's) */
    }
    set_dirty = 1;
    knob_value(page, k, t, &pos, &span);
    if (page == PG_MIX) {                /* "KICK  LEVEL 64" */
        char v[24];
        uint32_t n = str_put(v, sizeof v, knob_name(page, k));
        n += str_put(v + n, sizeof v - n, " ");
        str_put(v + n, sizeof v - n, t);
        app_say(TRACK_NAME[mix_track % NTRACK], v);
    } else
        say_knob(page, k, t);
    if (page == PG_GLOBAL && k == 3)
        ui.msg_pend = MSG_MODE;
}

static void world_step(int32_t d)
{
    int n = mode_chill() ? PS_NROUTE : PS_NWORLD_PSY;
    int order[PS_NWORLD], at = 0, i, j, w;
    for (i = 0; i < n; i++) {            /* CHILL's in the route's order; PSY's slowest to fastest (the same tempo: as the
                                          * table has them) */
        if (mode_chill()) {
            order[i] = ps_route_world(i);
            continue;
        }
        for (j = i; j > 0 && ps_world_bpm(order[j - 1]) > ps_world_bpm(i); j--)
            order[j] = order[j - 1];
        order[j] = i;
    }
    for (i = 0; i < n; i++)              /* (a world of the other mode: from the mode's first) */
        if (order[i] == ps_world_now())
            at = i;
    w = order[(at + d % n + n) % n];     /* (round the mode's worlds only) */
    if (!au.on) {                        /* (AUTO PLAY: this chapter's, the settings as they were) */
        set.world = (uint8_t)w;
        set_dirty = 1;
    }
    ps_world(w);
    ui.msg_until = 0;                    /* no message: the header's own name and BPM say it (pending: marked) */
    ui.world_until = plat_ms() + 400u;
    ui.redraw = 1;
    if (ann_on()) {
        char line[50];
        uint32_t k = str_put(line, sizeof line, "WORLD ");
        str_put(line + k, sizeof line - k, ps_world_name(ps_world_now()));
        ann_say(line, 0, ANN_NOW);
    }
}

static void save(void)
{
    int16_t now[P_NPARAMS];
    int p, rc;
    memcpy(now, set.par, sizeof now);
    for (p = 0; p < P_NPARAMS; p++)      /* (SAVE's glide going on: where they go, kept) */
        if (kg.on && kg.mv[p])
            set.par[p] = ps_param(p)->def;
    rc = plat_store_save(OBJ_SETTINGS, &set, sizeof set);
    memcpy(set.par, now, sizeof now);
    if (rc == 0) {
        set_dirty = 0;
        app_say("SAVED", "");
    } else {
        app_say("SAVE", "FAILED");
    }
}

static void knobs_default(void)          /* every page's knobs where they began (not kept: SAVE lit); playing, gliding
                                          * there (knobs_glide). Resting, AUTO PLAY off too; playing, it goes on */
{
    int p, play = ps_playing();
    uint32_t bar = PS_TPB * 4u;
    if (au.on && !play)                  /* (resting: the set would keep its tempo, the worlds not bring their own) */
        au_stop(0);
    ps_voice_stop();                     /* (an intro's voice: gone) */
    kg.on = 0;
    kg.t0 = ps_ui.tick;
    kg.t1 = (kg.t0 / bar + 2u) * bar;    /* (the bar after next's first tick) */
    for (p = 0; p < P_NPARAMS; p++) {
        const ps_param_t *d = ps_param(p);
        kg.mv[p] = 0;
        if (play && set.par[p] != d->def && !au_owns(p)) {
            kg.mv[p] = d->hi - d->lo >= 50 ? KG_WIDE : KG_STEP;
            kg.from[p] = set.par[p];
            if (kg.mv[p] == KG_STEP)
                ps_set_at_bar(p, d->def, kg.t1 / bar);
            kg.on = 1;
            continue;
        }
        set.par[p] = d->def;
        ps_set(p, set.par[p]);
    }
    set.auto_len = 1;
    set.auto_set = 0;
    set.auto_perf = 50;
    dark_of[0] = dark_of[1] = 50;        /* (the other mode's third knob too) */
    if (au.on)                           /* (playing: AUTO PLAY's as the set has them) */
        au_push();
    set_dirty = 1;
    app_say("DEFAULTS", "SAVE: KEEP IT");
}

static void knobs_glide(void)            /* each frame: SAVE's glide going on, its knobs where its ticks have it */
{
    uint32_t t = ps_ui.tick;
    int p, end;
    if (!kg.on)
        return;
    end = !ps_playing() || t < kg.t0 || t >= kg.t1;   /* (stopped, or from the top again: there at once) */
    for (p = 0; p < P_NPARAMS; p++) {
        int v, def = ps_param(p)->def;
        if (!kg.mv[p])
            continue;
        if (au_owns(p)) {                /* AUTO PLAY's now: its, where it goes kept for after (au_stop) */
            kg.mv[p] = 0;
            set.par[p] = (int16_t)def;
            ps_set(p, ps_get(p));        /* (one waiting for the bar: given up) */
            continue;
        }
        if (end)
            v = def;
        else if (kg.mv[p] == KG_STEP)
            continue;
        else
            v = kg.from[p] + (def - kg.from[p]) * (int)(t - kg.t0) / (int)(kg.t1 - kg.t0);
        if (v != set.par[p] || end) {
            set.par[p] = (int16_t)v;
            ps_set(p, v);
        }
    }
    if (end)
        kg.on = 0;
}

/* ------------------------------------------------------------ performance --- */
/* the keys as the performance: key k (0: F3) white (0..15 its place in the grid) or black (0..10) */
static int key_black(int k) { int pc = (k + 5) % 12; return pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10; }
static int key_place(int k)              /* its place among the white keys, or among the black */
{
    int i, n = 0;
    for (i = 0; i < k; i++)
        n += key_black(i) == key_black(k);
    return n;
}
enum { BK_MUTE0 = 0, BK_FILL = 6, BK_HALF, BK_GAP, BK_NOLOW, BK_ALL, NBK };
static const char *const PART_NAME[NPART] = {"KICK", "BASS", "PERC", "LINE", "EVENTS", "ATMOS"};
/* the mute keys' parts, in the sounds' pages' order (the events, the atmos, then the line) */
static const int8_t BK_PART[BK_FILL] = {PART_KICK, PART_BASS, PART_PERC, PART_EVENTS, PART_ATMOS, PART_LINE};
static const char *const FX_ROW[4] = {"REPEAT", "FILTER", "SPACE", "MOTION"};


static int grid_mode(void);

static int fx_at(int place)              /* the effect on the grid's place (white key): CHILL has 3/16 on the second and
                                          * 3/32 on the fourth, the two swapped (AUTO PLAY goes by the effects) */
{
    return mode_chill() && (place == 1 || place == 3) ? 4 - place : place;
}

static void key_down(int k, int vel)
{
    if (!grid_mode()) {
        pf.role[k] = ROLE_EVENT;
        hd_hand_key();
        ps_key(k, 1, vel);
        return;
    }
    if (!key_black(k)) {
        int id = fx_at(key_place(k));
        pf.role[k] = ROLE_FX;
        pf.fx_held |= (uint16_t)(1u << id);
        hd_hand_fx();
        ps_fx(id, 1);
        app_say(FX_ROW[id / 4], ps_fx_name(id));
        return;
    }
    pf.role[k] = ROLE_BLACK;
    {
        int b = key_place(k), p;
        if (b < BK_FILL) {
            p = BK_PART[b];
            int out = (ps_stat(10) >> p & 1) && !(pf.muted >> p & 1u);   /* (out by AUTO PLAY: back, not muted) */
            hd_hand_part(p);
            if (out) {
                app_say(PART_NAME[p], "BACK");
                return;
            }
            ps_mute(p);
            pf.muted ^= (uint8_t)(1u << p);
            app_say(PART_NAME[p], pf.muted >> p & 1u ? "MUTED" : "BACK");
        } else if (b == BK_FILL) {
            hd_hand_fx();
            ps_fill();
            app_say("FILL", "NEXT BEAT");
        } else if (b == BK_HALF) {       /* half time while held */
            hd_hand_fx();
            ps_half(1);
            app_say("HALF", "TIME");
        } else if (b == BK_GAP) {        /* the bar's last beat silent */
            hd_hand_fx();
            ps_gap();
            app_say("GAP", "LAST BEAT");
        } else if (b == BK_NOLOW) {      /* the kick and the bass out together: a break while held */
            hd_hand_fx();
            ps_out(PART_KICK, 1);
            ps_out(PART_BASS, 1);
            app_say("KICK+BASS", "OUT");
        } else if (b == BK_ALL) {
            for (p = 0; p < NPART; p++) {
                if ((pf.muted | (unsigned)ps_stat(10)) >> p & 1u || (p == PART_ATMOS && ps_stat(14) < 100))
                    hd_hand_part(p);
                if (pf.muted >> p & 1u)
                    ps_mute(p);
            }
            pf.muted = 0;
            app_say("ALL", "BACK");
        }
    }
}

static void key_up(int k)
{
    if (pf.role[k] == ROLE_EVENT)
        ps_key(k, 0, 0);
    else if (pf.role[k] == ROLE_FX) {
        int id = fx_at(key_place(k));
        pf.fx_held &= (uint16_t)~(1u << id);
        ps_fx(id, 0);
    } else {
        int b = key_place(k);
        if (b == BK_HALF)
            ps_half(0);
        if (b == BK_NOLOW) {
            ps_out(PART_KICK, 0);
            ps_out(PART_BASS, 0);
        }
    }
}

/* ------------------------------------------------------------------- midi --- */
/* MIDI in (always), from USB and the TRS jack: a note throws an event as its key
 * would (folded by octaves into the keys' F3..G5); start, continue and stop play and rest (start from the top); a
 * clock's tempo is followed (its beats' length, smoothed) until the clock stops for half a second */
static struct {
    uint32_t down;                       /* the keys a note holds */
    uint32_t last_t24, beat_t24;         /* the last clock's time; a beat's length (t24 ticks, smoothed) */
    uint32_t last_ms;
    uint8_t clocks;
} md;

/* PLAY or MIDI's start (start 1), or MIDI's continue (0): playing, in an intro when one is armed, or on the first start
 * after power-on with a voice bank on it and AUTO PLAY off (its sets bring their own, auto.h). The engine's ask only
 * ever set here, never taken back: a set's own stands */
#define INTRO_BARS 16
static void play_begin(int start)
{
    if (intro_armed || (start && !played && vox_n() > 0 && !au.on))
        ps_play_intro(INTRO_BARS);
    intro_armed = 0;
    played = 1;
    ui.arm_tap = 0;
    ps_play(1);
}
static void midi_poll(void)
{
    uint32_t pkt;
    int port;
    int took = 0;
    while (took++ < 48 && plat_midi_in(&pkt, &port)) {   /* (at most 48 a pass: the rest wait, the queue keeps room) */
        uint32_t st = pkt >> 8 & 0xFFu, d1 = pkt >> 16 & 0x7Fu, d2 = pkt >> 24 & 0x7Fu;
        if (st == 0xF8u) {               /* a clock: 24 a beat */
#ifdef PLAT_HOST
            uint32_t t = plat_ms() * 1000u * PLAT_TICKS_PER_US;   /* (the host's t24 is its real clock, not the script's) */
#else
            uint32_t t = plat_midi_in_t24();   /* as it landed (fm1.toml midi_stamp) */
#endif
            if (md.clocks && t - md.last_t24 < PLAT_TICKS_PER_US * 100000u) {   /* (a tenth of a second apart: anew) */
                uint32_t beat = (t - md.last_t24) * 24u;
                md.beat_t24 = md.beat_t24 ? (uint32_t)((int32_t)md.beat_t24 + ((int32_t)(beat - md.beat_t24) >> 4)) : beat;
                if (md.clocks >= 24u) {
                    float bpm = 60.0f * 1e6f * (float)PLAT_TICKS_PER_US / (float)md.beat_t24;
                    ps_ext_bpm(bpm < PS_BPM_MIN ? PS_BPM_MIN : bpm > 220.0f ? 220.0f : bpm);   /* (the buffers' range) */
                }
            } else
                md.clocks = 0;
            if (md.clocks < 255u)
                md.clocks++;
            md.last_t24 = t;
            md.last_ms = plat_ms();
        } else if (st == 0xFAu) {        /* start: from the top */
            boot_hold = 0;
            if (ps_playing())
                ps_restart();
            play_begin(1);
        } else if (st == 0xFBu) {        /* continue */
            boot_hold = 0;
            play_begin(0);
        } else if (st == 0xFCu) {        /* stop */
            boot_hold = 0;
            ps_play(0);
        } else if ((st & 0xE0u) == 0x80u) {   /* a note on or off, any channel */
            int k = (int)d1 - 53;
            while (k < 0)
                k += 12;
            while (k >= (int)NKEYS)
                k -= 12;
            if ((st & 0xF0u) == 0x90u && d2) {
                md.down |= 1u << k;
                hd_hand_key();
                ps_key(k, 1, (int)d2);
            } else if (md.down >> k & 1u) {
                md.down &= ~(1u << k);
                if (!(ui.keys >> k & 1u))
                    ps_key(k, 0, 0);
            }
        }
    }
    if (md.clocks && plat_ms() - md.last_ms > 500u) {   /* the clock stopped: the world's tempo again */
        md.clocks = 0;
        md.beat_t24 = 0;
        ps_ext_bpm(0.0f);
    }
}

/* AUTO PLAY's hands as the keys they would press: its effects and throws the white keys, its half time, fill, gap and
 * the kick and the bass out together the black keys of ECHO's; a part out or back, a tap of its key */
static uint32_t au_keys(void)
{
    uint32_t now = app_ms(), w = (uint32_t)(ps_stat(9) | ps_stat(13)), m = 0, b = 0, k;
    int doing = ps_stat(11), out = ps_stat(10), low = 1 << PART_KICK | 1 << PART_BASS, i;
    for (i = 0; i < PART_ATMOS; i++)     /* (the atmos: a fader's ride, no tap) */
        if ((out ^ ui.au_out) >> i & 1 && !(low >> i & 1 && ((out & low) == low || (ui.au_out & low) == low))) {
            ui.au_tap[i] = now;
            ui.au_tapped |= 1u << i;
        }
    ui.au_out = (uint8_t)out;
    for (i = 0; i < BK_FILL; i++)
        if (ui.au_tapped >> BK_PART[i] & 1u) {
            if ((int32_t)(now - ui.au_tap[BK_PART[i]]) < 150)
                b |= 1u << i;
            else
                ui.au_tapped &= ~(1u << BK_PART[i]);
        }
    b |= (doing & 1 ? 1u << BK_HALF : 0u) | (doing & 2 ? 1u << BK_FILL : 0u) | (doing & 4 ? 1u << BK_GAP : 0u) |
         ((out & low) == low ? 1u << BK_NOLOW : 0u);
    for (k = 0; k < NKEYS; k++)
        if ((key_black((int)k) ? b : w) >> key_place((int)k) & 1u)
            m |= 1u << k;
    return m;
}
/* its effects on the screen: the grid in the lanes' place, the page and its knobs as they are. On when one is at it (and
 * the hand has not been for three seconds, and not the ECHO page), after three seconds off at the least (the first time at
 * once); then three seconds on at the least, and till two seconds after the last effect. Off at once when the hand
 * touches, AUTO PLAY is off, or the page is ECHO's. (The ages as signed: a stamp a millisecond ahead is no wrapped one.) */
static void au_see(void)
{
    uint32_t now = app_ms();
    int on = ps_stat(9) || ps_stat(11) || (ps_stat(10) & (1 << PART_KICK | 1 << PART_BASS));
    int touched = (int32_t)(now - ui.touched_at) < 3000, since = (int32_t)(now - ui.au_since);
    uint8_t show = ui.au_show;
    if (au.on && on)
        ui.au_at = now;
    if (show) {
        if (!au.on || touched || grid_mode() || (since >= 3000 && (int32_t)(now - ui.au_at) >= 2000))
            show = 0;
    } else if (au.on && on && !touched && !grid_mode() && (!ui.au_gone || since >= 3000)) {
        show = 1;
    }
    if (show != ui.au_show) {
        ui.au_show = show;
        ui.au_since = now;
        ui.au_flips++;
        if (!show)
            ui.au_gone = 1;
        ui.redraw = 1;
    }
}

/* ------------------------------------------------------------------ input --- */
static void input(void)
{
    uint32_t keys, btn = plat_buttons(), k, down, up;
    int32_t e;
    touch_poll();                            /* the sensed keys' presses, velocities and pressure */
    midi_poll();
    keys = touch_keys();
    down = btn & ~ui.btn;
    up = ui.btn & ~btn;
    for (k = 0; k < NKEYS; k++) {            /* the keys throw events, or play the performance (key 0 is F3) */
        uint32_t bit = 1u << k;
        if ((keys & bit) && !(ui.keys & bit))
            key_down((int)k, touch_vel(k));
        else if (!(keys & bit) && (ui.keys & bit))
            key_up((int)k);
        else if ((keys & bit) && pf.role[k] == ROLE_EVENT)
            ps_key((int)k, 2, touch_pressure(k));
    }
    if ((down & 1u << B_PLAY) && boot_hold) {   /* the logo still up: PLAY begins it now */
        boot_hold = 0;
        play_begin(1);
        app_say("PLAYING", "");
    } else if (down & 1u << B_PLAY) {
        int on = !ps_playing();          /* (it changes as the next block starts) */
        if (on)
            play_begin(1);
        else
            ps_play(0);
        app_say(on ? "PLAYING" : "RESTING", "");
    }
    if ((down & 1u << B_SAVE) && ui.page == PG_GLOBAL) {   /* GLOBAL: tapped, saved; held, the defaults */
        ui.save_at = plat_ms();
        ui.save_wait = 1;
    } else if ((down & 1u << B_SAVE) && ps_playing()) {   /* SAVE elsewhere: down, a break; again within 400 ms, the
                                          * intro (the break cued becomes it, or the one begun, in its first bar) */
        int sec = ps_section();
        if (ui.brk_armed && plat_ms() - ui.brk_at < 400u) {
            ui.brk_armed = 0;
            ps_cue(PS_CUE_INTRO);
            app_say("INTRO", sec == SEC_MAIN ? "NEXT BAR" : "NOW");
        } else if (sec == SEC_MAIN) {
            ps_cue(PS_CUE_BREAK);
            ui.brk_at = plat_ms();
            ui.brk_armed = 1;
            app_say("BREAK", "NEXT BAR");
        } else {
            ui.brk_armed = 0;
            app_say(sec == SEC_BREAK ? "IN A BREAK" : "BUILDING", "ARP: UP");
        }
    } else if (down & 1u << B_SAVE) {        /* resting: twice within 400 ms, the intro armed for the next PLAY; twice
                                              * again, not */
        if (ui.arm_tap && plat_ms() - ui.arm_at < 400u) {
            ui.arm_tap = 0;
            intro_armed ^= 1u;
            app_say(intro_armed ? "INTRO ON PLAY" : "INTRO OFF", "");
        } else {
            ui.arm_tap = 1;
            ui.arm_at = plat_ms();
        }
    }
    if (ui.save_wait && (btn & 1u << B_SAVE) && plat_ms() - ui.save_at >= 1500u) {
        ui.save_wait = 0;
        knobs_default();
    } else if (ui.save_wait && !(btn & 1u << B_SAVE)) {
        ui.save_wait = 0;
        if (ui.page == PG_GLOBAL)
            save();
    }
    if (down & 1u << B_ARP) {                /* ARP: up, a build and the drop */
        ui.arp_at = plat_ms();
        ui.arp_held = 0;
    }
    if (ps_playing()) {
        if ((btn & 1u << B_ARP) && !ui.arp_held && plat_ms() - ui.arp_at >= 500u) {
            ui.arp_held = 1;
            ps_cue(PS_CUE_DROP);
            app_say("DROP", "NEXT BAR");
        } else if ((up & 1u << B_ARP) && !ui.arp_held) {
            int build = ps_section() != SEC_BUILD;
            ps_cue(build ? PS_CUE_BUILD : PS_CUE_DROP);
            app_say(build ? "BUILD" : "DROP", "NEXT BAR");
        }
    }
    if (down & 1u << B_REC) {                /* the keys' loop: tapped, two bars from the next bar; held, gone */
        ui.rec_at = plat_ms();
        ui.rec_held = 0;
    }
    if ((btn & 1u << B_REC) && !ui.rec_held && plat_ms() - ui.rec_at >= 500u) {
        ui.rec_held = 1;
        ps_rec(0);
        app_say("REC", "CLEARED");
    } else if ((up & 1u << B_REC) && !ui.rec_held) {
        int st = ps_rec_state(), of, b = ps_rec_bar(&of);
        char t[8] = "1 BAR";
        hd_hand_key();
        ps_rec(1);
        if (st == 2 && b > 1) {              /* taking: it ends with this bar, a loop of its bars */
            t[0] = (char)('0' + (b < of ? b : of));
            memcpy(t + 1, " BARS", 6);
        }
        app_say("REC", st == 2 ? t : st == 1 ? "OFF" : "NEXT BAR");
    }
    if ((down & 1u << B_LFO) && ui.page >= PG_LINE && ui.page <= PG_LINE_BS) {   /* LFO on LINE: tap or hold */
        ui.lfo_at = plat_ms();
        ui.lfo_wait = 1;
        down &= ~(1u << B_LFO);
    }
    if (ui.lfo_wait && (btn & 1u << B_LFO) && plat_ms() - ui.lfo_at >= 500u) {   /* held: the phrase anew */
        ui.lfo_wait = 0;
        ps_line_new();
        app_say("NEW PHRASE", "NEXT BAR");
    } else if (ui.lfo_wait && (up & 1u << B_LFO)) {   /* tapped: the next page */
        ui.lfo_wait = 0;
        page_button(B_LFO);
    }
    for (k = 0; k < NB; k++)                 /* the pages' buttons */
        if (down >> k & 1u)
            page_button((int)k);
    if ((e = plat_enc(EN_SELECT)) != 0) {
        page_go(page_at(clamp(page_pos(ui.page) + (int)e, 0, page_count() - 1)));
        ui.touched_at = app_ms();
    }
    if ((e = plat_enc(EN_PRESET)) != 0) {
        world_step(e);
        ui.touched_at = app_ms();
    }
    if ((e = plat_enc(EN_ALGO)) != 0)
        ui.touched_at = app_ms();
    if (e != 0 && ui.page == PG_GROOVE) {   /* GROOVE: the bass's shape */
        int n = mode_chill() ? PS_NSHAPE : PS_NSHAPE_PSY, c = (ps_bass_shape_now() + (int)e % n + n) % n;
        ps_bass_shape(c);
        app_say("BASS", ps_bass_shape_name(c));
        ui.msg_pend = MSG_SHAPE;
    } else if (e != 0 && ui.page == PG_ECHO) {     /* ECHO: the echo's kind */
        int c = (ps_echo_kind_now() + (int)e % PS_NECHO + PS_NECHO) % PS_NECHO;
        ps_echo_kind(c);
        app_say("ECHO", ps_echo_kind_name(c));
    } else if (e != 0 && ui.page == PG_LINE_SEQ) { /* LINE SEQ: the line's style (its type: on LINE) */
        int n = PS_NLSTYLE, c = (ps_line_style_now() + (int)e % n + n) % n;
        ps_line_style(c);
        app_say("STYLE", ps_line_style_name(c));
    } else if (e != 0 && (ui.page == PG_LINE_B || ui.page == PG_LINE_BS)) {   /* LINE 2, its SOUND: B's type */
        int n = ps_line_b_ntypes(), c = (ps_line_b_type_now() + (int)e % n + n) % n;
        ps_line_b_type(c);
        app_say("LINE 2", ps_line_b_type_name(c));
    } else if (e != 0 && algo_part() >= 0) {      /* a part's page: its type */
        int part = algo_part(), n = ps_ntypes(part);
        if (n > 1) {
            int c = (ps_type_now(part) + (int)e % n + n) % n;
            ps_type(part, c);
            app_say(PART_NAME[part], ps_type_name(part, c));
        } else
            app_say(PART_NAME[part], "ONE TYPE");
    } else if (e != 0 && ui.page == PG_MAIN) {     /* MAIN: the kit (forward: another; back: the one before) */
        ps_kit((int)e);
        app_say(e > 0 ? "KIT" : ps_ui.kit_depth ? "KIT BACK" : "KIT", e > 0 || ps_ui.kit_depth ? "NEXT BAR" : "NONE BEFORE");
        ui.msg_pend = MSG_KIT;
    } else if (e != 0)                             /* GLOBAL: none */
        app_say("NO ALGO", "");
    if (down & (1u << B_OCTDN | 1u << B_OCTUP)) {
        char t[4];
        ui.oct = (int8_t)clamp(ui.oct + (down & 1u << B_OCTUP ? 1 : 0) - (down & 1u << B_OCTDN ? 1 : 0), -1, 2);
        ps_octave(ui.oct);
        t[0] = ui.oct < 0 ? '-' : '+';
        t[1] = (char)('0' + (ui.oct < 0 ? -ui.oct : ui.oct));
        t[2] = 0;
        app_say("OCTAVE", ui.oct ? t : "0");
    }
    for (k = 0; k < 4; k++)
        if ((e = plat_enc((int)(EN_K1 + k))) != 0) {
            knob_turn((int)k, e);
            ui.touched_at = app_ms();
        }
    if (keys | btn | ui.keys | ui.btn)
        ui.touched_at = app_ms();
    if (keys != ui.keys || btn != ui.btn)
        ui.redraw = 1;
    ui.keys = keys;
    ui.btn = btn;
    {   /* lit: the page's button, PLAY playing, SAVE unsaved; dim: the buttons that have a page or a use */
        uint32_t tick = ps_ui.tick, sec = (uint32_t)ps_ui.section;
        int cued = ps_ui.cued, save_lit = save_lit_now(),
            arp_lit = cued == PS_CUE_BUILD || cued == PS_CUE_DROP ? 1
                      : sec == SEC_BUILD ? tick % PS_TPB < PS_TPB / 2u : 0;   /* a build: on the beats */
        uint32_t lit = btn | 1u << PAGE_BTN[ui.page] | (save_lit ? 1u << B_SAVE : 0u) | (arp_lit ? 1u << B_ARP : 0u) |
                       (ps_playing() ? 1u << B_PLAY : 0u) |
                       (ui.oct < 0 ? 1u << B_OCTDN : 0u) | (ps_rec_state() == 1 ? tick % (PS_TPB / 2u) < PS_TPB / 4u   /* REC: armed, on the eighths; */
                        : ps_rec_state() == 2 ? tick % PS_TPB < PS_TPB / 2u            /* taking, on the beats; */
                        : ps_take() != 0) * (1u << B_REC) |                             /* a loop, lit */
                       (ui.oct > 0 ? 1u << B_OCTUP : 0u);
        uint32_t dim = 1u << B_HOME | 1u << B_SEL | 1u << B_ENV | 1u << B_LFO | 1u << B_EDIT | 1u << B_FX | 1u << B_GLO |
                       1u << B_SEQ | 1u << B_REC | 1u << B_SAVE | 1u << B_ARP | 1u << B_PLAY | 1u << B_OCTDN | 1u << B_OCTUP, klit = keys, kdim = 0;
        int glow = set.lights;
        if (grid_mode()) {                   /* the grid: each row's first key glows (the glow's high: it marks the
                                              * rows), a sounding part's key is lit (muted: dark) */
            for (k = 0; k < NKEYS; k++) {
                int pl = key_place((int)k);
                if (!key_black((int)k) && pl % 4 == 0)
                    kdim |= 1u << k;
                if (key_black((int)k) && pl < BK_FILL && !((ps_ui.muted | (unsigned)ps_stat(10)) >> BK_PART[pl] & 1u))
                    klit |= 1u << k;
            }
            if (glow)
                glow = 2;
        }
        klit |= au_keys();                   /* (those AUTO PLAY plays) */
        if (ui.au_show)
            lit |= 1u << B_FX;
        ui.klit = klit;
        plat_lights(lit, klit, dim, kdim, glow);
    }
}

void app_input_only(void) { input(); }

/* ----------------------------------------------------------------- screen --- */
/* The colours: psychedelic on black. Each part its own neon hue; the hues sway together over 32 bars, shade a little
 * from step to step along a bar, sink (less saturated) in a break, turn faster and faster through a build and jump
 * half way round at a drop, coming back over two bars. Hues are 0..1535 (six sextants of 256). */
#define HUE_FULL 1536
enum { HUE_MAGENTA = 1365, HUE_VIOLET = 1173, HUE_BLUE = 981, HUE_CYAN = 789, HUE_ACID = 405, HUE_GOLD = 162 };
static const int16_t LANE_HUE[NLANE] = {HUE_MAGENTA, HUE_VIOLET, HUE_CYAN, HUE_ACID, HUE_GOLD};
static const int16_t PART_HUE[NPART] = {HUE_MAGENTA, HUE_VIOLET, HUE_CYAN, HUE_ACID, HUE_GOLD, HUE_BLUE};

/* THEME: the hues gathered round one (spread < 256: the circle folded, a part's hue still its own place in it), their
 * saturation, and how they move (the sway's depth and its bars, a build's turning, a drop's jump, a pulse on each
 * beat, a break's saturation); the screen's two theme steps (gfx.c PALETTES) with them.
 *   NEON   all the hues, as they were
 *   ACID   yellow to green, quick: swaying fast and wide, a jolt on each beat
 *   INFRA  red to magenta, heavy: slow, a drop's jump twice as far
 *   ICE    cyan to blue, pale and still: slow and shallow, a build hardly turning
 *   MONO   no hue: white and greys */
typedef struct {
    const char *name;
    int16_t center;                      /* the hue they gather round */
    int16_t spread;                      /* 256: as they are; less: folded into center +- 384 * spread / 256 */
    uint8_t sat;                         /* of the saturation, /255 */
    uint16_t sway;                       /* the sway's depth (% of NEON's) */
    uint8_t bars;                        /* its period (bars) */
    uint8_t spin, jump;                  /* a build's turning, a drop's jump (%) */
    uint8_t pulse;                       /* a jolt on each beat (hue, falling through the beat) */
    uint8_t brk;                         /* a break's saturation */
    uint8_t pal;                         /* gfx.c PALETTES */
} theme_t;
static const theme_t THEME[NTHEME] = {
    {"NEON", 0, 256, 255, 100, 32, 100, 100, 0, 130, 1},
    {"ACID", 330, 145, 255, 260, 8, 150, 120, 70, 190, 0},
    {"INFRA", 1490, 100, 255, 120, 16, 100, 200, 0, 110, 3},
    {"ICE", 880, 85, 185, 50, 64, 40, 40, 0, 90, 2},
    {"MONO", 0, 256, 0, 0, 32, 0, 0, 0, 0, 4},
};
static const char *theme_name(int t) { return THEME[clamp(t, 0, NTHEME - 1)].name; }

/* CHILL's scheme: light. A warm white paper, the ink near black; each of gfx.c's palettes its light steps (their order
 * kept: the rules the faintest, the values the darkest; each its dark step's lightness turned over, then darkened till
 * it reads: DIM 3:1 to the paper, GRAY and AMB 4.5:1, HI 7:1), and every colour drawn its own light value where it is
 * drawn (C_BG, C_FG, part_col, part_txt, mark_col, txt_col, lt). PSY's scheme, dark, as it was. (pal[]: gfx.c's) */
static uint8_t light;                    /* the screen light (MODE: CHILL): theme_apply */
#define C_PAPER RGB(248, 244, 232)
#define C_INK RGB(16, 20, 32)            /* 17:1 to the paper */
#define C_BG (light ? C_PAPER : C_BLACK) /* the ground */
#define C_FG (light ? C_INK : C_WHITE)   /* the accent: what is being touched, where we are */
#define LIGHT_NEUTRALS RGB(209, 205, 201), RGB(146, 143, 142), RGB(94, 92, 95)   /* 1.45, 3.0, 6.3 to the paper */
_Static_assert(NPALETTES == 5, "LIGHT_PAL: gfx.c's palettes, a light one each");
static const uint16_t LIGHT_PAL[5][5] = {   /* gfx.c PALETTES' order: GREEN, AMBER, CYAN, RED, MONO */
    {LIGHT_NEUTRALS, RGB(26, 131, 53), RGB(0, 99, 21)},
    {LIGHT_NEUTRALS, RGB(167, 94, 15), RGB(123, 75, 0)},
    {LIGHT_NEUTRALS, RGB(17, 123, 164), RGB(0, 71, 95)},
    {LIGHT_NEUTRALS, RGB(189, 37, 20), RGB(139, 19, 0)},
    {LIGHT_NEUTRALS, RGB(51, 50, 53), RGB(14, 14, 17)},
};
static void theme_apply(void)            /* THEME's steps, in the mode's scheme (a frame later all of it redrawn) */
{
    uint32_t k, p = THEME[set.theme % NTHEME].pal;
    light = (uint8_t)mode_chill();
    if (light)
        for (k = 0; k < 5u; k++)
            pal[k] = LIGHT_PAL[p][k];
    else
        palette_set(p);
}

static void theme_dark(void) { palette_set(THEME[set.theme % NTHEME].pal); }   /* (base's screens: app_panic) */

/* the light scheme's measures: sRGB to linear light by the 565's levels (WCAG's relative luminance), a contrast */
static const float LIN5[32] = {
    0.0f, 0.00243f, 0.00518f, 0.00913f, 0.01521f, 0.02217f, 0.03071f, 0.04092f, 0.05448f, 0.06848f, 0.08438f, 0.10224f,
    0.12477f, 0.14703f, 0.17144f, 0.19807f, 0.23074f, 0.26225f, 0.29614f, 0.33245f, 0.37626f, 0.41789f, 0.46208f, 0.50888f,
    0.56471f, 0.61721f, 0.67244f, 0.73046f, 0.7991f, 0.86316f, 0.93011f, 1.0f};
static const float LIN6[64] = {
    0.0f, 0.00121f, 0.00243f, 0.00368f, 0.00518f, 0.007f, 0.00913f, 0.01161f, 0.01444f, 0.01764f, 0.02122f, 0.02519f, 0.02956f,
    0.03434f, 0.03955f, 0.04519f, 0.05286f, 0.05951f, 0.06663f, 0.07421f, 0.08228f, 0.09084f, 0.0999f, 0.10946f, 0.11954f,
    0.13014f, 0.14126f, 0.15293f, 0.16513f, 0.17789f, 0.1912f, 0.20508f, 0.22323f, 0.2384f, 0.25415f, 0.2705f, 0.28744f,
    0.30499f, 0.32314f, 0.34191f, 0.36131f, 0.38133f, 0.40198f, 0.42327f, 0.4452f, 0.46778f, 0.49102f, 0.51492f, 0.54572f,
    0.57112f, 0.5972f, 0.62396f, 0.65141f, 0.67954f, 0.70838f, 0.73791f, 0.76815f, 0.7991f, 0.83077f, 0.86316f, 0.89627f,
    0.93011f, 0.96469f, 1.0f};
static float lum(uint16_t c) { return 0.2126f * LIN5[c >> 11] + 0.7152f * LIN6[(c >> 5) & 63u] + 0.0722f * LIN5[c & 31u]; }
static uint32_t contrast10(uint16_t a, uint16_t b)   /* their contrast ratio, x10 */
{
    float ya = lum(a), yb = lum(b);
    return (uint32_t)(10.0f * (fm_maxf(ya, yb) + 0.05f) / (fm_minf(ya, yb) + 0.05f));
}
/* the light scheme's start: c's lightness turned over, its hue and chroma kept (black the paper, white black), on the
 * paper's tint */
static uint16_t lt(uint16_t c)
{
    int32_t r = c >> 11, g = (c >> 5) & 63, b = c & 31, mx, mn, k;
    r = r << 3 | r >> 2, g = g << 2 | g >> 4, b = b << 3 | b >> 2;
    mx = r > g ? (r > b ? r : b) : (g > b ? g : b);
    mn = r < g ? (r < b ? r : b) : (g < b ? g : b);
    k = 255 - mx - mn;
    return RGB(clamp(r + k, 0, 255) * 248 / 255, clamp(g + k, 0, 255) * 244 / 255, clamp(b + k, 0, 255) * 232 / 255);
}
/* c darkened (toward black) till it reads on the paper: text 4.6:1, a mark 3.1:1 (WCAG's 4.5 and 3, a little over) */
static uint16_t ink(uint16_t c, int text)
{
    uint32_t want = text ? 46u : 31u;
    int32_t r = c >> 11, g = (c >> 5) & 63, b = c & 31, lo = 0, hi = 256, m;
    if (contrast10(c, C_PAPER) >= want)
        return c;
    r = r << 3 | r >> 2, g = g << 2 | g >> 4, b = b << 3 | b >> 2;
    while (hi - lo > 1) {                /* the most of it that reads (black does) */
        m = (lo + hi) / 2;
        if (contrast10(RGB(r * m >> 8, g * m >> 8, b * m >> 8), C_PAPER) >= want)
            lo = m;
        else
            hi = m;
    }
    return RGB(r * lo >> 8, g * lo >> 8, b * lo >> 8);
}

static uint16_t hsv_lift(int32_t h, int32_t sat, int32_t v, int32_t lo);
static uint16_t hsv(int32_t h, int32_t sat, int32_t v) { return hsv_lift(h, sat, v, 0); }

/* hsv, and if the colour is darker than lo (luma 0..255: blue and violet are, at full value) mixed toward white until
 * it is not: text in any hue stays legible on black */
static uint16_t hsv_lift(int32_t h, int32_t sat, int32_t v, int32_t lo)
{
    const theme_t *th = &THEME[set.theme % NTHEME];
    int32_t f, p, q, t, r, g, b;
    h %= HUE_FULL;
    if (h < 0)
        h += HUE_FULL;
    if (th->spread < 256) {              /* THEME: folded round its hue (the fold's phase: the parts far apart) */
        int32_t x = (h + 408) % HUE_FULL;
        x = x > HUE_FULL / 2 ? x - HUE_FULL / 2 : HUE_FULL / 2 - x;   /* 0..768, no seam */
        h = (th->center + (x - HUE_FULL / 4) * th->spread / 256 + HUE_FULL) % HUE_FULL;
    }
    sat = sat * th->sat / 255;
    f = h & 255;
    p = v * (255 - sat) / 255;
    q = v * (255 - sat * f / 255) / 255;
    t = v * (255 - sat * (255 - f) / 255) / 255;
    switch (h >> 8) {
    case 0: r = v, g = t, b = p; break;
    case 1: r = q, g = v, b = p; break;
    case 2: r = p, g = v, b = t; break;
    case 3: r = p, g = q, b = v; break;
    case 4: r = t, g = p, b = v; break;
    default: r = v, g = p, b = q; break;
    }
    {
        int32_t y = (54 * r + 183 * g + 19 * b) >> 8;   /* Rec. 709 luma */
        if (y < lo) {                    /* c + (255 - c) * k, k = (lo - y) / (255 - y) */
            int32_t k = (lo - y) * 256 / (255 - y);
            r += (255 - r) * k >> 8;
            g += (255 - g) * k >> 8;
            b += (255 - b) * k >> 8;
        }
    }
    return RGB(r, g, b);
}

static struct {
    int32_t shift;                       /* the hues' movement now */
    int32_t sat;                         /* their saturation now */
    uint8_t drops_seen;
    uint32_t drop_tick;                  /* the last drop's tick (its jump fades from there) */
} hue;

static void hue_update(void)             /* once a frame: the sway, the section's colour (THEME's measures) */
{
    const theme_t *th = &THEME[set.theme % NTHEME];
    uint32_t tick = ps_ui.tick, bar = 4u * PS_TPB, per = (uint32_t)th->bars * bar;
    int32_t sh = (int32_t)(1.1f * (float)th->sway * fm_sin_turns((float)(tick % per) / (float)per));
    if (th->pulse && ps_playing()) {     /* a jolt on each beat */
        float u = 1.0f - (float)(tick % PS_TPB) / (float)PS_TPB;
        sh += (int32_t)((float)th->pulse * u * u);
    }
    if (ps_ui.drops != hue.drops_seen) {
        hue.drops_seen = ps_ui.drops;
        hue.drop_tick = tick;
    }
    if (ps_ui.section == SEC_BUILD) {    /* turning, faster and faster */
        float p = ((float)ps_ui.sec_bar + (float)(tick % bar) / (float)bar) / (float)(ps_ui.sec_len ? ps_ui.sec_len : 4u);
        sh += (int32_t)(0.02f * (float)th->spin * HUE_FULL * p * p);
    }
    if (hue.drops_seen && tick - hue.drop_tick < 2u * bar) {   /* the drop: half way round, back over two bars */
        float k = 1.0f - (float)(tick - hue.drop_tick) / (float)(2u * bar);
        sh += (int32_t)(0.005f * (float)th->jump * HUE_FULL * k * k);
    }
    hue.shift = sh;
    hue.sat = ps_ui.section == SEC_BREAK ? th->brk : 225;
}

/* a mark in a hue (light: turned over; from v 150 a mark to be seen, inked to read, below it faint, as on black) */
static uint16_t mark_col(int32_t h, int32_t sat, int32_t v)
{
    uint16_t c = hsv(h, sat, v);
    return !light ? c : v >= 150 ? ink(lt(c), 0) : lt(c);
}
/* a text in a hue: lifted to read on black by lo (luma); light: turned over and inked to read on the paper */
static uint16_t txt_col(int32_t h, int32_t sat, int32_t v, int32_t lo)
{
    return light ? ink(lt(hsv(h, sat, v)), 1) : hsv_lift(h, sat, v, lo);
}
static uint16_t part_col(int32_t base, int32_t v) { return mark_col(base + hue.shift, hue.sat, v); }
static uint16_t part_txt(int32_t base, int32_t v)   /* a label in its part's colour, legible */
{
    return txt_col(base + hue.shift, hue.sat, v, v * 120 / 255);
}

/* a text, each character its own hue, from h on by dh */
static int32_t text_rainbow(int32_t x, int32_t y, const felucca_font_t *f, const char *t, int32_t h, int32_t dh, int32_t sat,
                            int32_t v)
{
    char c[2] = {0, 0};
    for (; *t; t++) {
        c[0] = *t;
        x = cv_text(x, y, f, c, txt_col(h, sat, v, v * 110 / 255));
        h += dh;
    }
    return x;
}

#define C_LOW 0xF904u                        /* (the battery running low: red, whatever the theme) */
/* the battery, standing at the header's right end (10 px in, as the world's name from the left; its foot on the
 * beat lamp's, row 19): three cells from the bottom up in the values' colour, the last one red, none a red case; a USB
 * host's power the tip lit. Not read (the emulator), nothing: then the tempo and the lamp keep the right end */
static void draw_battery(int b)
{
    const int x = 222, y = 6;
    const uint16_t c = b == 0 ? C_LOW : C_GRAY;
    int i;
    if (b < 0)
        return;
    cv_rect(x + 2, y, 4, 2, b == 4 ? C_HI : c);   /* (the tip) */
    cv_rect(x, y + 2, 8, 1, c);              /* (the case) */
    cv_rect(x, y + 13, 8, 1, c);
    cv_rect(x, y + 2, 1, 12, c);
    cv_rect(x + 7, y + 2, 1, 12, c);
    for (i = 0; i < (b == 4 ? 3 : b); i++)
        cv_rect(x + 2, y + 10 - i * 3, 4, 2, b == 1 ? C_LOW : C_HI);
}

/* ------------------------------------------------------ set, not yet taken --- */
/* A value set but not yet the music's waits for the beat, a phrase or a build: the screen shows what was set and marks
 * it. A number (digits) in a colour that says how big the change is (green a small one, redder the bigger), so a knob
 * is not turned too far before it takes effect; a word (a world's, a shape's, a kit's, MODE, a build's, a voice's, a
 * note: no measure) in its own colour, blinking. Each pend_*: 0 nothing waits (and resting nothing does), else 1..100
 * (a word's: any but 0). It is what is set against what plays, asked of the engine: PRESETS (the name, the root and
 * the BPM, till the next bar; 100: 50 BPM off; a tempo that stays, a clock's or AUTO PLAY's: the BPM as it is), MODE
 * (till the new mode's world plays and its tempo has glided), SAVE's glide (a knob's way still to go, of its range;
 * TEMPO's, 50 BPM), GROOVE's shape and MAIN's kit (till the next bar), and the knobs the music reads only now and then
 * (waiting: below) */
static int pend_mag(int32_t delta, int32_t span)
{
    delta = delta < 0 ? -delta : delta;
    return !delta || span <= 0 ? 0 : clamp((int)((delta * 100 + span / 2) / span), 1, 100);
}
static int mode_waits(void)              /* (the old mode's world still the one playing) */
{
    return ps_playing() && ps_world_is_chill(ps_world_playing()) != mode_chill();
}
static int pend_mode(void) { return mode_waits() || (ps_playing() && ps_tempo_glide()) ? 100 : 0; }
static int tempo_stays(void)             /* a MIDI clock's or AUTO PLAY's: the same whatever the world and TEMPO */
{
    return ps_bpm_with(0) == ps_bpm_with(ps_param(P_TEMPO)->hi);
}
static int pend_world(void) { return ps_playing() && ps_world_now() != ps_world_playing(); }   /* the header's name */
static int gliding(int p)                /* SAVE's glide has it on its way */
{
    return ps_playing() && kg.on && kg.mv[p] && !au_owns(p);
}
static int pend_bpm(void)                /* the header's tempo */
{
    int w = ps_world_now(), was = ps_world_playing(), m, t;
    if (!ps_playing() || tempo_stays())
        return 0;
    if (pend_mode())
        return 100;
    m = w == was ? 0 : pend_mag(ps_world_bpm(w) - ps_world_bpm(was), 50);
    t = gliding(P_TEMPO) ? pend_mag(ps_param(P_TEMPO)->def - ps_get(P_TEMPO), 50) : 0;
    return m > t ? m : t;
}
static int bpm_set(void)                 /* the tempo set, while pend_bpm: MODE's world brings its own (mode_frame:
                                          * TEMPO 0), SAVE's glide ends at TEMPO's default */
{
    return ps_bpm_with(mode_waits() && !ps_tempo_glide() ? 0 : gliding(P_TEMPO) ? ps_param(P_TEMPO)->def : ps_get(P_TEMPO));
}
static int head_bpm(void)                /* the header's number: pending, the tempo set; a MODE turn's counts along,
                                          * in its colour till it is there */
{
    return pend_bpm() && !pend_mode() ? bpm_set() : ps_bpm_now();
}
/* knob p set, the music's last read of it another (psy.c par_used: every other knob is taken at once, or within a
 * bar): red from 50 off, or half a short range. AUTO PLAY's own values are not marked, the hand's on them are; a
 * break's LENGTH and GAP wait for nothing while no break comes on its own */
static int waiting(int p)
{
    int span = ps_param(p)->hi - ps_param(p)->lo;
    if (!ps_playing() || !ps_late(p) || (au_owns(p) && !au_held(p)) ||
        ((p == P_BREAK_LEN || p == P_GAP) && !ps_get(P_BREAKS)))
        return 0;
    return pend_mag((gliding(p) ? ps_param(p)->def : ps_get(p)) - ps_taken(p), span >= 50 ? 50 : (span + 1) / 2);
}
static int pend_knob(int page, int k)    /* (GLOBAL's K4: MODE) */
{
    int p, m = 0, w;
    if (page == PG_GLOBAL)
        return k == 3 ? pend_mode() : 0;
    if (page == PG_BUILD && k != 2)      /* the type, the ending, the intro's voice: the next build's, intro's */
        return !ps_playing() ? 0 : k == 0 ? ps_build_kind_now() != ps_build_kind_taken()
             : k == 1 ? ps_build_end_now() != ps_build_end_taken() : ps_voice_pick_now() != ps_voice_pick_taken();
    if (page == PG_AUTO && k == 3)       /* PERFORM: the hands' next plan (0: at once) */
        return ps_playing() && au.on && set.auto_perf ? pend_mag(set.auto_perf - hd_perf_used, 50) : 0;
    p = page_par(page, k);
    if (p == P_TEMPO)                    /* (it says a BPM: the header's) */
        return pend_bpm();
    if (p < 0)
        return 0;
    if (p == P_ROOT && !au.on && pend_world() && ps_world_root(ps_world_now()) != ps_world_root(ps_world_playing()))
        m = 1;                           /* (the new world's root) */
    if (gliding(p))
        m = pend_mag(ps_param(p)->def - ps_get(p), par_hi(p) - ps_param(p)->lo);
    w = waiting(p);
    return w > m ? w : m;
}
static int pend_shape(void) { return ps_playing() && ps_shape_pending() ? 1 : 0; }
static int pend_kit(void) { return ps_playing() && ps_kit_pending() ? 1 : 0; }
/* a pending value's colour, m 1..100: green over yellow (50) to red, whatever the theme (hsv's hues it folds, MONO
 * greys them); light: inked to read on the paper */
static uint16_t pend_col(int m)
{
    int v = m * 510 / 100;
    uint16_t c = RGB(clamp(v, 0, 255), clamp(510 - v, 0, 255), 0);
    return light ? ink(c, 1) : c;
}
static int blink_on(uint32_t now) { return now % 400u < 260u; }   /* a pending word: 2.5 times a second */
static int is_number(const char *t)      /* digits (a sign before them): coloured while pending; else a word: blinks */
{
    return (t[*t == '+' || *t == '-'] >= '0' && t[*t == '+' || *t == '-'] <= '9');
}

static void knob_shown(int page, int k, char *t, int32_t *pos, int32_t *span)   /* knob_value as the screen has it: a
                                          * pending one the value set (the bar under it where it is) */
{
    knob_value(page, k, t, pos, span);
    int p = page_par(page, k);
    if (p >= 0 && pend_knob(page, k) && (p == P_TEMPO || gliding(p))) {
        if (p == P_TEMPO)                /* (par_text says TEMPO and ROOT as the engine has them now) */
            int_text(bpm_set(), t);
        else if (p == P_ROOT)
            note_text(ps_world_root(ps_world_now()) + ps_param(p)->def, t);
        else
            par_text(p, ps_param(p)->def, t);
    }
}

static void draw_header(uint32_t now)
{
    char t[12];
    int32_t x;
    const int bat = plat_battery();
    const int32_t r = bat >= 0 ? 216 : 230;  /* (the right end left to the rest: the battery's gap before it) */
    cv_begin(240, 32, C_BG);
    draw_battery(bat);
    if (now < ui.msg_until) {                /* a message over the header */
        int big = 18 + text_w(&FONT_B, ui.msg[0]) + text_w(&FONT_B, ui.msg[1]) <= r;
        int32_t y = big ? 6 : 9;
        const felucca_font_t *f = big ? &FONT_B : &FONT_XS;
        x = cv_text(10, y, f, ui.msg[0], C_FG);
        if (ui.msg_kit) {                    /* a kit's: each word in its part's hue (the groove's the bass's) */
            char wd[32];
            const char *c = ui.msg[1];
            uint32_t p = 0, k;
            x += 8;
            while (*c) {
                for (k = 0; c[k] && c[k] != ' ' && k + 1 < sizeof wd; k++)
                    wd[k] = c[k];
                wd[k] = 0;
                while (p <= PS_KIT_GROOVE && !(ui.msg_kit >> p & 1u))
                    p++;
                x = cv_text(x, y, f, wd, part_txt(PART_HUE[p < NPART ? p : PART_BASS], 255)) + text_w(f, " ");
                p++;
                c += k;
                while (*c == ' ')
                    c++;
            }
        } else {
            int m = ui.msg_pend == MSG_MODE ? pend_mode() : ui.msg_pend == MSG_SHAPE ? pend_shape()
                  : ui.msg_pend == MSG_KIT ? pend_kit()
                  : ui.msg_pend == MSG_KNOB ? pend_knob(ui.msg_page, ui.msg_k) : 0;
            const int num = m && ui.msg_pend == MSG_KNOB && is_number(ui.msg[1]);
            if (!m || num || blink_on(now))
                cv_text(x + 8, y, f, ui.msg[1], num ? pend_col(m) : C_HI);
        }
    } else {
        uint32_t tick = ps_ui.tick, beat = tick / PS_TPB % 4u;
        const int pw = pend_world(), pb = pend_bpm();
        if (pw && !blink_on(now))            /* (set, the old one still playing: blinking) */
            ;
        else if (now < ui.world_until)       /* just turned to */
            cv_text(10, 6, &FONT_B, ps_world_name(ps_world_now()), C_FG);
        else if (ps_playing()) {             /* the world's name, a rainbow drifting with the hues and flowing to the
                                              * right with the beat: a sextant a beat, most of it as the beat lands */
            float f = (float)(tick % PS_TPB) / (float)PS_TPB, e = 1.0f - (1.0f - f) * (1.0f - f) * (1.0f - f);
            int32_t flow = (int32_t)(((float)(tick / PS_TPB % 6u) + e) * (float)(HUE_FULL / 6));   /* (round in six) */
            text_rainbow(10, 6, &FONT_B, ps_world_name(ps_world_now()), HUE_MAGENTA + hue.shift - flow, -70, 150, 255);
        }
        else
            cv_text(10, 6, &FONT_B, ps_world_name(ps_world_now()), C_GRAY);
        int_text(head_bpm(), t);
        x = r - text_w(&FONT_B, t) - 14;
        cv_text(x, 6, &FONT_B, t, pb ? pend_col(pb) : C_FG);
        if (ps_playing())                    /* the beat: a lamp, its hue a step round each beat, white on the bar's */
            cv_rect(r - 8, 12, 8, 8, tick % PS_TPB < 6u ? (beat == 0u ? C_FG : part_col(LANE_HUE[beat + 1u], 255))
                                                      : part_col(LANE_HUE[beat + 1u], 60));
    }
    cv_blit(0, 0);
}

/* what struck: a key's event named at once, a lane's step flaring as it sounds */
static void marks_update(void)
{
    static const uint8_t LANE_OF[NHIT] = {LANE_KICK, LANE_BASS, LANE_PERC, LANE_EVENTS, LANE_EVENTS, LANE_LINE};
    uint32_t h, now = plat_ms();
    if (ps_ui.kits != ui.kits_seen) {       /* a kit taken: the types it changed to, each in its part's hue (a
                                             * reader hears the parts too) */
        char t[32], said[64];
        uint32_t k = 0, n = 0, p, mask = ps_ui.kit_parts;
        ui.kits_seen = ps_ui.kits;
        n = str_put(said, sizeof said, "KIT");
        for (p = 0; p <= PS_KIT_GROOVE; p++)
            if (mask >> p & 1u) {
                const char *nm = p == PS_KIT_GROOVE ? ps_bass_shape_name(ps_ui.kit_shape != PS_SHAPE_AUTO
                                                                         ? ps_ui.kit_shape : ps_bass_shape_now())
                                                    : ps_type_name((int)p, ps_type_now((int)p));
                if (k && k + 1 < sizeof t)
                    t[k++] = ' ';
                k += str_put(t + k, sizeof t - k, nm);
                n += str_put(said + n, sizeof said - n, " ");
                n += str_put(said + n, sizeof said - n, p == PS_KIT_GROOVE ? "GROOVE" : PART_NAME[p]);
                n += str_put(said + n, sizeof said - n, " ");
                n += str_put(said + n, sizeof said - n, nm);
            }
        t[k < sizeof t ? k : sizeof t - 1] = 0;
        str_put(ui.msg[0], sizeof ui.msg[0], "KIT");
        str_put(ui.msg[1], sizeof ui.msg[1], t);
        ui.msg_kit = (uint8_t)mask;
        ui.msg_pend = 0;
        ui.msg_until = plat_ms() + 1300u;
        ui.redraw = 1;
        if (ann_on())
            ann_say(said, 0, ANN_NOW);
    }
    if (ps_ui.hits[HIT_THROW] != ui.seen[HIT_THROW]) {
        ui.thrown_type = ps_ui.thrown_type;
        ui.thrown_at = now;
    }
    for (h = 0; h < NHIT; h++) {
        uint32_t c = ps_ui.hits[h];
        if (c != ui.seen[h]) {
            ui.seen[h] = c;
            ui.struck_at[LANE_OF[h]] = now;
        }
    }
}

/* the performance: the grid's sixteen (held: lit) and the parts (muted: dark) */
static void draw_grid(void)
{
    int32_t r, c, i;
    cv_begin(240, 148, C_BG);
    for (r = 0; r < 4; r++) {
        int32_t y = 6 + r * 24;
        cv_text(8, y + 4, &FONT_XS, FX_ROW[r], part_txt(LANE_HUE[r], 220));
        for (c = 0; c < 4; c++) {
            int id = fx_at((int)(r * 4 + c)), on = (pf.fx_held | (unsigned)ps_stat(9)) >> id & 1u;   /* (or AUTO PLAY's) */
            int32_t x = 56 + c * 46, tw = text_w(&FONT_XS, ps_fx_name(id));
            cv_rect(x, y, 44, 18, on && light ? part_txt(LANE_HUE[r] + c * 40, 255)   /* (light: deep, the paper's name on it) */
                                              : part_col(LANE_HUE[r] + c * 40, on ? 255 : c == 0 ? 105 : 60));
            cv_text(x + (44 - tw) / 2, y + 4, &FONT_XS, ps_fx_name(id), on ? (light ? C_PAPER : C_BLACK) : C_FG);
        }
    }
    for (i = 0, c = 8; i < BK_FILL; i++) {   /* the parts, in the black keys' order (c: x) */
        int pt = BK_PART[i], mu = ps_ui.muted >> pt & 1u;
        int32_t tw = text_w(&FONT_XS, PART_NAME[pt]);
        cv_text(c, 106, &FONT_XS, PART_NAME[pt], mu || (ps_stat(10) >> pt & 1) ? C_LINE : part_txt(PART_HUE[pt], 240));
        if (mu)
            cv_rect(c, 110, tw, 1, C_GRAY);
        c += tw + 10;
    }
    {   /* the other black keys, lit while they work (the hand's or AUTO PLAY's) */
        static const char *const T[9] = {"BLACK: MUTE  ", "FILL", " ", "HALF", " ", "GAP", "  ", "OUT", "  ALL"};
        int st = ps_stat(8), doing = ps_stat(11), low = 1 << PART_KICK | 1 << PART_BASS,
            on[9] = {0, doing & 2, 0, (st & 4) | (doing & 1), 0, st & 3, 0, ps_stat(7) || (ps_stat(10) & low) == low, 0};
        for (i = 0, c = 8; i < 9; i++) {
            cv_text(c, 126, &FONT_XS, T[i], on[i] ? C_FG : C_DIM);
            c += text_w(&FONT_XS, T[i]);
        }
    }
    cv_blit(0, 32);
}

/* the mix: a strip a part, its meter lit in segments up its hue as it sounds (its peak, -36..0 dB), beside it its
 * level's slot and cap, under its name its send (a short bar; the kick and the bass none). The track K1 chose framed
 * and brighter, a muted part dark */
static void mix_level(int i, int32_t *cap, int32_t *heard)   /* strip i's cap (its LEVEL, as the knob says) and its
                                          * level as heard (the atmos's: as AUTO PLAY rides it), 0..100 */
{
    *cap = clamp(set.par[TRACK_LEVEL[i]], 0, 100);
    *heard = TRACK_PART[i] == PART_ATMOS ? *cap * ps_stat(14) / 100 : *cap;
}
static void draw_mix(uint32_t now)
{
    int32_t i, j;
    int sel = mix_track % NTRACK, lit = (ui.turned_at[1] && now - ui.turned_at[1] < 600u) ||
                                        (ui.turned_at[2] && now - ui.turned_at[2] < 600u);
    cv_begin(240, 148, C_BG);
    for (i = 0; i < NTRACK; i++) {
        int pt = TRACK_PART[i];
        int32_t x = 11 + i * 38, y0 = 8, h = 96, hue = PART_HUE[pt], cap, lit_n;
        int mu = ps_ui.muted >> pt & 1u, f = i == sel, sp = track_send(i);
        int32_t v = f ? 255 : 150;           /* the chosen brighter */
        float m = (float)ps_ui.meter[pt] / 255.0f, db;
        ui.meter_s[i] = fm_maxf(m, ui.meter_s[i] * 0.9f);   /* (the engine's held; a little more here) */
        db = ui.meter_s[i] > 0.0001f ? 6.0206f * fm_log2f(ui.meter_s[i]) : -99.0f;
        lit_n = mu ? 0 : clamp((int32_t)((db + 36.0f) / 36.0f * 23.0f + 0.5f), 0, 23);
        if (f) {                             /* the chosen: framed */
            cv_rect(x - 3, y0 - 4, 31, 1, C_HI);
            cv_rect(x - 3, 134, 31, 1, C_HI);
            cv_rect(x - 3, y0 - 4, 1, 131, C_HI);
            cv_rect(x + 27, y0 - 4, 1, 131, C_HI);
        }
        for (j = 0; j < 23; j++)             /* the meter: 23 segments, the hue turning up them */
            cv_rect(x, y0 + h - 4 - j * 4, 12, 3,
                    j < lit_n ? part_col(hue + j * 10, j >= 21 ? 255 : v * 9 / 10)
                              : mu ? C_BG : part_col(hue + j * 10, f ? 40 : 26));
        cv_rect(x + 18, y0, 2, h, mu ? C_LINE : part_col(hue, f ? 90 : 55));   /* the level's slot, its cap */
        {
            int32_t heard;
            mix_level(i, &cap, &heard);
            if (heard < cap) {               /* AUTO PLAY riding the atmos: the cap (the knob's) grey, what is heard a
                                              * mark of its own, moving */
                cv_rect(x + 14, y0 + h - 2 - cap * (h - 4) / 100, 10, 3, C_GRAY);
                cap = heard;
            }
        }
        cap = y0 + h - 2 - cap * (h - 4) / 100;
        cv_rect(x + 14, cap, 10, 3, f && lit ? C_FG : mu ? C_GRAY : part_txt(hue, v));
        {
            static const char *const SHORT[NTRACK] = {"KICK", "BASS", "PERC", "EVT", "ATM", "LINE"};
            const char *nm = SHORT[i];       /* (a strip's width) */
            int32_t tw = text_w(&FONT_XS, nm);
            cv_text(x + 12 - tw / 2, 110, &FONT_XS, nm, mu ? C_LINE : f ? C_FG : part_txt(hue, 190));
            if (mu)
                cv_rect(x + 12 - tw / 2, 114, tw, 1, C_GRAY);
        }
        if (sp >= 0) {                       /* the send: a short bar under the name */
            int32_t len = set.par[sp] * 24 / 100;
            cv_rect(x, 126, 24, 2, C_LINE);
            if (len > 0)
                cv_rect(x, 126, len, 2, mu ? C_GRAY : part_col(hue + 60, f ? 255 : 170));
        }
    }
    cv_blit(0, 32);
}

/* the lanes: the bar now as the engine will play it (ps_lane), a step a cell in fours (the beats): a note a block,
 * its height its weight (the line: its pitch, a bar of a piano roll), a rest a dot on the line. The step playing is
 * white, a moment brighter as it sounds; the rest of the bar stays as it is (no trail). The page's lane amber, the
 * others grey, a muted one dark */
static void draw_lanes(uint32_t now)
{
    uint32_t tick = ps_ui.tick ? ps_ui.tick - 1u : 0u;
    int32_t i, range = ps_line_range();
    int focus = page_lane(ui.page), shed_now = ps_shedding(), b_gone = shed_now && !plat_cpu2_on();   /* (B kept
                                                         * lighter on two cores: the events render on the second) */
    uint8_t st[24];
    static const int8_t ROW_LANE[NLANE] = {LANE_KICK, LANE_BASS, LANE_PERC, LANE_EVENTS, LANE_LINE};   /* (as the
                                                                                                  * sounds' pages) */
    int32_t row;
    cv_begin(240, 148, C_BG);
    for (row = 0; row < NLANE; row++) {
        int32_t lane = ROW_LANE[row], y = 4 + row * 21, base = y + 15, n = ps_lane((int)lane, st), per = n / 4;
        int f = lane == focus, muted = ps_ui.muted >> lane & 1u;   /* (the lanes in the parts' order) */
        int32_t cur = ps_playing() ? (int32_t)(n == 24 ? tick / 4u % 24u : tick / 6u % 16u) : -1;
        int flare = now - ui.struck_at[lane] < 90u;
        int32_t v = f ? 255 : 210;           /* the page's lane brightest */
        cv_text(8, y + 3, &FONT_XS, LANE_NAME[lane], muted ? C_LINE : part_txt(LANE_HUE[lane], f ? 255 : 210));
        for (i = 0; i < n; i++) {
            int32_t x = 62 + i * (n == 24 ? 20 : 30) / 3 + i / per * 2, w = n == 24 ? 5 : 8;
            int here = i == cur;
            /* along the bar the hue shades on, a little each step */
            uint16_t c = here ? (muted ? C_GRAY : C_FG) : muted ? C_LINE : part_col(LANE_HUE[lane] + i * 96 / per, v);
            if (!st[i]) {
                cv_rect(x, base - 1, w, 1, here ? C_GRAY : muted ? C_LINE : part_col(LANE_HUE[lane] + i * 96 / per, 55));
            } else if (lane == LANE_LINE) {  /* (B's, where A rests: dimmer, thinner; lighter, grey: not heard) */
                int b = st[i] >> 7, h = ((st[i] & 0x7F) - 1) * 11 / (range > 0 ? range : 1);
                cv_rect(x, base - 3 - (h > 11 ? 11 : h), w, b ? 2 : 3,
                        b && (!here || b_gone) ? (muted || b_gone ? C_LINE : part_col(LANE_HUE[lane] + i * 96 / per, f ? 150 : 110)) : c);
            } else {
                int32_t h = st[i] == 1 ? 5 : st[i] == 2 ? 9 : 13;
                if (here && flare && !muted)
                    h += 2;
                cv_rect(x, base - h, w, h, c);
            }
        }
    }
    {   /* the phrase's eight bars; in a break, its bars (eight shown, then counting on); in an intro (sixteen, or eight in
     * AUTO PLAY's) and a build, theirs */
        int sec = ps_ui.section, sb = ps_ui.sec_bar, nb = sec != SEC_MAIN && ps_ui.sec_len ? ps_ui.sec_len : 8,
            inph = sec == SEC_BREAK && !ps_ui.sec_len ? sb % 8 : sb;
        static const char *const SEC_NAME[3] = {"PHRASE", "BREAK", "BUILD"};
        cv_text(8, 112, &FONT_XS, sec == SEC_BREAK && ps_intro() ? "INTRO" : SEC_NAME[clamp(sec, 0, 2)],
                sec == SEC_MAIN ? C_GRAY : C_FG);
        for (i = 0; i < nb; i++) {           /* a bar a hue round the circle; the one playing lit, the rest faint */
            int now_bar = i == inph && ps_playing();
            cv_rect(62 + i * (168 / nb), now_bar ? 114 : 116, 168 / nb - 4, now_bar ? 6 : 3,
                    mark_col(HUE_MAGENTA + hue.shift - i * HUE_FULL / nb, hue.sat, now_bar ? 255 : 70));
        }
        int cued = !ps_playing() && intro_armed ? PS_CUE_INTRO : ps_ui.cued;
        if (cued)                            /* a cue waiting for the next bar; resting, an intro for the next PLAY */
            cv_text(8, 126, &FONT_XS, cued == PS_CUE_DROP ? "DROP >" : cued == PS_CUE_BUILD ? "BUILD >"
                                    : cued == PS_CUE_INTRO ? "INTRO >" : "BREAK >", C_FG);
        if (shed_now)                        /* lighter: the render near its time, some of the rest not heard (on one
                                              * core LINE 2 too) */
            cv_text(cued ? 62 : 8, 126, &FONT_XS, "LIGHTER", C_HI);
    }
    {   /* a key's event, named at the right; the rhythm a black key holds, named left of it */
        int32_t xr = 236;
        if (ui.thrown_at && now - ui.thrown_at < 900u && ui.thrown_type >= 0) {
            const char *n = ps_event_name(ui.thrown_type);
            int32_t w = text_w(&FONT_B, n);
            cv_rect(xr - w - 12, 126, w + 8, 20, C_LINE);
            cv_text(xr - w - 8, 128, &FONT_B, n, C_FG);
            xr -= w + 16;
        }
        if (ps_rhythm() >= 0 && !grid_mode()) {
            const char *n = ps_rhythm_name(ps_rhythm());
            int32_t w = text_w(&FONT_B, n);
            cv_rect(xr - w - 12, 126, w + 8, 20, C_LINE);
            cv_text(xr - w - 8, 128, &FONT_B, n, part_txt(LANE_HUE[LANE_EVENTS], 255));
        }
    }
    cv_blit(0, 32);
}

/* the rule over the knobs (after HYP-1's): at its left what needs saying (GLOBAL with something unsaved: SAVE keeps
 * it), else on a part's page its type (ALGORITHM chooses it; MAIN's kit: nothing here, what it changed a moment
 * over the header as it lands); at its right the page's name, then a short bar a page,
 * the one shown lit, its button's other pages a little brighter */
static void draw_rule(uint32_t now)
{
    const char *ctx = 0, *name = PAGE_NAME[ui.page];
    static char rec_t[16];
    int32_t xd = 231 - page_count() * 5, xt = xd - 6 - text_w(&FONT_XS, name), xs = 0, i;
    int au_rule = 0;
    if (ps_rec_state() == 1)
        ctx = "REC: NEXT BAR";
    else if (ps_rec_state() == 2) {          /* taking: its bar, of its bars */
        int of, b = ps_rec_bar(&of);
        memcpy(rec_t, "REC: BAR 1/4", 13);
        rec_t[9] = (char)('0' + (b > 9 ? 9 : b));
        rec_t[11] = (char)('0' + of);
        ctx = rec_t;
    }
    else if (ui.page == PG_GLOBAL && set_dirty)
        ctx = "SAVE: KEEP IT";
    else if (au.on && (ui.page == PG_MAIN || ui.page == PG_BREAK || ui.page == PG_AUTO))
        ctx = au_text(), au_rule = 1;
    if (ctx)
        xs = cv_text(6, 0, &FONT_XS, ctx, C_AMB) + 6;
    if (au_rule && ps_playing() && !au.closing)   /* (the time's room as wide as it grows: the bar stays put) */
        xs = 6 + text_w(&FONT_XS, au.len == AU_LEN_ENDLESS ? "0:00:00" : "00:00") + 6;
    else if (ui.page == PG_BUILD && ps_ui.section == SEC_BUILD && ps_ui.build_kind > 0) {   /* in a build: this
                                                                                              * one's type and ending */
        xs = cv_text(6, 0, &FONT_XS, "NOW", C_GRAY) + 6;
        xs = cv_text(xs, 0, &FONT_XS, ps_build_name(ps_ui.build_kind), C_HI) + 6;
        xs = cv_text(xs, 0, &FONT_XS, ps_end_name(ps_ui.build_end), C_HI) + 6;
    } else if (ui.page == PG_GROOVE || ui.page == PG_ECHO) {   /* the bass's shape; the echo's kind */
        const char *nm = ui.page == PG_GROOVE ? ps_bass_shape_name(ps_bass_shape_now())
                                              : ps_echo_kind_name(ps_echo_kind_now());
        if (ui.page == PG_GROOVE && pend_shape() && !blink_on(now))
            xs = 6 + text_w(&FONT_XS, nm) + 6;
        else
            xs = cv_text(6, 0, &FONT_XS, nm, C_HI) + 6;
    } else if (((ui.page >= PG_KICK && ui.page <= PG_LINE_BS) || ui.page == PG_MIX || ui.page == PG_WOOD) && ps_ntypes(algo_part()) > 1) {
        /* a part's page, or MIX's track: its type */
        int part = algo_part();
        xs = 6;
        xs = cv_text(xs, 0, &FONT_XS, ui.page == PG_LINE_B || ui.page == PG_LINE_BS ? ps_line_b_type_name(ps_line_b_type_now())
                                      : ui.page == PG_LINE_SEQ ? ps_line_style_name(ps_line_style_now())
                                                               : ps_type_name(part, ps_type_now(part)),
                     part_txt(PART_HUE[part >= 0 ? part : 0], 255)) + 6;   /* (-1 never here: ps_ntypes says 1) */
        if (ui.page == PG_LINE_SEQ && ps_line_style_now() == 0)   /* AUTO: the one this phrase plays */
            xs = cv_text(xs, 0, &FONT_XS, ps_line_riff_now() ? "> RIFF" : "> SPARSE", C_GRAY) + 6;
    }
    if (au_rule && xt - 6 > xs) {         /* AUTO PLAY's: the line a bar, lit as far as the set has come, a mark at each
                                          * chapter's end */
        float ends[AU_NCH];
        int ne, w = xt - 6 - xs, lit = (int)(au_progress(ends, &ne) * (float)w + 0.5f);
        cv_rect(xs, 5, w, 1, C_LINE);
        if (lit > 0)
            cv_rect(xs, 4, lit, 3, C_AMB);
        for (i = 0; i < ne; i++) {
            int x = xs + (int)(ends[i] * (float)w + 0.5f);
            if (x > xs && x < xs + w - 1)
                cv_rect(x, 3, 1, 5, x < xs + lit ? C_BG : C_GRAY);
        }
    } else if (xt - 6 > xs)
        cv_rect(xs, 5, xt - 6 - xs, 1, C_LINE);
    cv_text(xt, 0, &FONT_XS, name, C_HI);
    for (i = 0; i < page_count(); i++) {
        int cur = page_at(i) == ui.page, group = PAGE_BTN[page_at(i)] == PAGE_BTN[ui.page];
        cv_rect(xd + i * 5, cur ? 2 : 3, 3, cur ? 7 : 5, cur ? C_HI : group ? C_GRAY : C_LINE);
    }
}

static void draw_knobs(uint32_t now)
{
    char t[16];
    int32_t i;
    int page = ui.page;
    cv_begin(240, 60, C_BG);
    draw_rule(now);
    for (i = 0; i < 4; i++) {
        int32_t x = 6 + i * 59, w = 52, pos, span;
        int lit = ui.turned_at[i] && now - ui.turned_at[i] < 600u;
        const char *name = knob_name(page, (int)i);
        int m;
        uint16_t vc;
        if (!name[0])
            continue;
        knob_shown(page, (int)i, t, &pos, &span);
        m = pend_knob(page, (int)i);
        vc = m && is_number(t) ? pend_col(m) : lit ? C_FG : C_HI;
        cv_text(x, 14, &FONT_XS, name, lit ? C_FG : C_GRAY);
        if (m && !is_number(t) && !blink_on(now))   /* (a word waiting: blinking) */
            ;
        else if (text_w(&FONT_B, t) <= w)    /* (a long name: the narrower; longer still, smaller: ANSWER 1/2) */
            cv_text(x, 29, &FONT_B, t, vc);
        else if (text_w(&FONT_S, t) <= w || text_w(&FONT_XS, t) <= w)
            cv_text(x, 29, text_w(&FONT_S, t) <= w ? &FONT_S : &FONT_XS, t, vc);
        else
            cv_text(x, 32, &FONT_T, t, vc);
        cv_rect(x, 51, w, 2, C_LINE);
        if (span > 0) {                      /* the value: a run of hues, from the knob's own */
            int32_t len = w * pos / span, j;
            for (j = 0; j < len; j += 4)
                cv_rect(x + j, 51, len - j < 4 ? len - j : 4, 2,
                        lit ? C_FG : mark_col(LANE_HUE[i] + hue.shift + j * 12, hue.sat, 255));
        }
    }
    cv_blit(0, 180);
}

static void draw(void);
/* ------------------------------------------------------------ the voice bank over USB --- */
static uint32_t vox_usb_len;
static int vox_usb_rc = -1;              /* what the last command answered (the host's vox_usb_rc) */
static int vox_usb_fetch(uint32_t off, uint8_t *dst, uint32_t n)   /* vox_store's: from the computer, the screen
                                                                     * showing how far (a tenth at a time) */
{
    char t[8];
    uint32_t a = off * 10u / vox_usb_len, b = (off + n) * 10u / vox_usb_len;
    if (plat_host_read(off, dst, n))
        return -1;
    if (a != b) {
        uint32_t k = b >= 10u ? (t[0] = '1', t[1] = '0', t[2] = '0', 3u) : b ? (t[0] = (char)('0' + b), t[1] = '0', 2u)
                                                                          : (t[0] = '0', 1u);
        t[k] = '%';
        t[k + 1u] = 0;
        app_say("VOICES", t);
        draw();
    }
    return 0;
}
void app_usb_cmd(const uint8_t *d, uint32_t n)   /* a frame in the update's framing: d[2] its command, its body d + 6 */
{
    uint8_t ok[8];
    uint32_t crc;
    int rc;
    if (n < 15u || d[2] != VOX_CMD)
        return;
    vox_usb_len = d[6] | d[7] << 8 | d[8] << 16 | (uint32_t)d[9] << 24;
    crc = d[10] | d[11] << 8 | d[12] << 16 | (uint32_t)d[13] << 24;
    if (!ps_playing() && vox_usb_len > VOX_HEAD && vox_usb_len <= VOX_END - VOX_BASE) {
        app_say("VOICES", "0%");
        draw();
    }
    rc = vox_store(vox_usb_len, crc, vox_usb_fetch);
    vox_usb_rc = rc;
    plat_host_read(rc ? 0xCF000000u | (uint32_t)rc : 0xC0000000u, ok, sizeof ok);   /* (told: fm1_backup's serve) */
    if (!rc) {
        char t[12];
        int c = vox_n();
        t[0] = (char)('0' + c / 10);
        t[c >= 10 ? 1 : 0] = (char)('0' + c % 10);
        str_put(t + (c >= 10 ? 2 : 1), sizeof t - 2u, " CLIPS");
        app_say("VOICES", t);
    } else
        app_say(rc == 10 ? "STOP FIRST" : rc == 11 ? "TOO BIG" : "NO VOICES", rc == 10 || rc == 11 ? "VOICES KEPT" : "");
}

static void draw(void)
{
    uint32_t now = plat_ms();
    draw_header(now);
    if (ui.au_show)
        draw_grid();
    else if (ui.page == PG_MIX)
        draw_mix(now);
    else if (grid_mode())
        draw_grid();
    else
        draw_lanes(now);
    draw_knobs(now);
}

/* the logo: the rhino-tiger's face behind (face.h: its bands of colour turning outward, a band a sixteenth at the
 * tempo, each step landing quick and settling; its eyes gold, its whiskers white; the rest dimmer once the characters are on), 癒
 * over 犀 over 虎 on it (logo.h: LOGO_NCH of them, LOGO_PX square, their edges smooth, a ring of the ground's colour
 * round them, a rainbow downwards over all three: magenta to acid green; 癒: to heal, at ease, as chill music is), and
 * between them two bands, CHILL and RHINOTIGER in them. At boot they come one by one, LOGO_STEP ms apart (the face
 * alone, then the characters on it, then the bands), and all of them stay LOGO_HOLD ms. Drawn in two parts (the canvas
 * holds 240 x 144): rows 0..103, 104..239 (each band whole in one of them) */
#define LOGO_X (120 - LOGO_PX / 2)
#define LOGO_GAP 14                      /* between the characters (a band across it) */
#define LOGO_Y(ch) ((240 - LOGO_NCH * LOGO_PX - (LOGO_NCH - 1) * LOGO_GAP) / 2 + (ch) * (LOGO_PX + LOGO_GAP))
#define LOGO_BAND_H 22                   /* a band's rows (a rainbow's edge of 2 above and below) */
#define LOGO_BAND(k) (LOGO_Y(k) + LOGO_PX + LOGO_GAP / 2 - LOGO_BAND_H / 2)   /* band k's top: under character k */
#define LOGO_PART 104                    /* the drawing's second part begins (its first: 0..103) */
enum { LOGO_FACE = 1, LOGO_CHARS = 2, LOGO_NAME = 4, LOGO_ALL = 7 };
static const char *const LOGO_TEXT[LOGO_NCH - 1] = {"CHILL", "RHINOTIGER"};   /* the bands': ChillRhinoTiger */
#define LOGO_STEP 500u
#define LOGO_HOLD 1400u
static void cv_mix(int32_t x, int32_t y, uint16_t c, uint32_t a)   /* c over what is there, a of 15 */
{
    uint32_t i, o, r, g, b;
    y += cv_oy;
    if (!a || (uint32_t)x >= cv_w || y < cv_y0 || y >= cv_y1)
        return;
    i = (uint32_t)y * cv_w + (uint32_t)x;
    o = swap16(cv_px[i]);
    r = ((o >> 11) * (15u - a) + (uint32_t)(c >> 11) * a) / 15u;
    g = (((o >> 5) & 63u) * (15u - a) + ((uint32_t)(c >> 5) & 63u) * a) / 15u;
    b = ((o & 31u) * (15u - a) + ((uint32_t)c & 31u) * a) / 15u;
    cv_px[i] = swap16(r << 11 | g << 5 | b);
}
static int32_t logo_text_w(const felucca_font_t *f)   /* the bands' widest text in f */
{
    int32_t k, w = 0;
    for (k = 0; k < LOGO_NCH - 1; k++)
        if ((int32_t)text_w(f, LOGO_TEXT[k]) > w)
            w = (int32_t)text_w(f, LOGO_TEXT[k]);
    return w;
}
static const felucca_font_t *logo_font(void)   /* the bands' text: the largest face both fit in (232 px) */
{
    return logo_text_w(&FONT_M) <= 232 ? &FONT_M : &FONT_B;
}
static void draw_logo(uint32_t layers, uint32_t ms)   /* ms: since the logo began */
{
    static const int32_t PART[3] = {0, LOGO_PART, 240};
    static uint16_t lut[256];
    int32_t pt, y, x;
    if (layers & LOGO_FACE) {                /* the face's colours now: a band's hue, less the flow; its levels */
        uint32_t e16 = ms * ps_bpm() * 4u, n = e16 / 60000u;   /* (sixteenths gone by, and how far into this one) */
        float f = (float)(e16 % 60000u) / 60000.0f, e = 1.0f - (1.0f - f) * (1.0f - f) * (1.0f - f);
        int32_t flow = (int32_t)(((float)(n % FACE_TURN) + e) * (float)HUE_FULL / (float)FACE_TURN);
        int32_t dim = layers & LOGO_CHARS ? 13 : 17, b, l;
        for (b = 0; b < 16; b++)
            for (l = 0; l < 16; l++) {
                uint16_t c = b == 15 ? hsv(HUE_GOLD, 200, l * 17)   /* (the eyes: never dimmed) */
                           : b == 14 ? hsv(0, 0, l * dim)
                           : hsv(HUE_MAGENTA + b * HUE_FULL / FACE_TURN - flow, 225, l * dim);
                if (light)                   /* light: the face's lightness turned over; the eyes as they are (gold, the
                                              * pupils dark); the whiskers a softer grey (black: too heavy on paper) */
                    c = b == 15 ? (l ? c : RGB(48, 28, 8)) : b == 14 ? lt(hsv(0, 0, l * dim * 2 / 3)) : lt(c);
                lut[b << 4 | l] = !l && !(light && b == 15) ? C_BG : c;
            }
    }
    for (pt = 0; pt < 2; pt++) {
        int32_t y0 = PART[pt], h = PART[pt + 1] - y0;
        cv_begin(240, (uint32_t)h, C_BG);
        if (layers & LOGO_FACE)
            for (y = 0; y < h; y++) {
                const uint8_t *row = FACE + (uint32_t)(y0 + y) * FACE_W;
                for (x = 0; x < 240; x++)
                    if (row[x])
                        cv_pset(x, y, lut[row[x]]);
            }
        if (layers & LOGO_CHARS) {           /* the characters: their ring, then them, over what is there */
            uint32_t i = 0, n = 0, v = 0, p, row = 0xFFFFFFFFu;
            uint16_t col = 0;
            for (p = 0; p < LOGO_NCH * LOGO_PX * LOGO_PX; p++) {
                uint32_t c2, q, dy, dx;
                int32_t sy;
                if (!n) {
                    v = LOGO_RLE[i];
                    n = LOGO_RLE[i + 1];
                    i += 2;
                }
                n--;
                if (!v)
                    continue;
                c2 = p / (LOGO_PX * LOGO_PX);
                q = p % (LOGO_PX * LOGO_PX);
                dy = q / LOGO_PX;
                dx = q % LOGO_PX;
                sy = LOGO_Y((int32_t)c2) + (int32_t)dy - y0;
                if (sy < 0 || sy >= h)
                    continue;
                if (c2 * LOGO_PX + dy != row) {   /* a row's hue */
                    row = c2 * LOGO_PX + dy;
                    col = mark_col(HUE_MAGENTA - (int32_t)row * (HUE_MAGENTA - HUE_ACID) / (LOGO_NCH * LOGO_PX), 230, 255);
                }
                cv_mix(LOGO_X + (int32_t)dx, sy, C_BG, v & 15u);   /* (their ring: the ground's) */
                cv_mix(LOGO_X + (int32_t)dx, sy, col, v >> 4);
            }
        }
        if (layers & LOGO_NAME) {            /* the bands: the ground's colour, a rainbow's edge above and below, the
                                              * name in them (each whole in one part: logo_fit) */
            const felucca_font_t *nf = logo_font();
            int32_t k;
            for (k = 0; k < LOGO_NCH - 1; k++) {
                int32_t by = LOGO_BAND(k) - y0, tw = (int32_t)text_w(nf, LOGO_TEXT[k]);
                if (by < 0 || by + LOGO_BAND_H > h)
                    continue;
                cv_rect(0, by, 240, LOGO_BAND_H, C_BG);
                for (x = 0; x < 240; x += 4) {
                    uint16_t c = mark_col(HUE_MAGENTA - x * 4, 230, 255);
                    cv_rect(x, by, 4, 2, c);
                    cv_rect(x, by + LOGO_BAND_H - 2, 4, 2, c);
                }
                text_rainbow((240 - tw) / 2, by + (LOGO_BAND_H - (int32_t)nf->h) / 2 + 1, nf, LOGO_TEXT[k], HUE_MAGENTA,
                             -64, 200, 255);   /* (+1: capitals only, the descenders' room under them left empty) */
            }
        }
        cv_blit(0, (uint32_t)y0);
    }
}

#ifdef APP_SPLASH
static uint8_t splashed;                 /* the device's splash showed the face already (through the boot's waits) */
void app_splash(void)
{
    if (plat_store_load(OBJ_SETTINGS, &set, sizeof set) <= 0 || (set.flags & ~(SET_MIDI | SET_CHILL)) != 0u)
        settings_defaults();
    boot_world();                        /* (the boot's mode, not the saved: its scheme from the first, THEME as saved;
                                          * app_init reads them again) */
    light = (uint8_t)mode_chill();
    draw_logo(LOGO_FACE, 0);
    splashed = 1;
}
#endif

void app_ui_init(void)
{
    uint32_t skip = 0;
    theme_apply();                           /* (after base's own screens: app_panic left the dark palette) */
#ifdef APP_SPLASH
    if (splashed) {                          /* the face stood through the boot (half a second or more): on with the next */
        splashed = 0;
        skip = LOGO_STEP;
    }
#endif
    ui.logo_layers = skip ? LOGO_FACE | LOGO_CHARS : LOGO_FACE;
    draw_logo(ui.logo_layers, skip);         /* (the host: no splash, the face first here) */
    ui.logo_at = plat_ms() - skip;
    ui.last_draw = plat_ms();
    ui.logo_until = ui.logo_at + 2u * LOGO_STEP + LOGO_HOLD;
    ui.thrown_type = -1;
    ui.redraw = 1;
}

void app_frame(void)
{
    uint32_t now = plat_ms();
#ifdef PLAT_HOST
    if (host_jitter)
        host_skew ^= 1u;
#endif
    input();
    knobs_glide();
    mode_frame();
    au_tick();
    au_see();
    ann_tick(now);
    marks_update();
    hue_update();
    if (ui.msg_until && now >= ui.msg_until) {
        ui.msg_until = 0;
        ui.redraw = 1;
    }
    {   /* lighter, or not: shown at once (LIGHTER under the lanes, GLOBAL's K3) */
        static uint32_t shown;
        uint32_t st = shed_n << 2 | (uint32_t)plat_cpu2_on() << 1 | (uint32_t)ps_shedding();   /* (and one core: 1 CORE) */
        if (st != shown) {
            shown = st;
            ui.redraw = 1;
        }
    }
    if (now - cpu_peak_at >= 3000u) {    /* CPU's peak: the last 3 seconds' */
        cpu_peak_at = now;
        cpu_peak_shown = cpu_peak;
        cpu_peak = 0;
        if (ui.page == PG_GLOBAL)
            ui.redraw = 1;
    }
    if (ui.world_until && now >= ui.world_until) {
        ui.world_until = 0;
        ui.redraw = 1;
    }
    uint32_t shed = shed_at;             /* (the interrupt sets it, maybe after this frame began: ages as signed) */
    if (shed && (int32_t)(plat_ms() - shed) > 8000) {   /* lighter no more */
        if (shed_at == shed) {
            shed_at = 0;
            ps_shed(0);
        }
    }
    if (ui.logo_until) {                     /* the logo, a moment more: its layers one by one */
        if ((int32_t)(now - ui.logo_until) < 0) {
            uint32_t el = now - ui.logo_at,
                     want = el >= 2u * LOGO_STEP ? LOGO_ALL : el >= LOGO_STEP ? LOGO_FACE | LOGO_CHARS : LOGO_FACE;
            if (want != ui.logo_layers || now - ui.last_draw >= 33u) {   /* (its colours turning: ~30 a second) */
                ui.logo_layers = (uint8_t)want;
                ui.last_draw = now;
                draw_logo(want, el);
            }
            return;
        }
        ui.logo_until = 0;
        boot_hold = 0;                       /* the logo whole and gone: resting, PLAY to play */
        lcd_fill(0, 0, 240, 240, C_BG);
        ui.redraw = 1;
    }
    if (ui.redraw || now - ui.last_draw >= 33u) {   /* the lanes move: about 30 frames a second */
        ui.redraw = 0;
        ui.last_draw = now;
        draw();
    }
}

#ifdef PLAT_HOST
static int host_ink(int x0, int y0, int w, int h)   /* the canvas's box: 0 empty, 1 ink, 5 ink in a pending colour */
{
    int x, y, m, r = 0;
    for (y = y0; y < y0 + h; y++)
        for (x = x0; x < x0 + w && x < (int)cv_w; x++) {
            uint16_t c = cv_px[y * (int)cv_w + x];
            if (c == swap16(C_BG))
                continue;
            r |= 1;
            for (m = 1; m <= 100; m++)
                if (c == swap16(pend_col(m)))
                    r |= 4;
        }
    return r;
}
/* a value as drawn, in both halves of a blink: 1 ink in the first, 2 ink in the second, 4 a pending colour in either;
 * what: 0..3 a knob's value, 4 the header's name, 5 the message's second part, 6 the bass's shape or a part's type
 * over the knobs */
static int host_look(int what)
{
    uint32_t t0 = plat_ms() / 400u * 400u;
    int h, r = 0;
    for (h = 0; h < 2; h++) {
        uint32_t now = t0 + (h ? 390u : 10u);
        int i = 0;
        if (what < 4) {
            draw_knobs(now);
            i = host_ink(6 + what * 59, 31, 52, 16);
        } else if (what == 6) {
            draw_knobs(now);
            i = host_ink(6, 0, 40, 4);
        } else if (what == 4 && now >= ui.msg_until) {
            draw_header(now);
            i = host_ink(10, 9, 110, 14);
        } else if (what == 5 && now < ui.msg_until) {
            int big = 18 + text_w(&FONT_B, ui.msg[0]) + text_w(&FONT_B, ui.msg[1]) <= (plat_battery() >= 0 ? 216 : 230);
            const felucca_font_t *f = big ? &FONT_B : &FONT_XS;
            draw_header(now);
            i = host_ink(10 + text_w(f, ui.msg[0]) + 8, big ? 9 : 10, 60, big ? 14 : 8);
        }
        r |= (i & 1) << h | (i & 4);
    }
    draw();
    return r;
}
int app_expect(const char *what, int *got)
{
    if (!strncmp(what, "pend_k", 6) && what[6] >= '1' && what[6] <= '4' && !what[7])
        *got = pend_knob(ui.page, what[6] - '1');
    else if (!strncmp(what, "look_k", 6) && what[6] >= '1' && what[6] <= '4' && !what[7])
        *got = host_look(what[6] - '1');
    else if (!strcmp(what, "look_name"))
        *got = host_look(4);
    else if (!strcmp(what, "look_msg"))
        *got = host_look(5);
    else if (!strcmp(what, "look_rule"))
        *got = host_look(6);
    else if (!strcmp(what, "world"))
        *got = ps_world_now();
    else if (!strcmp(what, "pend_world"))    /* a value set, not yet the music's: 0 none, else 1 (a word) .. 100 */
        *got = pend_world();
    else if (!strcmp(what, "head_bpm"))
        *got = head_bpm();
    else if (!strcmp(what, "pend_bpm"))
        *got = pend_bpm();
    else if (!strcmp(what, "pend_knob")) {   /* (the page's largest) */
        int k, m;
        for (*got = 0, k = 0; k < 4; k++)
            if ((m = pend_knob(ui.page, k)) > *got)
                *got = m;
    } else if (!strcmp(what, "shown_tempo") || !strcmp(what, "shown_root")) {   /* GROOVE's K1, K2 as the screen says */
        char t[16];                          /* them (the root: its pitch class, 0 C .. 11 B) */
        int32_t pos, span;
        int k = what[6] == 'r', n;
        knob_shown(PG_GROOVE, k, t, &pos, &span);
        if (!k)
            *got = atoi(t);
        else
            for (*got = -1, n = 0; n < 12; n++) {
                char u[16];
                note_text(n, u);
                if (!strcmp(t, u))
                    *got = n;
            }
    } else if (!strcmp(what, "pend_shape"))
        *got = pend_shape();
    else if (!strcmp(what, "pend_kit"))
        *got = pend_kit();
    else if (!strcmp(what, "contrast_pend")) {   /* the least contrast to the ground (x10) of its colours */
        uint32_t c, least = 1000u;
        int m;
        for (m = 1; m <= 100; m++)
            if ((c = contrast10(pend_col(m), C_BG)) < least)
                least = c;
        *got = (int)least;
    }
    else if (!strcmp(what, "page"))          /* 0 MAIN .. 8 EVENTS, 9 ATMOS, 10 LINE .. 13 LINE 2 SOUND, 14 MIX, 15 ECHO, 16 GLOBAL, 17 WOOD (PG_*) */
        *got = ui.page;
    else if (!strcmp(what, "bar"))           /* bars since PLAY */
        *got = ps_bar();
    else if (!strcmp(what, "playing"))
        *got = ps_playing();
    else if (!strcmp(what, "held"))          /* the boot's logo: the engine held, silent */
        *got = boot_hold;
    else if (!strcmp(what, "dirty"))
        *got = set_dirty;
    else if (!strcmp(what, "section"))       /* 0 the groove, 1 a break, 2 a build */
        *got = ps_section();
    else if (!strcmp(what, "sec_bar"))       /* the section's bar, from 0 (the groove's: its phrase's, 0..7) */
        *got = ps_ui.sec_bar;
    else if (!strcmp(what, "drops"))
        *got = ps_ui.drops;
    else if (!strcmp(what, "colour"))        /* the bass's colour, 0..3 */
        *got = ps_colour_now();
    else if (!strcmp(what, "line_type"))     /* the line's type, 0.. (ps_ntypes) */
        *got = ps_type_now(PART_LINE);
    else if (!strcmp(what, "line_ntypes"))   /* how many types the line has now (PSY's 9, CHILL's 11); LINE 2's */
        *got = ps_ntypes(PART_LINE);
    else if (!strcmp(what, "lb_ntypes"))
        *got = ps_line_b_ntypes();
    else if (!strcmp(what, "line_hz_reset"))   /* (a script's: the winds' measures from now; 0) */
        *got = ps_host_wind(0);
    else if (!strcmp(what, "line_hz_min") || !strcmp(what, "lb_hz_min"))   /* A's, B's lowest wind note, Hz */
        *got = ps_host_wind(what[1] == 'b' ? 2 : 1);
    else if (!strcmp(what, "line_notes") || !strcmp(what, "lb_wind_notes"))   /* and how many */
        *got = ps_host_wind(what[1] == 'b' ? 4 : 3);
    else if (!strcmp(what, "line_gate_max")) /* A's longest wind note, tenths of a step */
        *got = ps_host_wind(5);
    else if (!strcmp(what, "line_style"))    /* LINE SEQ's ALGORITHM: 0 AUTO, 1 SPARSE, 2 RIFF */
        *got = ps_line_style_now();
    else if (!strcmp(what, "line_riff"))     /* the line a riff now */
        *got = ps_stat(20);
    else if (!strcmp(what, "style_now"))     /* the line's style now (AUTO's chosen: 1 SPARSE, 2 RIFF) */
        *got = ps_stat(23);
    else if (!strcmp(what, "riff_holds"))    /* the riff's held notes (whether it plays or not) */
        *got = ps_stat(24);
    else if (!strcmp(what, "riff_jumps"))    /* the riff's steps on jumping off the pedal (whether it plays or not) */
        *got = ps_stat(21);
    else if (!strcmp(what, "riff_doubles"))  /* its steps on doubled, 32nds */
        *got = ps_stat(22);
    else if (!strcmp(what, "lb_type"))       /* the line's second voice's (LINE 2's ALGORITHM) */
        *got = ps_line_b_type_now();
    else if (!strcmp(what, "lb_on"))         /* its steps on now, of the 32 */
        *got = ps_stat(15);
    else if (!strcmp(what, "lb_mode"))       /* its way now (AUTO's chosen: 0 OFF, 2 FILL, 3 ANSWER 1/2, 4 ANSWER 1, 5 ANSWER 2, 6 ANSWER 4, 7 CANON) */
        *got = ps_stat(16);
    else if (!strcmp(what, "lb_notes"))      /* its notes so far */
        *got = ps_stat(17);
    else if (!strcmp(what, "lb_both"))       /* the steps both voices sound on now */
        *got = ps_stat(18);
    else if (!strcmp(what, "la_on"))         /* the line's first voice's steps on now, as the second's way lets them */
        *got = ps_stat(19);
    else if (!strcmp(what, "events_type"))   /* the events' type, 0.. (ps_ntypes) */
        *got = ps_type_now(PART_EVENTS);
    else if (!strcmp(what, "atmos_type"))    /* the atmos's type, 0.. (ps_ntypes) */
        *got = ps_type_now(PART_ATMOS);
    else if (!strcmp(what, "perc_type"))     /* the percussion's type, 0.. (ps_ntypes) */
        *got = ps_type_now(PART_PERC);
    else if (!strcmp(what, "kick_type"))     /* the kick's type, 0.. (ps_ntypes) */
        *got = ps_type_now(PART_KICK);
    else if (!strcmp(what, "rhythm"))        /* the black key held whose rhythm leads (-1: none) */
        *got = ps_rhythm();
    else if (!strcmp(what, "throws"))        /* the keys' throws so far */
        *got = (int)ps_ui.hits[HIT_THROW];
    else if (!strcmp(what, "auto"))          /* breaks on their own (BREAKS above 0) */
        *got = set.par[P_BREAKS] > 0;
    else if (!strcmp(what, "build"))         /* the latest build's kind (PS_BUILD_*; 0 none yet) */
        *got = ps_ui.build_kind;
    else if (!strcmp(what, "shape"))         /* the bass's shape held (GROOVE's ALGORITHM; 0 AUTO) */
        *got = ps_bass_shape_now();
    else if (!strcmp(what, "echo_kind"))     /* the echo's kind (ECHO's ALGORITHM) */
        *got = ps_echo_kind_now();
    else if (!strcmp(what, "buildset"))      /* the type BUILD's K1 chose (0 AUTO) */
        *got = ps_build_kind_now();
    else if (!strcmp(what, "end"))           /* the latest build's ending (PS_END_*; 0 none yet) */
        *got = ps_ui.build_end;
    else if (!strcmp(what, "endset"))        /* the ending BUILD's K2 chose (0 AUTO) */
        *got = ps_build_end_now();
    else if (!strcmp(what, "take"))          /* the throws in the keys' loop */
        *got = ps_take();
    else if (!strcmp(what, "rec"))           /* REC: 0, 1 armed (the next bar), 2 taking */
        *got = ps_rec_state();
    else if (!strcmp(what, "autoplay"))      /* AUTO PLAY on */
        *got = au.on;
    else if (!strcmp(what, "chapter"))       /* its chapter, 0.. */
        *got = au.cur;
    else if (!strcmp(what, "auto_len"))      /* AUTO PLAY's minutes as the settings keep them, 0..3 */
        *got = set.auto_len;
    else if (!strcmp(what, "chapters"))
        *got = au.nch;
    else if (!strcmp(what, "hd_fx"))         /* its hands: its effects, its parts out, its throws so far */
        *got = ps_stat(9);
    else if (!strcmp(what, "hd_out"))
        *got = ps_stat(10);
    else if (!strcmp(what, "hd_throws"))
        *got = ps_stat(12);
    else if (!strcmp(what, "hd_do"))         /* half time (1), a fill (2), a gap (4) of its */
        *got = ps_stat(11);
    else if (!strcmp(what, "keys_lit"))      /* the keys lit, 1 << 0..26 */
        *got = (int)ui.klit;
    else if (!strcmp(what, "au_show"))       /* AUTO PLAY's effects on the screen */
        *got = ui.au_show;
    else if (!strcmp(what, "au_flips"))      /* ... and how many times that has switched */
        *got = (int)ui.au_flips;
    else if (!strcmp(what, "atm_ride"))      /* its ride of the atmos's level, x100 (100: none) */
        *got = ps_stat(14);
    else if (!strcmp(what, "perform"))
        *got = set.auto_perf;
    else if (!strcmp(what, "au_lo") || !strcmp(what, "au_hi")) {   /* its chapters' slowest, fastest tempo */
        uint32_t i;
        float lo = 1e9f, hi = 0.0f;
        for (i = 0; i < au.nch; i++) {
            lo = fm_minf(lo, au.ch[i].bpm);
            hi = fm_maxf(hi, au.ch[i].bpm);
        }
        *got = (int)((what[3] == 'l' ? lo : hi) + 0.5f);
    } else if (!strcmp(what, "au_min"))        /* its minutes */
        *got = (int)(au.total + au.min);
    else if (!strcmp(what, "root"))
        *got = ps_root();
    else if (!strcmp(what, "mode"))          /* MODE: 0 PSY, 1 CHILL */
        *got = mode_chill();
    else if (!strcmp(what, "wglide"))        /* the tempo gliding from a chill world to another */
        *got = ps_host_wglide();
    else if (!strcmp(what, "route_ok")) {    /* every chill world once in the route */
        int i, k, n;
        for (*got = 1, i = PS_WORLD_CHILL0; i < PS_NWORLD; i++) {
            for (n = k = 0; k < PS_NROUTE; k++)
                n += ps_route_world(k) == i;
            *got = *got && n == 1 && ps_route_world(ps_route_at(i)) == i;
        }
    } else if (!strcmp(what, "name_room")) { /* the least room between a world's name and the tempo, px (the battery
                                              * there, three digits) */
        int i, room;
        for (*got = 1000, i = 0; i < PS_NWORLD; i++) {
            room = 216 - (int)text_w(&FONT_B, "120") - 14 - (10 + (int)text_w(&FONT_B, ps_world_name(i)));
            if (room < *got)
                *got = room;
        }
    } else if (!strcmp(what, "au_nch"))      /* AUTO PLAY's plan: how many chapters, chapter N's world, the peak's */
        *got = au.nch;
    else if (!strncmp(what, "au_ch", 5) && what[5] >= '0' && what[5] <= '9')
        *got = au.ch[atoi(what + 5) % AU_NCH].world;
    else if (!strcmp(what, "au_peak")) {
        int i;
        for (*got = -1, i = 0; i < au.nch; i++)
            if (au.ch[i].peak)
                *got = au.ch[i].world;
    }
    else if (!strcmp(what, "setworld"))      /* the world as the settings keep it */
        *got = set.world;
    else if (!strcmp(what, "lines"))         /* the line's notes so far */
        *got = (int)ps_ui.hits[HIT_LINE];
    else if (!strcmp(what, "gap"))           /* GAP: 1 its beat silent now, 2 cued */
        *got = ps_stat(8) & 3;
    else if (!strcmp(what, "half"))          /* HALF held (the engine's) */
        *got = ps_stat(8) >> 2 & 1;
    else if (!strcmp(what, "tempo_pos") || !strcmp(what, "tempo_span")) {   /* TEMPO's ring (GROOVE's K1) */
        char t[16];
        int32_t pos, span;
        knob_value(PG_GROOVE, 0, t, &pos, &span);
        *got = what[6] == 'p' ? pos : span;
    } else if (!strcmp(what, "fx_chill"))
        *got = ps_fx_chill();
    else if (!strcmp(what, "pan_pos"))
        *got = ps_fx_pan();
    else if (!strcmp(what, "phaser_on"))
        *got = ps_fx_phaser();
    else if (!strcmp(what, "gate_on"))
        *got = ps_fx_gate();
    else if (!strcmp(what, "fx_cur"))
        *got = ps_fx_cur();
    else if (!strcmp(what, "fx_rate"))
        *got = ps_fx_rate();
    else if (!strcmp(what, "beat_tick"))
        *got = ps_beat_tick();
    else if (!strcmp(what, "step_max"))     /* (the output's largest step from one frame to the next, x10000) */
        *got = ps_host_step(0);
    else if (!strcmp(what, "rhythm_332"))   /* (the rhythm held is named 3/32: CHILL's on 1/8T's key) */
        *got = !strcmp(ps_rhythm_name(ps_rhythm()), "3/32");
    else if (!strcmp(what, "glide"))        /* (SAVE's glide going on) */
        *got = kg.on;
    else if (!strcmp(what, "glide_hit"))    /* (its stepped knobs came in on its last tick: a bar's first) */
        *got = ps_host_at_tick() == (int)kg.t1 && kg.t1 % (PS_TPB * 4u) == 0u;
    else if (!strcmp(what, "crush_bits") || !strcmp(what, "crush_hold"))   /* FEEDBACK over 100's crusher (0: off) */
        *got = ps_host_crush(what[6] == 'h');
    else if (!strcmp(what, "echo_peak"))     /* the echo loop's highest since "echopeak reset", x100 */
        *got = ps_host_echo_peak(0);
    else if (!strcmp(what, "builds"))        /* builds since "builds reset", and of them: */
        *got = ps_host_build(1);
    else if (!strcmp(what, "build_dubs"))
        *got = ps_host_build(2);
    else if (!strcmp(what, "build_strips"))
        *got = ps_host_build(3);
    else if (!strcmp(what, "build_heavy"))
        *got = ps_host_build(4);
    else if (!strcmp(what, "build_loud"))    /* ending in RUSH or VOID */
        *got = ps_host_build(5);
    else if (!strcmp(what, "build_fav"))     /* DUB, STRIP, FILTER or HALF */
        *got = ps_host_build(6);
    else if (!strcmp(what, "build_events"))  /* events begun in them */
        *got = ps_host_build(7);
    else if (!strcmp(what, "throws_echo"))   /* claps thrown into the echo */
        *got = ps_host_build(8);
    else if (!strcmp(what, "splashes"))      /* the spring's */
        *got = ps_host_build(9);
    else if (!strcmp(what, "strip"))         /* STRIP's parts out now, 1 << PART_* */
        *got = ps_host_build(10);
    else if (!strcmp(what, "riser_g"))       /* the riser's level now, x1000 */
        *got = ps_host_build(11);
    else if (!strcmp(what, "riser_hz"))
        *got = ps_host_build(12);
    else if (!strcmp(what, "crash_lv"))      /* the last drop's crash's level, x100 */
        *got = ps_host_build(13);
    else if (!strcmp(what, "echo_shift"))    /* the echo's time moved since "builds reset", frames */
        *got = ps_host_build(14);
    else if (!strcmp(what, "echo_fb"))      /* (the echo's feedback as the last block had it, x100) */
        *got = ps_host_fb();
    else if (!strcmp(what, "panic")) {      /* (a script's: app_panic, as base calls it before its own screens; 1) */
        app_panic();
        *got = 1;
    } else if (!strcmp(what, "sys_dark")) {   /* (the palette now the theme's dark one: base's screens read) */
        uint16_t now[5];
        uint32_t k;
        for (k = 0; k < 5u; k++)
            now[k] = pal[k];
        palette_set(THEME[set.theme % NTHEME].pal);
        *got = 1;
        for (k = 0; k < 5u; k++) {
            *got &= now[k] == pal[k];
            pal[k] = now[k];
        }
    } else if (!strcmp(what, "voice_rate"))   /* (the repeat playing, or the last: its rate as its last block ended) */
        *got = ps_host_vrate();
    else if (!strcmp(what, "mode_flip")) {   /* (a script's: MODE turned at once, as the knob does; 1) */
        mode_set(!mode_chill());
        *got = 1;
    } else if (!strcmp(what, "step_reset"))   /* (a script's: that measure from now; 0) */
        *got = ps_host_step(1) * 0;
    else if (!strcmp(what, "spring_env"))
        *got = ps_spring_env();
    else if (!strcmp(what, "overload")) {   /* (a script's: the render as if over its time, lighter for 8 s; 1) */
        app_overload();
        *got = 1;
    } else if (!strcmp(what, "lighter"))
        *got = ps_shedding();
    else if (!strcmp(what, "fx_slice"))
        *got = ps_fx_slice();
    else if (!strcmp(what, "echo_d"))
        *got = ps_echo_d();
    else if (!strcmp(what, "echo_fit"))
        *got = ps_echo_fit();
    else if (!strcmp(what, "logo_chill"))   /* the first band says CHILL */
        *got = !strcmp(LOGO_TEXT[0], "CHILL");
    else if (!strcmp(what, "logo_name_w"))  /* (the bands' widest text) */
        *got = (int)logo_text_w(logo_font());
    else if (!strcmp(what, "logo_nch"))
        *got = LOGO_NCH;
    else if (!strcmp(what, "logo_fit")) {   /* the characters on the screen; each band whole in one of the two parts */
        int k;
        *got = LOGO_Y(0) >= 0 && LOGO_Y(LOGO_NCH - 1) + LOGO_PX <= 240;
        for (k = 0; k < LOGO_NCH - 1; k++)
            *got &= LOGO_BAND(k) >= 0 && LOGO_BAND(k) + LOGO_BAND_H <= 240
                 && (LOGO_BAND(k) + LOGO_BAND_H <= LOGO_PART || LOGO_BAND(k) >= LOGO_PART);
    }
    else if (!strcmp(what, "scheme"))
        *got = light;
    else if (!strcmp(what, "contrast_text") || !strcmp(what, "contrast_gfx")) {   /* the least contrast to the ground
        * (x10) of what this THEME draws: text (its steps GRAY, AMB, HI, the accent; txt_col's hues, a break's paler
        * too) or marks (DIM; mark_col's hues from 150) */
        const theme_t *th = &THEME[set.theme % NTHEME];
        int tx = what[9] == 't', i, k, sat;
        uint32_t m = tx ? contrast10(C_GRAY, C_BG) : contrast10(C_DIM, C_BG), c;
        if (tx) {
            m = (c = contrast10(C_AMB, C_BG)) < m ? c : m;
            m = (c = contrast10(C_HI, C_BG)) < m ? c : m;
            m = (c = contrast10(C_FG, C_BG)) < m ? c : m;
        }
        for (i = 0; i < 36; i++)
            for (k = 0; k < 2; k++) {
                int32_t h = i * HUE_FULL / 36;
                sat = k ? th->brk : 225;
                c = tx ? contrast10(txt_col(h, sat, 190, 190 * 120 / 255), C_BG) : contrast10(mark_col(h, sat, 150), C_BG);
                m = c < m ? c : m;
                c = tx ? contrast10(txt_col(h, sat, 255, 120), C_BG) : contrast10(mark_col(h, sat, 255), C_BG);
                m = c < m ? c : m;
            }
        *got = (int)m;
    } else if (!strcmp(what, "fit"))           /* the buffers at the tempo now: 1 the echo's, 2 the effects' */
        *got = ps_fit();
    else if (!strcmp(what, "kick_jumps"))    /* the kick's length changed while it sounded (a click) */
        *got = ps_ui.kick_jumps;
    else if (!strcmp(what, "bar_shape"))     /* the bass's shape the bar now plays (PS_SHAPE_*) */
        *got = ps_bar_shape();
    else if (!strcmp(what, "kick_mask") || !strcmp(what, "bass_mask")) {   /* the lane's steps now, bit i the i-th
                                                                          * sixteenth (-1: not sixteenths) */
        uint8_t st[24];
        int n = ps_lane(what[0] == 'k' ? LANE_KICK : LANE_BASS, st), k;
        *got = 0;
        for (k = 0; k < n; k++)
            *got |= (st[k] != 0) << k;
        if (n != 16)
            *got = -1;
    } else if (!strcmp(what, "kick_steps")) {  /* the kick's steps in the bar now (the lanes' plan) */
        uint8_t st[24];
        int n = ps_lane(LANE_KICK, st), k, c = 0;
        for (k = 0; k < n; k++)
            c += st[k] != 0;
        *got = c;
    } else if (!strcmp(what, "out"))           /* the parts out while a black key is held, 1 << PART_* (the engine's) */
        *got = ps_stat(7);
    else if (!strcmp(what, "muted"))         /* the parts muted, 1 << PART_* (the engine's) */
        *got = ps_ui.muted;
    else if (!strcmp(what, "fx") || !strcmp(what, "fx_held"))   /* the grid's effects held, 1 << id */
        *got = pf.fx_held;
    else if (!strcmp(what, "lights"))
        *got = set.lights;
    else if (!strcmp(what, "bpm"))
        *got = ps_bpm();
    else if (!strcmp(what, "atm_cap") || !strcmp(what, "atm_heard")) {   /* MIX's ATM strip: its cap, its heard mark */
        int32_t c, h;
        mix_level(4, &c, &h);
        *got = what[4] == 'c' ? (int)c : (int)h;
    }
    else if (!strcmp(what, "vox_n"))         /* the voice bank's clips (0: none) */
        *got = vox_n();
    else if (!strcmp(what, "vox_rc"))        /* what writing the bank answered ("voices load") */
        *got = host_vox_rc;
    else if (!strcmp(what, "vox_usb_rc"))    /* what the last USB command answered (0, or vox_store's code) */
        *got = vox_usb_rc;
    else if (!strcmp(what, "vox_rms1")) {    /* the first clip decoded whole: its RMS, x100 */
        vox_dec_t dd;
        float v, sum = 0.0f;
        uint32_t k = 0;
        vox_seek(&dd, 0, 0u);
        while (vox_next(&dd, &v))
            sum += v * v, k++;
        *got = k ? (int)(fm_sqrtf(sum / (float)k) * 100.0f + 0.5f) : 0;
    } else if (!strcmp(what, "ghosts"))      /* FUNK's, since "hits mark": ghost claps, the bass's off-16th pops, */
        *got = ps_stat(31) - (int)host_hit_mark[5];
    else if (!strcmp(what, "pops"))
        *got = ps_stat(32) - (int)host_hit_mark[6];
    else if (!strcmp(what, "octpops"))       /* its notes popped an octave up, */
        *got = ps_stat(33) - (int)host_hit_mark[7];
    else if (!strcmp(what, "bass_cut"))      /* bass notes struck while the last still sounded (a click), */
        *got = ps_stat(36) - (int)host_hit_mark[8];
    else if (!strcmp(what, "off_scale"))     /* events' notes outside dorian */
        *got = ps_stat(38) - (int)host_hit_mark[9];
    else if (!strcmp(what, "swing_pct"))     /* the last eighth's first sixteenth, % of it */
        *got = ps_stat(34);
    else if (!strcmp(what, "pad_low"))       /* the atmos's lowest note over the root */
        *got = ps_stat(37);
    else if (!strcmp(what, "line_wah"))
        *got = ps_stat(39);
    else if (!strcmp(what, "bass_gate"))     /* the last bass note's gate, % of its step */
        *got = ps_stat(40);
    else if (!strcmp(what, "bass_lp"))
        *got = ps_stat(41);
    else if (!strcmp(what, "wood_hits") || !strcmp(what, "wood_sounds") || !strcmp(what, "wood_peak") || !strcmp(what, "wood_hz"))
        *got = ps_host_wood(what[5] == 's' ? 2 : what[5] == 'p' ? 3 : what[6] == 'z' ? 4 : 1);
    else if (!strcmp(what, "kick_kinds") || !strcmp(what, "kick_run"))   /* since "kv mark": the different bars of kicks,
                                              * the longest run of the same one */
        *got = ps_host_kv(what[5] == 'k' ? 1 : 2);
    else if (!strcmp(what, "clap_mask")) {   /* the clap's steps in the bar now (not on the open hats' sixteenths) */
        uint8_t st[24];
        int n = ps_lane(LANE_PERC, st), k;
        for (*got = 0, k = 0; k < n; k++)
            *got |= (st[k] == 3 && k % 4 != 2) << k;
    }
    else if (!strcmp(what, "kicks"))         /* kicks struck since "hits mark" */
        *got = (int)(ps_ui.hits[HIT_KICK] - host_hit_mark[0]);
    else if (!strcmp(what, "basses"))        /* bass notes struck since "hits mark" */
        *got = (int)(ps_ui.hits[HIT_BASS] - host_hit_mark[1]);
    else if (!strcmp(what, "perc_hits"))     /* the percussion's hits since "hits mark" */
        *got = (int)(ps_ui.hits[HIT_PERC] - host_hit_mark[2]);
    else if (!strcmp(what, "vc_clip"))       /* vchoose's clip (1..; 0: none) */
        *got = host_vc_clip + 1;
    else if (!strcmp(what, "vc_tail"))       /* its last words alone */
        *got = host_vc_tail;
    else if (!strcmp(what, "vc_used"))       /* its clips heard, a bit each */
        *got = (int)host_vc_used;
    else if (!strcmp(what, "vc_fx_same"))    /* 1: its treatment the one that clip had before */
        *got = host_vc_fx_same;
    else if (!strcmp(what, "intros"))        /* intros begun since "hits mark" */
        *got = (int)((uint32_t)ps_intros() - host_hit_mark[4]);
    else if (!strcmp(what, "intro_gap_min")) /* AUTO's set: the smallest gap between two intros, minutes (999: one) */
        *got = (int)au.gap_min;
    else if (!strcmp(what, "voice_repeats")) /* AUTO's clips heard again in the set */
        *got = ps_host_voice(8);
    else if (!strcmp(what, "intro_ride_off"))   /* bars of an intro, from its second, the atmos's ride not at rest */
        *got = ps_host_voice(9);
    else if (!strcmp(what, "intro_armed"))   /* an intro waiting for the next PLAY */
        *got = intro_armed;
    else if (!strcmp(what, "save_lit"))      /* SAVE's light (as the lights take it) */
        *got = save_lit_now();
    else if (!strcmp(what, "voice_on"))      /* a clip playing (its hall's tail not counted) */
        *got = ps_host_voice(0);
    else if (!strcmp(what, "voice_clip"))    /* which (1..; 0: none yet) */
        *got = ps_host_voice(1);
    else if (!strcmp(what, "voice_fx"))      /* its treatment (1 DEEP .. 6 MELT) */
        *got = ps_host_voice(2);
    else if (!strcmp(what, "voice_tail"))    /* 1: its last words alone */
        *got = ps_host_voice(3);
    else if (!strcmp(what, "voice_starts"))  /* clips begun since "hits mark" */
        *got = (int)((uint32_t)ps_host_voice(4) - host_hit_mark[3]);
    else if (!strcmp(what, "voice_peak"))    /* the voice's highest since "voicepeak reset", x100 */
        *got = ps_host_voice(5);
    else if (!strcmp(what, "voice_jump"))    /* its largest step from a frame to the next since then, x1000 (a click) */
        *got = ps_host_voice(7);
    else if (!strcmp(what, "voice_bar"))     /* the intro's bar (from 1) its latest clip began in */
        *got = ps_host_voice(10);
    else if (!strcmp(what, "voice_left"))    /* beats x100 from the latest clip's end to the intro's last bar */
        *got = ps_host_voice(11);
    else if (!strcmp(what, "voice_over"))    /* the voice's RMS over the atmos's while clips played, dB x10 */
        *got = ps_host_voice(29);
    else if (!strcmp(what, "voice_used"))    /* VOICE AUTO's clips marked, a bit each */
        *got = ps_host_voice(12);
    else if (!strcmp(what, "atm_level"))     /* the atmos's level's target, x100 */
        *got = ps_host_rise(3);
    else if (!strcmp(what, "bars"))          /* the section's length in bars (a build's, an intro's; else 0) */
        *got = ps_ui.sec_len;
    else if (!strcmp(what, "voice_pieces"))        /* how often the intro's clip plays */
        *got = ps_host_voice(13);
    else if (!strcmp(what, "voice_piece"))         /* how often it has begun */
        *got = ps_host_voice(14);
    else if (!strcmp(what, "voice_crush"))         /* its crush, x100 */
        *got = ps_host_voice(24);
    else if (!strcmp(what, "voice_chop"))          /* its chop, x100 */
        *got = ps_host_voice(25);
    else if (!strcmp(what, "voice_amount"))        /* how far the voice has got, x100 */
        *got = ps_host_voice(26);
    else if (!strcmp(what, "voice_passes"))        /* the held words' echoes heard, since the hold began */
        *got = ps_host_voice(31);
    else if (!strcmp(what, "voice_ret"))           /* the held words' echo's return, x100 */
        *got = ps_host_voice(32);
    else if (!strcmp(what, "voice_jerk"))          /* its time's or its return's largest step (intro-tape) */
        *got = ps_host_voice(33);
    else if (!strcmp(what, "voice_lift"))          /* the echo's return, x100 of the knob's */
        *got = ps_host_voice(30);
    else if (!strcmp(what, "voice_hold"))          /* the last words' echo held, x100 */
        *got = ps_host_voice(27);
    else if (!strcmp(what, "voice_gate"))          /* the others' share into the echo, x100 */
        *got = ps_host_voice(28);
    else if (!strcmp(what, "voice_send"))          /* its share into the echo, x100 */
        *got = ps_host_voice(16);
    else if (!strcmp(what, "voice_hall"))          /* its hall, x100 */
        *got = ps_host_voice(17);
    else if (!strcmp(what, "voice_dry"))           /* its dry level, x100 */
        *got = ps_host_voice(18);
    else if (!strcmp(what, "voice_band"))          /* RADIO's band, how open, x100 */
        *got = ps_host_voice(19);
    else if (!strcmp(what, "voice_phs"))           /* its phaser's share, x100 */
        *got = ps_host_voice(20);
    else if (!strcmp(what, "voice_hz"))            /* the phaser's and the swaying's rate, x100 */
        *got = ps_host_voice(21);
    else if (!strcmp(what, "voice_pan"))           /* its swaying, x100 */
        *got = ps_host_voice(22);
    else if (!strcmp(what, "voice_oct"))           /* its octave under, x100 */
        *got = ps_host_voice(23);
    else if (!strcmp(what, "riser"))         /* the riser's level, x100 */
        *got = ps_host_rise(0);
    else if (!strcmp(what, "riser_f"))       /* its band's coefficient, x1000 */
        *got = ps_host_rise(1);
    else if (!strcmp(what, "atm_colour"))    /* the atmos's colour as the block had it, x100 */
        *got = ps_host_rise(2);
    else if (!strcmp(what, "intro"))         /* 1: in an intro */
        *got = ps_intro();
    else if (!strcmp(what, "tempo_own"))     /* the tempo the world's own: TEMPO at 0, no set's or clock's */
        *got = set.par[P_TEMPO] == 0 && ps_get(P_TEMPO) == 0 && ps_bpm() == ps_world_bpm(ps_world_now());
    else if (!strcmp(what, "bpm_now"))       /* the tempo as it is now (a MODE turn's glide: on its way) */
        *got = ps_bpm_now();
    else if (!strcmp(what, "tempo_glide"))   /* a MODE turn's tempo gliding over two bars */
        *got = ps_tempo_glide();
    else if (!strcmp(what, "tempo_glides"))  /* (host) MODE turns' tempo glides begun */
        *got = ps_host_mtg(0);
    else if (!strcmp(what, "tempo_mid"))     /* (host) the last glide's tempo halfway through */
        *got = ps_host_mtg(1);
    else if (!strcmp(what, "tempo_bars"))    /* (host) the bars the last glide went before the new world began */
        *got = ps_host_mtg(2);
    else if (!strcmp(what, "tempo_jump"))    /* (host) the tempo's largest step while playing since last asked, x10 */
        *got = ps_host_mtg(3);
    else if (!strcmp(what, "world_playing")) /* the world heard (a MODE turn's: the old one till its glide is over) */
        *got = ps_world_playing();
    else if (!strcmp(what, "events"))        /* events begun */
        *got = ps_stat(0);
    else if (!strcmp(what, "thrown"))        /* thrown by the keys and remembered (up to 8) */
        *got = ps_stat(1);
    else if (!strcmp(what, "ev_long"))       /* the events sounding drawn out (LONG's, RISER's, DOWN's) */
        *got = ps_stat(30);
    else if (!strcmp(what, "thrown_type"))
        *got = ps_stat(2);
    else if (!strncmp(what, "meter", 5))     /* meterN: part N's peak, held (psy.h), 0..255 */
        *got = ps_ui.meter[atoi(what + 5) % NPART];
    else if (!strcmp(what, "track"))         /* MIX's track (K1): 0..5 (KICK BASS PERC EVENTS ATMOS LINE) */
        *got = mix_track;
    else if (!strcmp(what, "kits"))          /* kits taken (MAIN's ALGORITHM) */
        *got = ps_ui.kits;
    else if (!strcmp(what, "kit_parts"))     /* the parts the latest changed, 1 << PART_* */
        *got = ps_ui.kit_parts;
    else if (!strcmp(what, "kit_shape"))     /* the kit's shape over AUTO's now (0: none) */
        *got = ps_ui.kit_shape;
    else if (!strcmp(what, "kit_n")) {       /* how many parts the latest changed */
        uint32_t m = ps_ui.kit_parts;
        *got = 0;
        for (; m; m &= m - 1u)
            ++*got;
    } else if (!strcmp(what, "bass_type"))     /* the bass's type (its colour), 0..3 */
        *got = ps_type_now(PART_BASS);
    else if (!strcmp(what, "phrases"))       /* the line's phrases drawn whole */
        *got = ps_stat(3);
    else if (!strcmp(what, "line_on"))       /* the line's steps on now, of 32 */
        *got = ps_stat(4);
    else if (!strcmp(what, "line_top"))      /* its highest note now, over the register */
        *got = ps_stat(5);
    else if (!strcmp(what, "line_slides"))   /* its steps sliding now */
        *got = ps_stat(6);
    else if (!strncmp(what, "param", 5))     /* paramN: parameter N (psy.h P_*) as the app keeps it */
        *got = set.par[atoi(what + 5) % P_NPARAMS];
    else if (!strncmp(what, "engine", 6))    /* engineN: as the engine has it */
        *got = ps_get(atoi(what + 6));
    else
        return 0;
    return 1;
}
#endif

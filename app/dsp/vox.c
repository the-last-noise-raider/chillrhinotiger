/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Franz Hörler */
/* The voice bank (ChillRhinoTiger): the intros' spoken clips, the player's own, in the flash's data area from
 * VOX_BASE up to the store object (APP_STORE_MAP's 0xDC000), written over USB (app.c app_usb_cmd, tools/voices.py
 * push). Its format is tools/voices.py's: a 1 KiB header (magic "VOX1", the clips' names, groups, tails, the CRCs),
 * then each clip in blocks of 256 samples of 12 kHz IMA ADPCM, a block's 4 bytes the coder's state before it. Read
 * in place (plat_data): the render decodes from the flash as it plays. Checked whole (both CRCs) at the start and
 * after each writing; a bank that fails is none (NO VOICES). Included in psy.c (its render plays the clips). */

#define VOX_MAGIC 0x31584F56u          /* "VOX1" */
#define VOX_BLOCK 256u                 /* samples a block */
#define VOX_BB 132u                    /* bytes a block: the state's 4, the nibbles' 128 */

typedef struct {
    uint32_t off, nsamp, tail;         /* from the payload's start; its samples; where its last words begin */
    uint32_t speech;                   /* where its speech ends: before a quiet end (vox_speech) */
    uint16_t rate;
    uint8_t group, gain;               /* the worlds it goes with (world_t vg); its level, 128 as it is */
    char name[9];
} vox_clip_t;
static struct {
    volatile int n;                    /* the clips (0: no bank, or a bad one; 0 too while one is written) */
    const uint8_t *pay;                /* the payload, in place */
    vox_clip_t c[VOX_MAX];
} vox;

static const int16_t VOX_STEP[89] = {
    7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107,
    118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963,
    1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894,
    6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794,
    32767};
static const int8_t VOX_INDEX[8] = {-1, -1, -1, -1, 2, 4, 6, 8};

static uint32_t vox_rd32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
static uint16_t vox_rd16(const uint8_t *p) { return (uint16_t)(p[0] | p[1] << 8); }

uint32_t vox_crc32(uint32_t crc, const uint8_t *p, uint32_t n)   /* zlib's CRC-32 (a nibble at a time), on from crc */
{
    static const uint32_t T[16] = {0x00000000u, 0x1DB71064u, 0x3B6E20C8u, 0x26D930ACu, 0x76DC4190u, 0x6B6B51F4u,
                                   0x4DB26158u, 0x5005713Cu, 0xEDB88320u, 0xF00F9344u, 0xD6D6A3E8u, 0xCB61B38Cu,
                                   0x9B64C2B0u, 0x86D3D2D4u, 0xA00AE278u, 0xBDBDF21Cu};
    crc = ~crc;
    while (n--) {
        crc ^= *p++;
        crc = crc >> 4 ^ T[crc & 15u];
        crc = crc >> 4 ^ T[crc & 15u];
    }
    return ~crc;
}

/* where a clip's speech ends: the end of its last block of 21 ms that is not quiet (a mean under about -26 dB of full
 * scale, the clips' peaks at -1), looked for from its end; none after its last words' begin: its end */
static uint32_t vox_speech(const uint8_t *pay, const vox_clip_t *c)
{
    uint32_t b = (c->nsamp - 1u) / VOX_BLOCK + 1u, k, e;
    vox_dec_t d;
    float f;
    d.blk = pay + c->off;
    d.end = c->nsamp;
    d.g = 1.0f / 32767.0f;
    for (; b-- > c->tail / VOX_BLOCK;) {
        int32_t sum = 0;
        e = (b + 1u) * VOX_BLOCK < c->nsamp ? (b + 1u) * VOX_BLOCK : c->nsamp;
        d.pos = b * VOX_BLOCK;
        for (k = d.pos; k < e && vox_next(&d, &f); k++)
            sum += d.pred < 0 ? -d.pred : d.pred;
        if (sum > 1500 * (int32_t)(e - b * VOX_BLOCK) && e > c->tail)
            return e;
    }
    return c->nsamp;
}

int vox_check(void)                    /* the bank checked whole: its clips (0: none). Main loop */
{
    const uint8_t *h = plat_data(VOX_BASE), *pay = plat_data(VOX_BASE + VOX_HEAD);
    uint32_t len, i, k, n;
    vox.n = 0;
    if (!h || !pay || vox_rd32(h) != VOX_MAGIC || vox_rd16(h + 4) != 1u || vox_rd16(h + 6) > VOX_MAX ||
        vox_rd32(h + 1020) != vox_crc32(0u, h, 1020u))
        return 0;
    len = vox_rd32(h + 8);
    n = vox_rd16(h + 6);
    if (len > VOX_END - VOX_BASE - VOX_HEAD || vox_crc32(0u, pay, len) != vox_rd32(h + 12))
        return 0;
    for (i = 0; i < n; i++) {
        const uint8_t *e = h + 16u + 24u * i;
        vox_clip_t *c = &vox.c[i];
        c->off = vox_rd32(e);
        c->nsamp = vox_rd32(e + 4);
        c->rate = vox_rd16(e + 8);
        c->group = e[10];
        c->gain = e[11];
        c->tail = vox_rd32(e + 12);
        for (k = 0; k < 8u; k++)
            c->name[k] = (char)e[16u + k];
        c->name[8] = 0;
        if (!c->nsamp || c->rate < 8000u || c->rate > 16000u || c->tail >= c->nsamp || c->off > len ||
            (c->nsamp - 1u) / VOX_BLOCK >= (len - c->off) / VOX_BB)
            return 0;                  /* (its blocks outside the payload: not ours; no sum that could wrap) */
        c->speech = vox_speech(pay, c);
    }
    vox.pay = pay;
    vox.n = (int)n;
    return (int)n;
}

int vox_n(void) { return vox.n; }
const char *vox_name(int i) { return i >= 0 && i < vox.n ? vox.c[i].name : ""; }
int vox_group(int i) { return i >= 0 && i < vox.n ? vox.c[i].group : -1; }
uint32_t vox_len(int i) { return i >= 0 && i < vox.n ? vox.c[i].nsamp : 0u; }
uint32_t vox_tail(int i) { return i >= 0 && i < vox.n ? vox.c[i].tail : 0u; }

void vox_seek(vox_dec_t *d, int clip, uint32_t sample)   /* the decoder at a clip's sample (from its block's start) */
{
    const vox_clip_t *c = &vox.c[clip < 0 || clip >= vox.n ? 0 : clip];
    float f;
    d->blk = vox.pay + c->off;
    d->end = vox.n ? c->nsamp : 0u;
    d->pos = (sample < d->end ? sample : 0u) / VOX_BLOCK * VOX_BLOCK;
    d->g = (float)c->gain / (128.0f * 32767.0f);
    while (d->pos < sample && vox_next(d, &f)) {
    }
}

int vox_next(vox_dec_t *d, float *out)   /* the next sample, -1..1 times its gain; 0: the clip's end */
{
    uint32_t b = d->pos / VOX_BLOCK, k = d->pos % VOX_BLOCK, s, diff;
    const uint8_t *p = d->blk + b * VOX_BB;
    int code;
    if (d->pos >= d->end)
        return 0;
    if (k == 0u) {                     /* (a block's start: its state, as the coder had it) */
        d->pred = (int16_t)vox_rd16(p);
        d->idx = p[2] > 88u ? 88 : p[2];
    }
    code = p[4u + k / 2u] >> (k & 1u ? 4 : 0) & 15;
    s = (uint32_t)VOX_STEP[d->idx];
    diff = s >> 3;
    if (code & 4)
        diff += s;
    if (code & 2)
        diff += s >> 1;
    if (code & 1)
        diff += s >> 2;
    d->pred += code & 8 ? -(int32_t)diff : (int32_t)diff;
    d->pred = d->pred > 32767 ? 32767 : d->pred < -32768 ? -32768 : d->pred;
    d->idx += VOX_INDEX[code & 7];
    d->idx = d->idx < 0 ? 0 : d->idx > 88 ? 88 : d->idx;
    d->pos++;
    *out = (float)d->pred * d->g;
    return 1;
}

/* a whole bank file of len bytes (its CRC-32 crc) written, fetch giving its bytes (USB: plat_host_read; the host's
 * tests: a file). The old one gone first (no clip reads it from then on), the payload written, then the header last:
 * a writing cut short leaves no bank, never half of one. 0, or fm1_backup.py's codes: 2 a fetch, 7 an erase, 8 a
 * write, 10 playing, 11 too big, 22 the check. Main loop; stopped (an erase stops everything for a moment) */
static uint8_t vox_io[VOX_HEAD];
int vox_store(uint32_t len, uint32_t crc, int (*fetch)(uint32_t off, uint8_t *dst, uint32_t n))
{
    uint32_t off, n;
    const uint8_t *all;
    if (ps_playing())
        return 10;
    if (len <= VOX_HEAD || len > VOX_END - VOX_BASE)
        return 11;
    vox.n = 0;
    for (off = 0; off < len; off += 0x1000u)
        if (plat_data_erase(VOX_BASE + off))
            return 7;
    for (off = VOX_HEAD; off < len; off += n) {
        n = len - off < 512u ? len - off : 512u;
        if (fetch(off, vox_io, n))
            return 2;
        if (plat_data_write(VOX_BASE + off, vox_io, n))
            return 8;
    }
    if (fetch(0u, vox_io, 512u) || fetch(512u, vox_io + 512, 512u))
        return 2;
    all = plat_data(VOX_BASE);
    if (vox_crc32(vox_crc32(0u, vox_io, VOX_HEAD), all + VOX_HEAD, len - VOX_HEAD) != crc) {
        plat_data_erase(VOX_BASE);     /* (what came is not what was sent: none, not a damaged one) */
        return 22;
    }
    if (plat_data_write(VOX_BASE, vox_io, VOX_HEAD))
        return 8;
    return vox_check() ? 0 : 22;
}

/* ------------------------------------------------------------------------------------------- the player --- *
 * An intro's clip: one, said once and ending where the intro's last bar begins (which the effects then have to
 * themselves): a shorter one starts later, a longer one earlier, from the third bar at the earliest (one too long for
 * the room: from there, over the line). Only a clip under about three bars is filled up towards three with its last
 * words, said again (at most four times in all, each on a beat); never the whole again. Read at its rate times its
 * treatment's (linear between two decoded samples), with one of six treatments, as psy's voices are treated. Each
 * starts nearly dry (the words clear) and piles up as the voice goes, over all its repeats, the most at the end
 * (vp_move): a hall, then a phaser, a sway, an octave under, a band closing in, a crush and a chop on the sixteenths,
 * each treatment its own share of each:
 *   DEEP     a tone lower (0.90), its hall growing long
 *   RADIO    closing into a narrow band (900 Hz), crushed, the phaser strong
 *   GHOST    swaying ever wider; its repeats swelling in backwards
 *   OCTAVE   the octave under it coming up (two grains)
 *   STUTTER  chopped, swaying
 *   MELT     lower still (0.85), the longest hall, a slow strong phaser
 * All: nothing under ~120 Hz; its peaks held down (4:1 over 0.2, in 0.5 ms, out 120 ms), then VS_GAIN up and what
 * still gets past rounded off under 0.8 (the words even: the master's limiter leaves the music be), and with ATMOS's
 * LEVEL (70: as measured) (over an intro's music, measured: its rms as the music's there, its peaks
 * no higher); the echo takes VS_SEND of that, times a share growing from 0.10 to 0.50 (a throw: over 50 ms to the
 * voice VS_THROW times over, from 0.7 s before each play's speech ends (a quiet end is not the last word; for the
 * intro's last words the octave under and the phaser drawn back), the echo's feedback at least 0.70 from there until a bar after). The intro's very last words are held (vp_hold): the loop emptied of the rest, then the feedback at 100 and
 * nothing else fed in until the drop, from there let go over a bar. Its hall: four lines at a quarter of the rate
 * (12 KiB in the pool), about 4 s;
 * it rings on after the clip, then the player rests (nothing of it in the mix: as without a voice). A clip's last 20 ms
 * faded out (one ending in the middle of its wave: no click). STOP, MODE, a world changing, the defaults: a clip
 * playing gone in 20 ms, and no clip after it in that intro. Its own random numbers (the music's stay as they were). */
#define VR_N 6144u                     /* the hall's lines, int16, at 11025 Hz */
#define VP_END_N 240u                  /* a clip's last samples faded out (20 ms at 12 kHz) */
static PLAT_POOL int16_t vr_buf[VR_N];
static const uint16_t VR_LEN[4] = {1103u, 1327u, 1559u, 1801u};   /* (5790 of VR_N) */
static const float VR_G[4] = {0.841f, 0.812f, 0.784f, 0.754f};   /* (each line's loss: about 4 s to -60 dB) */
#define VG_N 512u                      /* OCTAVE's grains: the voice as decoded, its last 43 ms */
static int16_t vg_ring[VG_N];
#define VG_GRAIN 480.0f
#define VS_GAIN 2.6f                   /* the voice's, after its compressor */
#define VS_SEND 0.25f                  /* (of that) into the echo, as before the compressor: no hotter */
#define VS_WIND 3.0f                   /* and up to this much more as it winds down (12 dB: it thins as it rises) */
#define VS_LIFT 0.7f                   /* the echo's return up while the last words are held (about 4.5 dB) */
#define VS_THROW 2.0f                  /* (of it) the last words thrown: all of the voice twice over, to be heard over
                                        * the intro's music as it comes back */
enum { VT_DEEP = 1, VT_RADIO, VT_GHOST, VT_OCTAVE, VT_STUTTER, VT_MELT, VT_N };
static const char *const VT_NAME[VT_N] = {"", "DEEP", "RADIO", "GHOST", "OCTAVE", "STUTTER", "MELT"};
/* a treatment: its rate; how much of each it has at its end (hall, phaser, sway, octave under, the band closing in,
 * crush, chop: each from nothing, vp_move); its repeats swelling in backwards */
typedef struct { float rate, hall, phs, pan, oct, band, crush, chop; uint8_t rev; } vt_t;
static const vt_t VT[VT_N] = {
    {1.00f, 0.00f, 0.0f, 0.0f, 0.0f, 0.0f, 0.00f, 0.0f, 0},
    {0.90f, 0.90f, 0.4f, 0.3f, 0.5f, 0.2f, 0.35f, 0.0f, 0},       /* DEEP */
    {1.00f, 0.50f, 0.8f, 0.4f, 0.3f, 0.8f, 0.70f, 0.3f, 0},       /* RADIO */
    {1.00f, 0.85f, 0.5f, 0.8f, 0.4f, 0.3f, 0.30f, 0.0f, 1},       /* GHOST */
    {1.00f, 0.60f, 0.7f, 0.4f, 0.9f, 0.2f, 0.40f, 0.3f, 0},       /* OCTAVE */
    {1.00f, 0.50f, 0.6f, 0.7f, 0.4f, 0.3f, 0.50f, 0.7f, 0},       /* STUTTER */
    {0.85f, 0.90f, 0.8f, 0.5f, 0.7f, 0.4f, 0.30f, 0.0f, 0},       /* MELT */
};
static struct {
    uint8_t act;                       /* the player busy: a clip, or its hall ringing on */
    uint8_t on;                        /* a clip playing */
    int8_t clip, last_fx;
    uint8_t fx, tail, chill, rev, n_intro;   /* (rev: its backwards part playing; n_intro: the intro's plays begun) */
    vox_dec_t d;
    uint32_t pos, start, rev_n;        /* the next decoded sample's place; where it began; the backwards part's */
    float x0, x1, o0, o1, ph, step;    /* two decoded samples (and the octave's), between them, the step */
    float env, u, du;                  /* the fade; how far through (0..1), a sample's of it */
    float thr_u;                       /* how far through its throw begins */
    float cmp;                         /* the peaks' follower (the compressor) */
    float lvl, thr_g;                  /* ATMOS's LEVEL (a block's); the throw's share of the send now */
    float hp_x, hp_y, bp_lo, bp_bd, ap[4], ap_fb, lfo_p, lfo_q, gp;   /* the filters, the phaser, the swaying, grains */
    uint32_t vg_w, ring_left;          /* the grains' ring written; the hall's samples still to ring */
    float vr_acc, vr_l, vr_r, vr_pl, vr_pr, vr_lp[4];
    uint32_t vr_k, vr_w;
    int16_t rb[VOX_BLOCK];             /* (backwards: a block decoded) */
    int32_t rb_blk;
    uint32_t rng;
    float peak, jump, last_l;          /* (the host's: its highest since a reset, its largest step, the last frame) */
    uint32_t starts;                   /* clips begun (the host's) */
    uint32_t used, repeats, ride_off;  /* the set's clips heard (a bit each); AUTO's heard again; (the host's: bars of an
                                        * intro, from its second, the atmos's ride not at rest) */
    uint8_t clip_fx[VOX_MAX + 1];      /* each clip's last treatment, then the last of all (vox_choose) */
    uint8_t planned;                   /* the plan made */
    int8_t plan_c, plan_pick;          /* the intro's clip, VOICE as it was chosen for, the world, its treatment, */
    uint8_t plan_world, plan_fx, plan_tail;   /* whether its last words alone; */
    uint8_t plan_n;                    /* how often it plays (after the first: its last words) */
    float send, hall, dry, band, phs, hz, pan, oct, crush, chop;   /* the treatment as it is now (vp_move) */
    float amount, a0, a1;              /* how far the voice has got, 0..1; this play's from and to */
    float cr_h, ch_ph, ch_g;           /* the crush's held sample; the chop's sixteenth and its gain */
    uint32_t cr_n;                     /* (the crush's samples still to hold) */
    uint32_t fb_left;                  /* samples the echo's feedback is still lifted (a throw's) */
    uint8_t last, release;             /* the clip playing brings the intro's last words; the hold being let go */
    float hold, shut, cut;             /* the last words' echo held (1, then 0 over a bar); the others' way into the
                                        * echo shut, 0..1; the feedback off while the loop is emptied, 0..1 */
    uint32_t flush, held;              /* samples of emptying still to come; samples held so far */
    float sw, ret, ret_to;             /* the held words' echo: its time's share, its return's and where that goes; */
    float open;                        /* how far its low-pass is open */
    uint8_t clearing;                  /* the hold let go: its loop emptied, unheard */
#ifdef PLAT_HOST
    uint8_t mute;                      /* (the host's: the voice not sent to the echo) */
    double sum_v, sum_a;               /* (the host's: the voice's and the atmos's squares while clips played) */
    float rp_ph, rp_pk;                /* (the host's: the held words' echo, how far through its pass, the pass's peak) */
    int rp_n;                          /* (the host's: its passes heard since the hold began) */
    float jerk, was_d, was_g;          /* (the host's: the largest step of its time or its return; both a frame ago) */
    int at_bar, left;                  /* (the host's: the intro's bar the latest clip began in; beats x100 from its
                                        * end to the intro's last bar) */
#endif
} vp = {.sw = 1.0f, .ret = 1.0f, .ret_to = 1.0f, .clip = -1, .last_fx = 0, .rb_blk = -1, .rng = 0x5EEDu};
static volatile int8_t vreq_clip = -1, vreq_fx, vreq_tail, vpick;   /* the UI's: a clip to play; BUILD's VOICE */
static volatile int8_t vpick_used;     /* (VOICE as the last intro took it: psy.c's par_used) */
static volatile uint8_t vreq_stop, vreq_newset;

static uint32_t vp_rnd(void) { vp.rng ^= vp.rng << 13; vp.rng ^= vp.rng >> 17; vp.rng ^= vp.rng << 5; return vp.rng; }

static int vx_fx(int not1, int not2)   /* a treatment (1..6), neither of these */
{
    int k, n = 0, ok[VT_N];
    for (k = 1; k < VT_N; k++)
        if (k != not1 && k != not2)
            ok[n++] = k;
    return ok[vp_rnd() % (uint32_t)n];
}

static int vx_fits(int i, int pass, int group, uint32_t used)   /* vox_choose's passes: not heard, the group's; not
                                        * heard; (all heard) the group's; any */
{
    int mine = vox.c[i].group == group;
    return pass == 0 ? !(used >> i & 1u) && mine : pass == 1 ? !(used >> i & 1u) : pass == 2 ? mine : 1;
}

int vox_choose(int group, uint32_t *used, uint8_t *last_fx, int *tail, int *fx)
{
    int pass, i, n, c = -1;
    if (!vox.n)
        return -1;
    for (pass = 0; c < 0; pass++) {    /* (pass 3 takes any: one is found) */
        for (i = 0, n = 0; i < vox.n; i++)
            n += vx_fits(i, pass, group, *used);
        if (n) {
            uint32_t k = vp_rnd() % (uint32_t)n;
            for (i = 0; c < 0; i++)
                if (vx_fits(i, pass, group, *used) && !k--)
                    c = i;
            *tail = pass >= 2;         /* (heard: its last words alone, another treatment than it had) */
        }
    }
    *fx = vx_fx(last_fx[VOX_MAX], *tail ? last_fx[c] : 0);
    *used |= 1u << c;
    last_fx[c] = last_fx[VOX_MAX] = (uint8_t)*fx;
    return c;
}

static void vp_new_set(void)           /* (the render's) the clips heard: none */
{
    uint32_t k;
    vp.used = vp.repeats = 0;
    for (k = 0; k <= VOX_MAX; k++)
        vp.clip_fx[k] = 0;
}

static float vp_back(uint32_t i)       /* the clip's decoded sample i, a block at a time (backwards) */
{
    if ((int32_t)(i / VOX_BLOCK) != vp.rb_blk) {
        vox_dec_t t;
        float f;
        uint32_t k;
        vp.rb_blk = (int32_t)(i / VOX_BLOCK);
        vox_seek(&t, vp.clip, (uint32_t)vp.rb_blk * VOX_BLOCK);
        for (k = 0; k < VOX_BLOCK; k++)
            vp.rb[k] = (int16_t)(vox_next(&t, &f) ? t.pred : 0);   /* (as decoded, before its gain) */
    }
    return (float)vp.rb[i % VOX_BLOCK] * vp.d.g;
}

#define VP_REV_N 7200u                 /* GHOST's backwards part (on a repeat): 0.6 s at 12 kHz, or half of the clip */
static uint32_t vp_rev_n(const vt_t *t, uint32_t len, int again)
{
    return !t->rev || !again ? 0u : len / 2u < VP_REV_N ? len / 2u : VP_REV_N;
}
static void vp_start(int clip, int tail, int fx, int again)   /* (the render's; again: a repeat) */
{
    const vt_t *t;
    uint32_t len;
    if (clip < 0 || clip >= vox.n)
        return;
    if (fx < 1 || fx >= VT_N)          /* (any but the last one's) */
        fx = vx_fx(vp.last_fx, 0);
    t = &VT[fx];
    vp.clip = (int8_t)clip;
    vp.fx = (uint8_t)fx;
    vp.last_fx = (int8_t)fx;
    vp.tail = (uint8_t)(tail != 0);
    vp.start = tail ? vox.c[clip].tail : 0u;
    vox_seek(&vp.d, clip, vp.start);
    len = vox.c[clip].nsamp - vp.start;
    vp.pos = vp.start;
    vp.rev_n = vp_rev_n(t, len, again);
    vp.rev = vp.rev_n > 0u;
    vp.rb_blk = -1;
    vp.x0 = vp.x1 = vp.o0 = vp.o1 = 0.0f;
    vp.ph = 1.0f;
    vp.step = (float)vox.c[clip].rate / PS_SR * t->rate;
    vp.u = 0.0f;
    vp.du = vp.step / (float)(len + vp.rev_n);
    vp.thr_u = (float)(vox.c[clip].speech - vp.start + vp.rev_n) / (float)(len + vp.rev_n) - 0.7f * PS_SR * vp.du;
    vp.env = 0.0f;
    vp.chill = (uint8_t)chill_on;
    vp.thr_g = 0.0f;
    vp.a0 = 0.0f;                      /* (a play by hand: the whole way) */
    vp.a1 = 1.0f;
    vp.ch_ph = vp.cr_h = 0.0f;
    vp.cr_n = 0;
    vp.ch_g = 1.0f;
    if (!vp.act) {                     /* (from rest: the hall cleared) */
        uint32_t k;
        for (k = 0; k < VR_N; k++)
            vr_buf[k] = 0;
        vp.vr_acc = vp.vr_l = vp.vr_r = vp.vr_pl = vp.vr_pr = 0.0f;
        vp.vr_lp[0] = vp.vr_lp[1] = vp.vr_lp[2] = vp.vr_lp[3] = 0.0f;
        vp.hp_x = vp.hp_y = vp.bp_lo = vp.bp_bd = vp.ap_fb = vp.cmp = 0.0f;
        vp.ap[0] = vp.ap[1] = vp.ap[2] = vp.ap[3] = 0.0f;
    }
    vp.on = 1;
    vp.act = 1;
    vp.last = 0;
    vp.starts++;
    vp.ring_left = (uint32_t)(5.0f * PS_SR);
}

#define VP_PLAYS 4u                    /* at most, of an intro's clip */
static void vp_end(void)               /* (the render's) a clip playing gone in 20 ms, and the intro's voice with it: no
                                        * clip after it in this intro (STOP, MODE, a new world, the defaults) */
{
    if (vp.on || vp.n_intro)
        vp.n_intro = VP_PLAYS;
    vp.on = vp.last = 0;
    vp.fb_left = 0;                    /* (the feedback the knob's again) */
    vp.release = 1;                    /* (and a hold: let go over its bar) */
}

static void vp_poll(void)              /* a block: the UI's asks; ATMOS's LEVEL */
{
    vp.lvl = (float)par[P_ATMOS_LEVEL] / 70.0f;
    if (vreq_stop) {
        vreq_stop = 0;
        vp_end();
    }
    if (vreq_newset) {
        vreq_newset = 0;
        vp_new_set();
    }
    if (vreq_clip >= 0) {
        vp_start(vreq_clip, vreq_tail, vreq_fx, 0);
        vreq_clip = -1;
    }
}

#define VP_FIRST 8                     /* the earliest beat of an intro a clip begins at: its third bar's first */
#define VP_AIM 12                      /* the beats a short clip is filled up towards with its last words (three bars) */
static float vp_beats(int tail, int again)   /* a play of the planned clip: its beats at the tempo now */
{
    int c = vp.plan_c;
    const vt_t *t = &VT[vp.plan_fx];
    uint32_t len = vox.c[c].nsamp - (tail ? vox.c[c].tail : 0u);
    return (float)(len + vp_rev_n(t, len, again)) / ((float)vox.c[c].rate * t->rate) * m.bpm / 60.0f;
}

static int vp_up(float beats) { return -(int)fm_floorf(-(beats + 0.05f)); }   /* whole beats it takes */

static void vp_choose(void)            /* the intro's clip and its treatment, chosen on copies: nothing marked till it
                                        * begins (vp_take) */
{
    uint32_t used = vp.used, k;
    uint8_t last_fx[VOX_MAX + 1];
    int tail = 0, f = 0, c;
    for (k = 0; k <= VOX_MAX; k++)
        last_fx[k] = vp.clip_fx[k];
    if (vpick > 0) {                   /* VOICE: this one, a treatment not the last */
        c = vpick - 1 < vox.n ? vpick - 1 : 0;
        f = vx_fx(vp.last_fx, 0);
    } else                             /* AUTO: the world's group's not heard first (vox_choose) */
        c = vox_choose(W[world].vg, &used, last_fx, &tail, &f);
    vp.plan_c = (int8_t)c;
    vp.plan_fx = (uint8_t)f;
    vp.plan_tail = (uint8_t)tail;
    vp.planned = 1;
    vp.plan_world = (uint8_t)world;
    vp.plan_pick = vpick;
}

static void vp_shape(int room)         /* how often it plays in room beats: once; its last words again while that brings
                                        * the voice nearer three bars (a clip that names none: once) */
{
    int total = vp_up(vp_beats(vp.plan_tail, 0)), len = vp_up(vp_beats(1, 1));
    vp.plan_n = 1;
    while (vox.c[vp.plan_c].tail && vp.plan_n < VP_PLAYS && total + len <= room &&
           fm_fabsf((float)(total + len - VP_AIM)) < fm_fabsf((float)(total - VP_AIM))) {
        vp.plan_n++;
        total += len;
    }
}

static int vp_play_tail(uint32_t k) { return k ? 1 : vp.plan_tail; }

static float vp_need(uint32_t k)       /* beats from the start of play k to the voice's end, the plays on their beats */
{
    float need = 0.0f;
    for (; k + 1u < vp.plan_n; k++)
        need += (float)vp_up(vp_beats(vp_play_tail(k), k > 0u));
    return need + vp_beats(vp_play_tail(k), k > 0u);
}

static void vp_take(void)              /* the next play begins: the clip marked as its first does */
{
    uint32_t k = vp.n_intro;
    int c = vp.plan_c;
    if (!k)
        vpick_used = vp.plan_pick;
    if (!k && vp.plan_pick <= 0) {
        vp.used |= 1u << c;
        vp.clip_fx[c] = vp.clip_fx[VOX_MAX] = vp.plan_fx;
        vp.repeats += vp.plan_tail;
    }
    vp_start(c, vp_play_tail(k), vp.plan_fx, k > 0u);
    if (vp.plan_n > 1u) {              /* (the way up: the first play most of it, the repeats the rest) */
        float each = 0.35f / (float)(vp.plan_n - 1u);
        vp.a0 = k ? 0.65f + (float)(k - 1u) * each : 0.0f;
        vp.a1 = k ? 0.65f + (float)k * each : 0.65f;
    }
    vp.n_intro++;
    vp.last = vp.n_intro >= vp.plan_n;
#ifdef PLAT_HOST
    if (!k)
        vp.at_bar = (int)s.sec_bar + 1;
#endif
}

static void vp_beat(uint32_t beat)     /* a beat begins: an intro's clip */
{
    int now, end;
    if (!s.intro) {                    /* (counted anew outside one: a break that becomes one in its first bar too) */
        vp.n_intro = 0;
        vp.planned = 0;
        return;
    }
#ifdef PLAT_HOST
    if (!beat && s.sec_bar >= 1u && fx.auto_atm < 0.995f)
        vp.ride_off++;
#endif
    if (!vox.n || !playing || vp.on || vp.n_intro >= VP_PLAYS || (vp.n_intro && vp.n_intro >= vp.plan_n))
        return;
    now = (int)(s.sec_bar * 4u + beat);
    end = ((int)s.sec_len - 1) * 4;    /* where its last bar begins */
    if (!vp.n_intro) {
        if (!vp.planned || vp.plan_world != (uint8_t)world || vp.plan_pick != vpick)
            vp_choose();               /* (a new world, or VOICE turned: chosen anew) */
        vp_shape(end - VP_FIRST);
    } else
        while (vp.plan_n > vp.n_intro && vp_need(vp.n_intro) > (float)(end - now))
            vp.plan_n--;               /* (the tempo gone up: a repeat less) */
    if (vp.n_intro < vp.plan_n && now >= VP_FIRST && now < end && vp_need(vp.n_intro) > (float)(end - now) - 1.0f)
        vp_take();                     /* (at the latest beat from which it still ends by the line) */
}

static void vp_next_fits(void)         /* a throw of an intro's play, not its last: no beat left for the next one (the
                                        * tempo up, a drop cued): these are the last words */
{
    float at = (float)(s.sec_bar * 4u) + (float)((s.tick - 1u) % TPBAR) / (float)TPB;
    float left = (1.0f - vp.u) / (vp.du * PS_SR) * m.bpm / 60.0f;   /* (the rest of this play) */
    if (s.intro && vp.n_intro < vp.plan_n &&
        (float)(((int)s.sec_len - 1) * 4) + 0.999f - fm_floorf(at + left + 0.999f) >= vp_need(vp.n_intro))
        return;
    vp.plan_n = vp.n_intro;
    vp.last = 1;
}

static float vp_hall(float x, float *l, float *r)   /* the hall: x in, at a quarter of the rate; its l and r out */
{
    vp.vr_acc += x;
    if (++vp.vr_k >= 4u) {
        float y[4], h[4], in = vp.vr_acc * 0.25f;
        uint32_t i, base = 0;
        vp.vr_k = 0;
        vp.vr_acc = 0.0f;
        for (i = 0; i < 4u; i++) {
            y[i] = (float)vr_buf[base + (vp.vr_w % VR_LEN[i])] * (1.0f / 8192.0f);
            vp.vr_lp[i] += (y[i] - vp.vr_lp[i]) * 0.55f;   /* (the highs dying first) */
            base += VR_LEN[i];
        }
        h[0] = 0.5f * (vp.vr_lp[0] + vp.vr_lp[1] + vp.vr_lp[2] + vp.vr_lp[3]);
        h[1] = 0.5f * (vp.vr_lp[0] - vp.vr_lp[1] + vp.vr_lp[2] - vp.vr_lp[3]);
        h[2] = 0.5f * (vp.vr_lp[0] + vp.vr_lp[1] - vp.vr_lp[2] - vp.vr_lp[3]);
        h[3] = 0.5f * (vp.vr_lp[0] - vp.vr_lp[1] - vp.vr_lp[2] + vp.vr_lp[3]);
        for (i = 0, base = 0; i < 4u; i++) {
            float w = fm_clampf(in + h[i] * VR_G[i], -3.9f, 3.9f);
            vr_buf[base + (vp.vr_w % VR_LEN[i])] = (int16_t)(w * 8192.0f);
            base += VR_LEN[i];
        }
        vp.vr_w++;
        vp.vr_pl = vp.vr_l;
        vp.vr_pr = vp.vr_r;
        vp.vr_l = y[0] + y[2];
        vp.vr_r = y[1] + y[3];
    }
    {
        float f = (float)vp.vr_k * 0.25f;
        *l = vp.vr_pl + (vp.vr_l - vp.vr_pl) * f;
        *r = vp.vr_pr + (vp.vr_r - vp.vr_pr) * f;
    }
    return x;
}

static float vp_decoded(void)          /* the next decoded sample in the clip's order (0 at its end) */
{
    float f = 0.0f;
    if (vp.rev) {                      /* GHOST's repeat: its first part backwards, swelling in */
        if (vp.pos < vp.start + vp.rev_n) {
            f = vp_back(vp.start + vp.rev_n - 1u - (vp.pos - vp.start));
            f *= (float)(vp.pos - vp.start) / (float)vp.rev_n;
            vp.pos++;
            return f;
        }
        vp.rev = 0;
        vox_seek(&vp.d, vp.clip, vp.start);
        vp.pos = vp.start;
    }
    if (!vox_next(&vp.d, &f)) {        /* (its end: 0 from here) */
#ifdef PLAT_HOST
        if (vp.on)
            vp.left = s.intro ? ((int)(s.sec_len - 1u) * (int)TPBAR -
                                 (int)(s.sec_bar * TPBAR + (s.tick - 1u) % TPBAR)) * 100 / (int)TPB
                              : -9999;
#endif
        vp.on = 0;
        return 0.0f;
    }
    vp.pos++;
    if (vp.d.end - vp.d.pos < VP_END_N)   /* (its end: faded out) */
        f *= (float)(vp.d.end - vp.d.pos) / (float)VP_END_N;
    return f;
}

static float vp_ramp(float a, float on) { return a <= on ? 0.0f : (a - on) / (1.0f - on); }

static void vp_move(void)              /* the treatment at how far the voice has got: the layers one after another */
{
    const vt_t *t = &VT[vp.fx];
    float a = vp.amount = vp.a0 + (vp.a1 - vp.a0) * vp.u;
    float clear = vp.hold > 0.0f && !vp.release ? vp.thr_g : 0.0f;   /* (the held last words thrown: clearer) */
    vp.hall = t->hall * vp_ramp(a, 0.08f);
    vp.dry = 1.0f - 0.3f * vp.hall;
    vp.phs = t->phs * vp_ramp(a, 0.2f) * (1.0f - 0.6f * clear);
    vp.hz = 0.15f + 1.2f * a * a;      /* (the phaser's and the sway's rate) */
    vp.pan = t->pan * vp_ramp(a, 0.3f);
    vp.oct = t->oct * vp_ramp(a, 0.4f) * (1.0f - 0.7f * clear);
    vp.band = 1.0f - t->band * vp_ramp(a, 0.45f);
    vp.crush = t->crush * vp_ramp(a, 0.6f);
    vp.chop = t->chop * vp_ramp(a, 0.7f);
    vp.send = 0.10f + 0.40f * a;
}

static float vp_frame(float *ol, float *or_)   /* a frame of the voice: its l and r; -> its share into the echo */
{
    const vt_t *t = &VT[vp.fx];
    float v, o = 0.0f, hl, hr, gl = 0.7071f, gr = 0.7071f, out;
    if (vp.on && (!playing || vp.chill != (uint8_t)chill_on))
        vp_end();                      /* (STOP, MODE: gone) */
    vp.env += vp.on ? fm_minf(1.0f - vp.env, 1.0f / (0.02f * PS_SR)) : -fm_minf(vp.env, 1.0f / (0.02f * PS_SR));
    if (vp.on || vp.env > 0.0f) {
        vp.ph += vp.step;
        while (vp.ph >= 1.0f) {
            vp.ph -= 1.0f;
            vp.x0 = vp.x1;
            vp.x1 = vp_decoded();      /* (stopped: on through its fade, no cut) */
            if (t->oct > 0.0f) {       /* the octave under: the ring, two grains read at half the speed */
                float d0, d1, w0, w1;
                uint32_t k;
                vg_ring[vp.vg_w++ % VG_N] = (int16_t)(fm_clampf(vp.x1, -1.0f, 1.0f) * 32767.0f);   /* (a gain over
                                        * 128: held at 1, not wrapped) */
                vp.gp += 0.5f / VG_GRAIN;
                vp.gp -= fm_floorf(vp.gp);
                d0 = vp.gp * VG_GRAIN;
                d1 = (vp.gp < 0.5f ? vp.gp + 0.5f : vp.gp - 0.5f) * VG_GRAIN;
                w0 = fm_sin_pi(3.14159265f * vp.gp);   /* (fm_sin_pi: sin on [-pi, pi]) */
                w1 = fm_sin_pi(3.14159265f * (vp.gp < 0.5f ? vp.gp + 0.5f : vp.gp - 0.5f));
                k = vp.vg_w - 1u;
                vp.o0 = vp.o1;
                vp.o1 = (w0 * (float)vg_ring[(k - (uint32_t)d0) % VG_N] + w1 * (float)vg_ring[(k - (uint32_t)d1) % VG_N]) *
                        (1.0f / 32767.0f);
            }
            vp.u = fm_minf(vp.u + vp.du / vp.step, 1.0f);
        }
        vp_move();
        v = vp.x0 + (vp.x1 - vp.x0) * vp.ph;
        if (t->oct > 0.0f)
            o = vp.o0 + (vp.o1 - vp.o0) * vp.ph;
        v += o * vp.oct;
        vp.hp_y = 0.983f * (vp.hp_y + v - vp.hp_x);   /* (nothing under ~120 Hz) */
        vp.hp_x = v;
        v = vp.hp_y;
        {                              /* a band at 900 Hz closing in (its filter running all along) */
            float f = 2.0f * fm_sin_pi(3.14159265f * 900.0f / PS_SR), hi = v - vp.bp_lo - 0.25f * vp.bp_bd;
            vp.bp_bd += f * hi;
            vp.bp_lo += f * vp.bp_bd;
            v = vp.bp_bd * (1.0f - vp.band) * 1.6f + v * vp.band;
        }
        {
            vp.lfo_p += vp.hz / PS_SR;
            vp.lfo_p -= fm_floorf(vp.lfo_p);
        }
        {                              /* the phaser: four all-passes swept, a little fed back */
            float a = 0.35f + 0.45f * fm_sin_turns(vp.lfo_p), x = v + 0.4f * vp.ap_fb, y;
            uint32_t i;
            for (i = 0; i < 4u; i++) {
                y = vp.ap[i] - a * x;
                vp.ap[i] = x + a * y;
                x = y;
            }
            vp.ap_fb = x;
            v = v * (1.0f - 0.5f * vp.phs) + x * 0.5f * vp.phs;
        }
        {                              /* swaying */
            float p = 0.5f + 0.5f * vp.pan * fm_sin_turns(vp.lfo_p);
            gl = fm_sin_pi(1.5707963f * (1.0f - p));
            gr = fm_sin_pi(1.5707963f * p);
        }
        {   /* the compressor: 4:1 over 0.2 */
            float a = fm_fabsf(v);
            vp.cmp += (a - vp.cmp) * (a > vp.cmp ? 0.0444f : 0.000189f);   /* (0.5 ms in, 120 ms out) */
            if (vp.cmp > 0.2f)
                v *= fm_powf(0.2f / vp.cmp, 0.75f);
        }
        v = 0.8f * fm_tanhf(v * (VS_GAIN / 0.8f)) * vp.env * vp.lvl;   /* (what gets past: under 0.8) */
        if (vp.crush > 0.0f) {         /* crushed: its levels and its rate fewer */
            if (!vp.cr_n) {
                float lv = fm_exp2f(9.0f - 5.0f * vp.crush);
                vp.cr_h = fm_floorf(v * lv + 0.5f) / lv;
                vp.cr_n = 1u + (uint32_t)(6.0f * vp.crush);
            }
            vp.cr_n--;
            v += (vp.cr_h - v) * fm_minf(1.5f * vp.crush, 1.0f);
        }
        vp.ch_ph += 1.0f / (6.0f * s.tick_len);   /* chopped on the sixteenths, its edges ~2 ms */
        vp.ch_ph -= fm_floorf(vp.ch_ph);
        vp.ch_g += ((vp.ch_ph < 0.55f ? 1.0f : 1.0f - vp.chop) - vp.ch_g) * 0.012f;
        v *= vp.ch_g;
    } else
        v = 0.0f;
    vp_hall(v * vp.hall, &hl, &hr);
    *ol = v * gl * vp.dry + hl * 0.5f;
    *or_ = v * gr * vp.dry + hr * 0.5f;
    {   /* thrown: its last 0.7 s into the echo whole, rising over 50 ms; the feedback up from there, a bar past it */
        int throwing = vp.on && vp.u > vp.thr_u;
        vp.thr_g = fm_clampf(vp.thr_g + (throwing ? 1.0f : -1.0f) / (0.05f * PS_SR), 0.0f, 1.0f);
        if (throwing && vp.thr_g <= 1.0f / (0.05f * PS_SR) && vp.n_intro && !vp.last)
            vp_next_fits();            /* (as it begins) */
        if (throwing && vp.last) {     /* the intro's last words: the loop emptied of the rest, then holding them */
            vp.last = vp.release = 0;
            vp.hold = 1.0f;
            vp.clearing = 0;
            vp.held = 0;
            vp.flush = (uint32_t)s.echo_d + 1u;
#ifdef PLAT_HOST
            vp.rp_n = 0;
            vp.rp_ph = vp.rp_pk = vp.jerk = 0.0f;
            vp.was_d = s.echo_d;
            vp.was_g = vp.ret;
#endif
        }
        if (throwing)
            vp.fb_left = (uint32_t)(4.0f * (float)TPB * s.tick_len);
        else if (vp.fb_left)
            vp.fb_left--;
    }
    out = v * (VS_SEND * vp.send * (1.0f - vp.thr_g) + VS_THROW * vp.thr_g);
#ifdef PLAT_HOST
    if (vp.mute)                       /* (the host's: all as ever, the voice alone not into the echo) */
        out = 0.0f;
#endif
#ifdef PLAT_HOST
    vp.peak = fm_maxf(vp.peak, fm_maxf(fm_fabsf(*ol), fm_fabsf(*or_)));
    vp.jump = fm_maxf(vp.jump, fm_fabsf(*ol - vp.last_l));
    vp.last_l = *ol;
#endif
    if (!vp.on && vp.env <= 0.0f && !--vp.ring_left)
        vp.act = 0;                    /* (its hall rung out: at rest) */
    return out;
}

void ps_voice_play(int clip, int tail, int fx) { vreq_tail = (int8_t)tail, vreq_fx = (int8_t)fx, vreq_clip = (int8_t)clip; }
void ps_voice_stop(void) { vreq_stop = 1; }
/* a block, the echo's feedback fb as the knob and the effects have it: the hold's. From the last words' throw at 100
 * (never over: no crusher); it is 90, and from the intro's last bar's line the echo is wound down like a tape echo: its
 * time (sw) falling ever faster to a 32nd, a beat before the drop, its feedback rising to 99, its return up to 12 dB and its low-pass opening
 * (open: the many short passes would eat it too soon), the repeats eating themselves up; the return
 * (ret_to) faded in the last half beat, for safety. Let go (the drop: the intro and its build behind and the clip over; the voice ended;
 * four bars at the latest): the time the player's again, the loop emptied unheard for one echo's time, the others'
 * sends back over a bar */
static float vp_hold(float fb, uint32_t n, int frozen)
{
    float bar = 4.0f * (float)TPB * s.tick_len, pos, q, u;
    if (vp.hold <= 0.0f) {
        vp.sw = 1.0f;
        vp.open = 0.0f;
        vp.ret_to = vp.clearing && vp.flush ? 0.0f : 1.0f;
        return fb;
    }
    vp.held += n;
    if ((!vp.on && !s.intro && !s.ib) || (float)vp.held > 4.0f * bar)
        vp.release = 1;
    if (vp.release) {
        if (!vp.clearing) {
            uint32_t full = (uint32_t)(s.echo_d / vp.sw + 0.05f * PS_SR);
            vp.clearing = 1;
            vp.flush = vp.flush > full ? vp.flush : full;
            vp.fb_left = 0;
        }
        vp.sw = 1.0f;
        vp.open = 0.0f;
        vp.ret_to = vp.flush ? 0.0f : 1.0f;
        vp.hold = fm_maxf(vp.hold - (float)n / bar, 0.0f);
        return fb;
    }
    if (frozen) {
        vp.sw = vp.ret_to = 1.0f;
        vp.open = 0.0f;
        return fb;
    }
    pos = (float)((s.tick ? s.tick - 1u : 0u) % TPBAR) / (float)TPB;   /* q: beats to the drop */
    q = s.ib ? 4.0f - pos : s.intro && s.sec_bar + 1u == s.sec_len ? 8.0f - pos : 8.0f;
    u = fm_clampf((8.0f - q) / 7.0f, 0.0f, 1.0f);
    vp.sw = fm_exp2f(-5.0f * u * u);
    vp.ret_to = fm_clampf((q - 0.1f) / 0.4f, 0.0f, 1.0f);
    vp.open = u;
    return 0.90f + 0.09f * fm_minf(2.0f * u, 1.0f);
}
void ps_voice_new_set(void) { vreq_newset = 1; }
int ps_voice_busy(void) { return vp.on; }
void ps_voice_pick(int v) { vpick = (int8_t)(v < 0 ? 0 : v > vox.n ? vox.n : v); }
int ps_voice_pick_now(void) { return vpick > vox.n ? vox.n : vpick; }
int ps_voice_pick_taken(void)          /* (as the last intro took it; stopped, or no tick yet: as set) */
{
    int v = playing && s.tick ? vpick_used : vpick;
    return v > vox.n ? vox.n : v;
}
const char *ps_voice_fx_name(int fx) { return fx > 0 && fx < VT_N ? VT_NAME[fx] : ""; }
#ifdef PLAT_HOST
static int vp_host(int which)          /* 10 the intro's bar the clip began in, 11 beats x100 from its latest end to the
                                        * last bar, 12 the clips marked, 13 14 the plays planned and begun, 16..26 the
                                        * treatment now x100 (send, hall, dry, band, phaser, rate, pan, octave, crush,
                                        * chop, how far), 27 the hold, 28 the others' way into the echo, else the voice
                                        * over the atmos while clips played, dB x10 */
{
    const float now[11] = {vp.send + (1.0f - vp.send) * vp.thr_g, vp.hall, vp.dry, vp.band, vp.phs, vp.hz, vp.pan,
                           vp.oct, vp.crush, vp.chop, vp.amount};
    if (which == 13 || which == 14)
        return which == 13 ? (int)vp.plan_n : (int)vp.n_intro;
    if (which >= 16 && which < 27)
        return (int)(100.0f * now[which - 16] + 0.5f);
    return which == 10 ? vp.at_bar : which == 11 ? vp.left : which == 12 ? (int)vp.used
         : which == 30 ? (int)((1.0f + VS_LIFT * vp.shut) * 100.0f + 0.5f)
         : which == 31 ? vp.rp_n : which == 32 ? (int)(100.0f * vp.ret + 0.5f) : which == 33 ? (int)vp.jerk
         : which == 27 ? (int)(vp.hold * 100.0f + 0.5f) : which == 28 ? (int)((1.0f - vp.shut) * 100.0f + 0.5f)
         : vp.sum_v > 0.0 && vp.sum_a > 0.0 ? (int)(100.0f * __builtin_log10f((float)(vp.sum_v / vp.sum_a))) : 0;
}
#endif
#ifdef PLAT_HOST
void ps_host_voice_echo(int on) { vp.mute = !on; }
#endif
int ps_host_voice(int which)           /* (the host's: 0 on, 1 clip, 2 fx, 3 tail, 4 starts, 5 peak x100, 6 their reset,
                                        * 7 the largest step x1000; 10 on: vp_host) */
{
#ifdef PLAT_HOST
    if (which >= 10)
        return vp_host(which);
#endif
    int v = which == 0 ? vp.on : which == 1 ? vp.clip + 1 : which == 2 ? vp.fx : which == 3 ? vp.tail
          : which == 4 ? (int)vp.starts : which == 7 ? (int)(vp.jump * 1000.0f + 0.5f) : which == 8 ? (int)vp.repeats
          : which == 9 ? (int)vp.ride_off : (int)(vp.peak * 100.0f + 0.5f);
    if (which == 6) {
        vp.peak = vp.jump = 0.0f;
#ifdef PLAT_HOST
        vp.sum_v = vp.sum_a = 0.0;
#endif
    }
    return v;
}

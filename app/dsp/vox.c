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
        if (!c->nsamp || c->rate < 8000u || c->rate > 16000u || c->tail >= c->nsamp ||
            c->off + (c->nsamp + VOX_BLOCK - 1u) / VOX_BLOCK * VOX_BB > len)
            return 0;                  /* (its blocks outside the payload: not ours) */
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

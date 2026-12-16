#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Franz Hörler
"""ChillRhinoTiger's voice bank: spoken clips for the intros, built from WAV files and written into the FM-1 over
USB-MIDI. The clips are your own: none come with the firmware.

    python3 tools/voices.py build LIST.json BANK.bin    the bank from a list of clips (below)
    python3 tools/voices.py info BANK.bin               what a bank holds
    python3 tools/voices.py push BANK.bin [--port NAME] into the FM-1 (stopped: not playing)
    python3 tools/voices.py testbank BANK.bin           three tones (the host tests' bank)
    python3 tools/voices.py longbank BANK.bin           a long tone and one ending in silence (theirs too)
    python3 tools/voices.py selftest

LIST.json: [{"wav": "clip.wav", "name": "GRIDS", "group": 0, "tail_s": 1.8, "gain": 128}, ...]
  wav: 16-bit PCM, mono or stereo, any rate (made 12 kHz mono, its peak at -1 dBFS); name: up to 8 characters, shown
  on BUILD's VOICE (upper case); group: the worlds it goes with (the firmware's world groups, 0..7); tail_s: where its
  last words begin, seconds (played alone when AUTO PLAY plays the clip a second time in a set); gain: its level,
  128 as it is (0..255).

The bank, as the FM-1 holds it from 0x97000 (at most 0x45000 bytes, 32 clips), little-endian:
  1024 bytes of header: u32 magic "VOX1", u16 version 1, u16 n, u32 len (the payload's bytes, from byte 1024),
  u32 crc (CRC-32 of the payload), then n entries of 24 bytes (u32 off from the payload's start, u32 samples,
  u16 rate, u8 group, u8 gain, u32 tail, char name[8]), zeros, and at byte 1020 u32 hcrc (CRC-32 of bytes 0..1019);
  then each clip in blocks of 132 bytes for 256 samples of IMA ADPCM: i16 pred, u8 index (the coder's state before
  the block's first sample), u8 0, 128 bytes of nibbles (the low one first). The last block padded with silence.

Exit codes: 0 done, 1 failed, 2 bad arguments or a bank over the limits, 3 FM-1 not found, 4 connection lost,
5 playing (stop it first).
"""
import argparse
import json
import math
import os
import struct
import sys
import wave
import zlib

RATE = 12000
BLOCK = 256
BLOCK_BYTES = 4 + BLOCK // 2
HEAD = 1024
MAX_CLIPS = 32
MAX_BYTES = 0xDC000 - 0x97000            # the data area up to the store object
MAGIC = 0x31584F56                       # "VOX1"
VOX_CMD = 0x56                           # the FM-1's command ("V"), in the update's SysEx framing
ERRORS = {2: "the transfer (a read request unanswered)", 7: "a flash erase", 8: "a flash write",
          10: "the FM-1 is playing: STOP it, then again", 11: "the bank is too big for the FM-1",
          22: "the check of what was written"}

STEPS = [7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97,
         107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796,
         876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871,
         5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623,
         27086, 29794, 32767]
INDEX = [-1, -1, -1, -1, 2, 4, 6, 8]


class BankError(Exception):
    pass


def _step(pred, idx, code):
    """the coder's state after one nibble -> (pred, idx)"""
    s = STEPS[idx]
    d = s >> 3
    if code & 4:
        d += s
    if code & 2:
        d += s >> 1
    if code & 1:
        d += s >> 2
    pred = max(-32768, min(32767, pred - d if code & 8 else pred + d))
    return pred, max(0, min(88, idx + INDEX[code & 7]))


def encode(x):
    """samples -1..1 -> the clip's blocks (bytes)"""
    out = bytearray()
    pred, idx = 0, 0
    for b in range(0, max(len(x), 1), BLOCK):
        out += struct.pack("<hBB", pred, idx, 0)
        nib = []
        for i in range(b, b + BLOCK):
            v = int(round(max(-1.0, min(1.0, x[i] if i < len(x) else 0.0)) * 32767))
            diff, s, code = v - pred, STEPS[idx], 0
            if diff < 0:
                code, diff = 8, -diff
            if diff >= s:
                code |= 4
                diff -= s
            if diff >= s >> 1:
                code |= 2
                diff -= s >> 1
            if diff >= s >> 2:
                code |= 1
            pred, idx = _step(pred, idx, code)
            nib.append(code)
        out += bytes(nib[k] | nib[k + 1] << 4 for k in range(0, BLOCK, 2))
    return bytes(out)


def decode(blocks, n):
    """a clip's blocks -> n samples -1..1 (as the firmware decodes)"""
    y = []
    for b in range(0, len(blocks), BLOCK_BYTES):
        pred, idx, _ = struct.unpack_from("<hBB", blocks, b)
        for k in range(BLOCK // 2):
            byte = blocks[b + 4 + k]
            for code in (byte & 15, byte >> 4):
                pred, idx = _step(pred, idx, code)
                y.append(pred / 32767.0)
    return y[:n]


def resample(x, rate):
    """x at rate -> at RATE (windowed sinc, 16 zero crossings a side, its cutoff below the lower Nyquist)"""
    if rate == RATE:
        return list(x)
    ratio = RATE / rate
    fc = min(1.0, ratio) * 0.95
    half = 16 / fc
    out = []
    for j in range(int(len(x) * ratio)):
        t = j / ratio
        a, b = int(math.ceil(t - half)), int(math.floor(t + half))
        acc = 0.0
        for i in range(max(a, 0), min(b, len(x) - 1) + 1):
            u = i - t
            w = 0.5 + 0.5 * math.cos(math.pi * u / half)
            acc += x[i] * w * (fc if u == 0 else math.sin(math.pi * fc * u) / (math.pi * u))
        out.append(acc)
    return out


def read_wav(path):
    """a 16-bit PCM WAV -> (mono samples -1..1, rate)"""
    with wave.open(path, "rb") as w:
        if w.getsampwidth() != 2:
            raise BankError(f"{path}: 16-bit PCM only")
        ch, rate, raw = w.getnchannels(), w.getframerate(), w.readframes(w.getnframes())
    v = struct.unpack("<%dh" % (len(raw) // 2), raw)
    return [sum(v[i:i + ch]) / (ch * 32768.0) for i in range(0, len(v), ch)], rate


CLIP_T = {"name": "", "group": 0, "tail": 0, "gain": 128, "samples": [0.0] * BLOCK}


def build(clips):
    """clips (name, group, tail (a sample), gain, samples at RATE) -> the bank (bytes)"""
    if len(clips) > MAX_CLIPS:
        raise BankError(f"{len(clips)} clips: {MAX_CLIPS} at most")
    payload, entries = bytearray(), []
    for c in clips:
        name = c["name"].upper().encode("ascii", "replace")[:8]
        if not 0 <= c["group"] <= 7 or not 0 <= c["gain"] <= 255:
            raise BankError(f"{c['name']}: group 0..7, gain 0..255")
        n = len(c["samples"])
        entries.append(struct.pack("<IIHBBI8s", len(payload), n, RATE, c["group"], c["gain"],
                                   max(0, min(int(c["tail"]), n - 1)), name))
        payload += encode(c["samples"])
    if HEAD + len(payload) > MAX_BYTES:
        raise BankError(f"{HEAD + len(payload)} bytes: {MAX_BYTES} at most (about {MAX_BYTES * 2 // RATE // 1} s)")
    head = bytearray(HEAD)
    struct.pack_into("<IHHII", head, 0, MAGIC, 1, len(clips), len(payload), zlib.crc32(payload))
    for i, e in enumerate(entries):
        head[16 + 24 * i:40 + 24 * i] = e
    struct.pack_into("<I", head, 1020, zlib.crc32(head[:1020]))
    return bytes(head + payload)


def info(bank):
    """a bank -> its clips (checked: magic, CRCs)"""
    if len(bank) < HEAD:
        raise BankError("too short for a voice bank")
    magic, ver, n, plen, crc = struct.unpack_from("<IHHII", bank)
    if magic != MAGIC or ver != 1 or struct.unpack_from("<I", bank, 1020)[0] != zlib.crc32(bank[:1020]):
        raise BankError("not a voice bank (voices.py build's)")
    if len(bank) != HEAD + plen or zlib.crc32(bank[HEAD:]) != crc:
        raise BankError("cut short or damaged")
    out = []
    for i in range(n):
        off, ns, rate, grp, gain, tail, name = struct.unpack_from("<IIHBBI8s", bank, 16 + 24 * i)
        out.append({"name": name.rstrip(b"\0").decode("ascii"), "off": off, "samples": ns, "rate": rate,
                    "group": grp, "gain": gain, "tail": tail})
    return out


def from_list(path):
    """LIST.json -> the bank"""
    with open(path, encoding="utf-8") as f:
        items = json.load(f)
    base = os.path.dirname(os.path.abspath(path))
    clips = []
    for it in items:
        x, rate = read_wav(os.path.join(base, it["wav"]))
        x = resample(x, rate)
        peak = max((abs(v) for v in x), default=0.0) or 1.0
        x = [v * 0.89 / peak for v in x]
        clips.append({"name": it["name"], "group": int(it.get("group", 0)), "gain": int(it.get("gain", 128)),
                      "tail": int(float(it.get("tail_s", 0.0)) * RATE), "samples": x})
    return build(clips)


def test_bank():
    """three tones: the host tests' bank (TONE A, B in group 0; C in group 3)"""
    def tone(f, s, am=0.0):
        return [0.7 * math.sin(2 * math.pi * f * i / RATE) * (1.0 - am + am * math.cos(2 * math.pi * 4 * i / RATE))
                for i in range(int(s * RATE))]
    a, b, c = tone(440, 2.0, 0.3), tone(660, 1.5), tone(330, 1.0)
    return build([{"name": "TONE A", "group": 0, "gain": 128, "tail": len(a) // 2, "samples": a},
                  {"name": "TONE B", "group": 0, "gain": 128, "tail": len(b) // 2, "samples": b},
                  {"name": "TONE C", "group": 3, "gain": 128, "tail": len(c) // 2, "samples": c}])


def long_bank():
    """two tones: LONG (7.5 s: over three bars at 100 BPM) and HUSH (2 s, its last 0.6 s silent)"""
    def tone(f, s):
        return [0.7 * math.sin(2 * math.pi * f * i / RATE) for i in range(int(s * RATE))]
    a, b = tone(440, 7.5), tone(550, 1.4) + [0.0] * int(0.6 * RATE)
    return build([{"name": "LONG", "group": 1, "gain": 128, "tail": 5 * RATE, "samples": a},
                  {"name": "HUSH", "group": 1, "gain": 128, "tail": RATE, "samples": b}])


def push(bank, port=None, out=sys.stdout):
    """the bank into the FM-1 -> an exit code"""
    info(bank)
    sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "base", "tools"))
    import fm1_backup as B              # noqa: E402  (fm1-base's: the read requests a restore answers)
    import fm1_install as I             # noqa: E402
    try:
        dev = B.find(I.MidoBackend(), port)
    except ImportError:
        print("error: needs mido and python-rtmidi (pip install mido python-rtmidi)", file=sys.stderr)
        return 2
    except I.InstallError as e:
        print(f"error: {e}", file=sys.stderr)
        return B.EXIT.get(e.code, 1)
    print(f"device: {dev.id.text}  ({dev.name})", file=out)
    try:
        dev.link.drain()
        dev.link.send(B.frame(VOX_CMD, struct.pack("<II", len(bank), zlib.crc32(bank))))
        code = B.serve(dev.link, bank, out)
    except I.InstallError as e:
        print(f"\nerror: {e}", file=sys.stderr)
        return B.EXIT.get(e.code, 1)
    finally:
        print(file=out)
        dev.link.close()
    if code:
        print(f"error: the voices were not written: {ERRORS.get(code, 'code %d' % code)}", file=sys.stderr)
        return 5 if code == 10 else 2 if code == 11 else 1
    print("done: the voices are on the FM-1", file=out)
    return 0


def selftest():
    """encode/decode round trip, the header's CRC, the limits"""
    x = [0.6 * math.sin(2 * math.pi * 440 * i / RATE) for i in range(RATE)]
    y = decode(encode(x), len(x))
    err = sum((a - b) ** 2 for a, b in zip(x, y)) or 1e-12
    snr = 10 * math.log10(sum(a * a for a in x) / err)
    assert snr > 20, f"ADPCM round trip SNR {snr:.1f} dB"
    bank = test_bank()
    assert int.from_bytes(bank[1020:1024], "little") == zlib.crc32(bank[:1020]), "header CRC"
    assert [c["name"] for c in info(bank)] == ["TONE A", "TONE B", "TONE C"], "names"
    z = resample([math.sin(2 * math.pi * 300 * i / 22050) for i in range(2205)], 22050)
    assert abs(len(z) - 1200) <= 1 and 0.9 < max(z[100:-100]) < 1.1, "resample"
    for bad in ([dict(CLIP_T, name="X%d" % i) for i in range(33)],
                [dict(CLIP_T, samples=[0.0] * (RATE * 50))]):
        try:
            build(bad)
        except BankError:
            continue
        raise AssertionError("a bank over the limits was built")
    print(f"ok (round trip {snr:.1f} dB)")
    return 0


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    p = sub.add_parser("build")
    p.add_argument("list")
    p.add_argument("bank")
    sub.add_parser("info").add_argument("bank")
    p = sub.add_parser("push")
    p.add_argument("bank")
    p.add_argument("--port", metavar="NAME", help="MIDI port to use (part of its name)")
    sub.add_parser("testbank").add_argument("bank")
    sub.add_parser("longbank").add_argument("bank")
    sub.add_parser("selftest")
    a = ap.parse_args(argv)
    try:
        if a.cmd == "selftest":
            return selftest()
        if a.cmd in ("build", "testbank", "longbank"):
            bank = from_list(a.list) if a.cmd == "build" else test_bank() if a.cmd == "testbank" else long_bank()
            with open(a.bank, "wb") as f:
                f.write(bank)
            print(f"{a.bank}: {len(info(bank))} clips, {len(bank)} bytes")
            return 0
        with open(a.bank, "rb") as f:
            bank = f.read()
        if a.cmd == "push":
            return push(bank, a.port)
        for i, c in enumerate(info(bank), 1):
            print(f"{i:2d} {c['name']:8s} group {c['group']}  {c['samples'] / c['rate']:5.2f} s"
                  f"  tail from {c['tail'] / c['rate']:4.2f} s  gain {c['gain']}")
        print(f"{len(bank)} of {MAX_BYTES} bytes")
        return 0
    except (BankError, OSError, KeyError, ValueError) as e:
        print(f"error: {e}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())

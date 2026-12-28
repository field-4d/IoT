#!/usr/bin/env python3
"""Independent literal vectors for the packed format, written straight from the
plan's section 2.2 and 2.3 tables with struct.pack (no C code shared with the
packer or the decoder). Prints "<id> <hex>" lines; test_packed checks that its
host packer produces exactly these bytes and that the decoder reads them back.

The base values are the RECORDED hit1 read (field-4d/imf4d e1cae636,
docs/bench/run-2026-12-26-main-bench/reads/decode-read-1.txt:5).
"""
import struct

HIT1 = [9995385, 2091, 9995680, 2188, 2157, 5867, 2338, 5338, 2231, 5684,
        1220, 1156, 1172, 1186, 1218, 10140, 10529, 3292, 1]


def u24(v):
    assert 0 <= v < 1 << 24
    return struct.pack('<I', v)[:3]


def s24(v):
    assert -(1 << 23) <= v < 1 << 23
    return struct.pack('<i', v)[:3]


def opt_word(v):
    e = 0
    while (v >> e) >= 4096:
        e += 1
    assert (v >> e) << e == v, 'not a chip value'
    return struct.pack('<H', (e << 12) | (v >> e))


def base(b, header):
    out = bytes([header])
    out += u24(b[0]) + struct.pack('<h', b[1]) + u24(b[2]) + struct.pack('<h', b[3])
    out += b''.join(struct.pack('<h', v) for v in b[4:10])
    out += b''.join(opt_word(v) for v in b[10:15])
    out += s24(b[15]) + s24(b[16]) + struct.pack('<h', b[17]) + u24(b[18])
    assert len(out) == 44
    return out


l1 = base(HIT1, 0x10)
l1t = base(HIT1, 0x11) + struct.pack('<HHH', 5000, 1234, 3300)
assert len(l1t) == 50
print('lit-l1-hit1', l1.hex())
print('lit-l1t-hit1-t1', l1t.hex())

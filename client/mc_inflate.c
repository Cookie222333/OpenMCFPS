#include "mc_inflate.h"
#include <string.h>

typedef struct {
    const uint8_t *src;
    size_t         len, pos;
    uint32_t       bitbuf;
    int            bitcnt;
} BitR;

typedef struct {
    uint16_t count[16];
    uint16_t sym[288];
} Huff;

static int br_bits(BitR *b, int n)
{
    while (b->bitcnt < n) {
        if (b->pos >= b->len) return -1;
        b->bitbuf |= (uint32_t)b->src[b->pos++] << b->bitcnt;
        b->bitcnt += 8;
    }
    int v = (int)(b->bitbuf & ((1u << n) - 1u));
    b->bitbuf >>= n;
    b->bitcnt -= n;
    return v;
}

static int huff_build(Huff *h, const uint8_t *lens, int n)
{
    uint16_t offs[16];
    memset(h->count, 0, sizeof h->count);
    for (int i = 0; i < n; i++) if (lens[i] < 16) h->count[lens[i]]++;
    h->count[0] = 0;
    uint16_t sum = 0;
    for (int i = 1; i < 16; i++) { offs[i] = sum; sum = (uint16_t)(sum + h->count[i]); }
    for (int i = 0; i < n; i++) {
        if (lens[i] > 0 && lens[i] < 16) h->sym[offs[lens[i]]++] = (uint16_t)i;
    }
    return 0;
}

static int huff_dec(BitR *b, const Huff *h)
{
    int code = 0, first = 0, idx = 0;
    for (int len = 1; len < 16; len++) {
        int bit = br_bits(b, 1);
        if (bit < 0) return -1;
        code |= bit;
        int cnt = h->count[len];
        if (code - cnt < first) return h->sym[idx + (code - first)];
        idx += cnt;
        first = (first + cnt) << 1;
        code <<= 1;
    }
    return -1;
}

static int decode_block(BitR *b, const Huff *hlit, const Huff *hdist,
                        uint8_t *dst, size_t cap, size_t *out)
{
    static const uint16_t LBASE[29] = {
        3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258
    };
    static const uint8_t LEXT[29] = {
        0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0
    };
    static const uint16_t DBASE[30] = {
        1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,
        1025,1537,2049,3073,4097,6145,8193,12289,16385,24577
    };
    static const uint8_t DEXT[30] = {
        0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13
    };
    for (;;) {
        int s = huff_dec(b, hlit);
        if (s < 0) return -1;
        if (s < 256) {
            if (*out >= cap) return -1;
            dst[(*out)++] = (uint8_t)s;
        } else if (s == 256) {
            return 0;
        } else {
            s -= 257;
            if (s >= 29) return -1;
            int ex = LEXT[s] ? br_bits(b, LEXT[s]) : 0;
            if (ex < 0) return -1;
            size_t len = (size_t)LBASE[s] + (size_t)ex;
            int d = huff_dec(b, hdist);
            if (d < 0 || d >= 30) return -1;
            int dex = DEXT[d] ? br_bits(b, DEXT[d]) : 0;
            if (dex < 0) return -1;
            size_t dist = (size_t)DBASE[d] + (size_t)dex;
            if (dist == 0 || dist > *out || *out + len > cap) return -1;
            for (size_t i = 0; i < len; i++) {
                dst[*out] = dst[*out - dist];
                (*out)++;
            }
        }
    }
}

int mc_inflate_raw(const uint8_t *src, size_t src_len, uint8_t *dst, size_t dst_cap)
{
    static const uint8_t ORDER[19] = {
        16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15
    };
    BitR b = { src, src_len, 0, 0, 0 };
    size_t out = 0;
    int bfinal = 0;
    while (!bfinal) {
        bfinal = br_bits(&b, 1);
        int btype = br_bits(&b, 2);
        if (bfinal < 0 || btype < 0) return -1;
        if (btype == 0) {
            b.bitbuf = 0; b.bitcnt = 0;
            if (b.pos + 4 > b.len) return -1;
            uint16_t len = (uint16_t)(b.src[b.pos] | (b.src[b.pos + 1] << 8));
            b.pos += 4;
            if (b.pos + len > b.len || out + len > dst_cap) return -1;
            memcpy(dst + out, b.src + b.pos, len);
            b.pos += len; out += len;
        } else if (btype == 1) {
            uint8_t ll[288], dl[32];
            for (int i = 0; i < 144; i++) ll[i] = 8;
            for (int i = 144; i < 256; i++) ll[i] = 9;
            for (int i = 256; i < 280; i++) ll[i] = 7;
            for (int i = 280; i < 288; i++) ll[i] = 8;
            for (int i = 0; i < 32; i++) dl[i] = 5;
            Huff hl, hd;
            huff_build(&hl, ll, 288); huff_build(&hd, dl, 32);
            if (decode_block(&b, &hl, &hd, dst, dst_cap, &out) < 0) return -1;
        } else if (btype == 2) {
            int hlit = br_bits(&b, 5) + 257;
            int hdist = br_bits(&b, 5) + 1;
            int hclen = br_bits(&b, 4) + 4;
            if (hlit > 286 || hdist > 30 || hclen > 19) return -1;
            uint8_t cl[19] = { 0 };
            for (int i = 0; i < hclen; i++) {
                int v = br_bits(&b, 3);
                if (v < 0) return -1;
                cl[ORDER[i]] = (uint8_t)v;
            }
            Huff hc; huff_build(&hc, cl, 19);
            uint8_t lens[320] = { 0 };
            int idx = 0, total = hlit + hdist;
            while (idx < total) {
                int s = huff_dec(&b, &hc);
                if (s < 0) return -1;
                if (s < 16) { lens[idx++] = (uint8_t)s; }
                else {
                    int rep = 0; uint8_t val = 0;
                    if (s == 16) {
                        if (idx == 0) return -1;
                        val = lens[idx - 1]; rep = br_bits(&b, 2) + 3;
                    } else if (s == 17) {
                        rep = br_bits(&b, 3) + 3;
                    } else {
                        rep = br_bits(&b, 7) + 11;
                    }
                    if (rep < 0 || idx + rep > total) return -1;
                    while (rep--) lens[idx++] = val;
                }
            }
            Huff hl, hd;
            huff_build(&hl, lens, hlit);
            huff_build(&hd, lens + hlit, hdist);
            if (decode_block(&b, &hl, &hd, dst, dst_cap, &out) < 0) return -1;
        } else {
            return -1;
        }
    }
    return (int)out;
}

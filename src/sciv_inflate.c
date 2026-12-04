/*
 * Super Castlevania IV -- raw DEFLATE decoder for the patch files inside a
 * hack's .zip.
 *
 * A small, strict implementation of RFC 1951 in the manner of zlib's
 * reference decoder "puff": canonical Huffman codes decoded a bit at a time,
 * which is plenty for patches of a few megabytes at most. Unlike stb_image's
 * PNG-oriented inflater it accepts every valid stream, including incomplete
 * distance codes (a single distance code), which real zip tools emit.
 * Every read and write is bounds-checked; any error rejects the stream.
 */
#include "sciv_inflate.h"

#include <string.h>

enum { kMaxBits = 15, kMaxLit = 286, kMaxDist = 30, kFixLit = 288 };

typedef struct State {
    const uint8_t *in;
    size_t in_size, in_pos;
    uint32_t bitbuf;
    int bitcnt;
    uint8_t *out;
    size_t out_size, out_pos;
    bool err;
} State;

typedef struct Huffman {
    short count[kMaxBits + 1];   /* codes of each length */
    short symbol[kFixLit];       /* symbols in canonical order */
} Huffman;

static uint32_t Bits(State *s, int need)
{
    uint32_t val = s->bitbuf;
    while (s->bitcnt < need) {
        if (s->in_pos >= s->in_size) { s->err = true; return 0; }
        val |= (uint32_t)s->in[s->in_pos++] << s->bitcnt;
        s->bitcnt += 8;
    }
    s->bitbuf = val >> need;
    s->bitcnt -= need;
    return val & ((1u << need) - 1u);
}

/* Builds a code from per-symbol lengths. Returns 0 when complete, > 0 when
 * incomplete, < 0 when over-subscribed (invalid). */
static int Construct(Huffman *h, const short *length, int n)
{
    short offs[kMaxBits + 1];
    memset(h->count, 0, sizeof(h->count));
    for (int sym = 0; sym < n; ++sym) h->count[length[sym]]++;
    if (h->count[0] == n) return 0;          /* no codes: complete, but unusable */
    int left = 1;
    for (int len = 1; len <= kMaxBits; ++len) {
        left <<= 1;
        left -= h->count[len];
        if (left < 0) return left;
    }
    offs[1] = 0;
    for (int len = 1; len < kMaxBits; ++len) offs[len + 1] = (short)(offs[len] + h->count[len]);
    for (int sym = 0; sym < n; ++sym)
        if (length[sym]) h->symbol[offs[length[sym]]++] = (short)sym;
    return left;
}

static int Decode(State *s, const Huffman *h)
{
    int code = 0, first = 0, index = 0;
    for (int len = 1; len <= kMaxBits; ++len) {
        code |= (int)Bits(s, 1);
        if (s->err) return -1;
        const int count = h->count[len];
        if (code - count < first) return h->symbol[index + (code - first)];
        index += count;
        first += count;
        first <<= 1;
        code <<= 1;
    }
    s->err = true;   /* ran out of codes */
    return -1;
}

static const short kLenBase[29] = {
    3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31,
    35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258 };
static const short kLenExtra[29] = {
    0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2,
    3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 };
static const short kDistBase[30] = {
    1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193,
    257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145,
    8193, 12289, 16385, 24577 };
static const short kDistExtra[30] = {
    0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6,
    7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13 };

static bool Codes(State *s, const Huffman *lencode, const Huffman *distcode)
{
    for (;;) {
        int sym = Decode(s, lencode);
        if (s->err) return false;
        if (sym < 256) {
            if (s->out_pos >= s->out_size) return false;
            s->out[s->out_pos++] = (uint8_t)sym;
        } else if (sym == 256) {
            return true;
        } else {
            sym -= 257;
            if (sym >= 29) return false;
            const size_t len = (size_t)kLenBase[sym] + Bits(s, kLenExtra[sym]);
            sym = Decode(s, distcode);
            if (s->err || sym < 0 || sym >= 30) return false;
            const size_t dist = (size_t)kDistBase[sym] + Bits(s, kDistExtra[sym]);
            if (s->err || dist > s->out_pos || len > s->out_size - s->out_pos) return false;
            for (size_t i = 0; i < len; ++i, ++s->out_pos)
                s->out[s->out_pos] = s->out[s->out_pos - dist];
        }
    }
}

static bool Stored(State *s)
{
    s->bitbuf = 0;   /* to a byte boundary */
    s->bitcnt = 0;
    if (s->in_size - s->in_pos < 4) return false;
    const size_t len = (size_t)s->in[s->in_pos] | ((size_t)s->in[s->in_pos + 1] << 8);
    const size_t nlen = (size_t)s->in[s->in_pos + 2] | ((size_t)s->in[s->in_pos + 3] << 8);
    s->in_pos += 4;
    if (len != (~nlen & 0xFFFFu)) return false;
    if (len > s->in_size - s->in_pos || len > s->out_size - s->out_pos) return false;
    memcpy(s->out + s->out_pos, s->in + s->in_pos, len);
    s->in_pos += len;
    s->out_pos += len;
    return true;
}

static bool Fixed(State *s)
{
    static Huffman lencode, distcode;
    static bool built = false;
    if (!built) {
        short lengths[kFixLit];
        int sym = 0;
        for (; sym < 144; ++sym) lengths[sym] = 8;
        for (; sym < 256; ++sym) lengths[sym] = 9;
        for (; sym < 280; ++sym) lengths[sym] = 7;
        for (; sym < kFixLit; ++sym) lengths[sym] = 8;
        Construct(&lencode, lengths, kFixLit);
        for (sym = 0; sym < kMaxDist; ++sym) lengths[sym] = 5;
        Construct(&distcode, lengths, kMaxDist);
        built = true;
    }
    return Codes(s, &lencode, &distcode);
}

static bool Dynamic(State *s)
{
    static const short order[19] = {
        16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };
    short lengths[kMaxLit + kMaxDist];
    Huffman lencode, distcode;
    const int nlen = (int)Bits(s, 5) + 257;
    const int ndist = (int)Bits(s, 5) + 1;
    const int ncode = (int)Bits(s, 4) + 4;
    if (s->err || nlen > kMaxLit || ndist > kMaxDist) return false;
    int index = 0;
    for (; index < ncode; ++index) lengths[order[index]] = (short)Bits(s, 3);
    for (; index < 19; ++index) lengths[order[index]] = 0;
    if (s->err || Construct(&lencode, lengths, 19) != 0) return false;   /* must be complete */
    index = 0;
    while (index < nlen + ndist) {
        int sym = Decode(s, &lencode);
        if (s->err || sym < 0) return false;
        if (sym < 16) {
            lengths[index++] = (short)sym;
            continue;
        }
        short len = 0;
        if (sym == 16) {
            if (index == 0) return false;
            len = lengths[index - 1];
            sym = 3 + (int)Bits(s, 2);
        } else if (sym == 17) {
            sym = 3 + (int)Bits(s, 3);
        } else {
            sym = 11 + (int)Bits(s, 7);
        }
        if (s->err || index + sym > nlen + ndist) return false;
        while (sym--) lengths[index++] = len;
    }
    if (lengths[256] == 0) return false;     /* no end-of-block code */
    /* Literal/length: incomplete only allowed for a single code. */
    int err = Construct(&lencode, lengths, nlen);
    if (err < 0 || (err > 0 && nlen - lencode.count[0] != 1)) return false;
    /* Distance: likewise (one used distance code is common). */
    err = Construct(&distcode, lengths + nlen, ndist);
    if (err < 0 || (err > 0 && ndist - distcode.count[0] != 1)) return false;
    return Codes(s, &lencode, &distcode);
}

bool ScivInflate(const uint8_t *in, size_t in_size, uint8_t *out, size_t out_size)
{
    State s;
    memset(&s, 0, sizeof(s));
    s.in = in;
    s.in_size = in_size;
    s.out = out;
    s.out_size = out_size;
    int last;
    do {
        last = (int)Bits(&s, 1);
        const int type = (int)Bits(&s, 2);
        if (s.err) return false;
        bool ok;
        if (type == 0) ok = Stored(&s);
        else if (type == 1) ok = Fixed(&s);
        else if (type == 2) ok = Dynamic(&s);
        else ok = false;
        if (!ok || s.err) return false;
    } while (!last);
    return s.out_pos == out_size;
}

/* a small FLAC -> WAV thing in ISO c, known to compile for Tenuis */
/* not writen for tenuis but writen by us, not using the tenuis c 
 * style guide thing */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

static FILE *in, *out;
static uint64_t acc;          /* bit buffer */
static int nbits;             /* unread bits in acc */

static void die(const char *msg) { fprintf(stderr, "unflac: %s\n", msg); exit(1); }

static uint64_t bits(int n) { /* read n bits (0..56), MSB first */
    while (nbits < n) {
        int c = getc(in);
        if (c == EOF) die("unexpected end of file");
        acc = (acc << 8) | c;
        nbits += 8;
    }
    nbits -= n;
    return (acc >> nbits) & ((1ULL << n) - 1);
}

static int64_t sbits(int n) { /* signed read */
    if (n == 0) return 0;
    uint64_t v = bits(n), sign = 1ULL << (n - 1);
    return (int64_t)(v ^ sign) - (int64_t)sign;
}

static void residual(int64_t *s, int bs, int order) {
    int method = bits(2);
    if (method > 1) die("bad residual method");
    int plen = method ? 5 : 4, porder = bits(4);
    int psize = bs >> porder, i = order;
    if ((psize << porder) != bs || psize < order) die("bad partition order");
    for (int p = 0; p < (1 << porder); p++) {
        int k = bits(plen), end = (p + 1) * psize;
        if (k == (1 << plen) - 1) {            /* escape: raw values */
            int raw = bits(5);
            while (i < end) s[i++] = sbits(raw);
        } else {
            while (i < end) {                  /* Rice code */
                uint64_t q = 0;
                while (!bits(1)) q++;
                uint64_t u = (q << k) | bits(k);
                s[i++] = (int64_t)(u >> 1) ^ -(int64_t)(u & 1);
            }
        }
    }
}

static void subframe(int64_t *s, int bs, int bps) {
    static const int fixed[5][4] = {{0}, {1}, {2,-1}, {3,-3,1}, {4,-6,4,-1}};
    if (bits(1)) die("bad subframe padding");
    int type = bits(6), wasted = 0;
    if (bits(1)) { wasted = 1; while (!bits(1)) wasted++; }
    bps -= wasted;
    if (bps < 1) die("bad wasted bits");

    if (type == 0) {                           /* constant */
        int64_t v = sbits(bps);
        for (int i = 0; i < bs; i++) s[i] = v;
    } else if (type == 1) {                    /* verbatim */
        for (int i = 0; i < bs; i++) s[i] = sbits(bps);
    } else {
        int order, shift = 0, coef[32];
        if (type >= 8 && type <= 12) order = type - 8;
        else if (type >= 32) order = type - 31;
        else die("reserved subframe type");
        if (order > bs) die("bad predictor order");
        for (int i = 0; i < order; i++) s[i] = sbits(bps);   /* warm-up */
        if (type >= 32) {                      /* LPC */
            int prec = bits(4) + 1;
            shift = sbits(5);
            if (prec == 16 || shift < 0) die("bad LPC parameters");
            for (int i = 0; i < order; i++) coef[i] = sbits(prec);
        } else {
            for (int i = 0; i < order; i++) coef[i] = fixed[order][i];
        }
        residual(s, bs, order);
        for (int i = order; i < bs; i++) {
            int64_t pred = 0;
            for (int j = 0; j < order; j++) pred += coef[j] * s[i - 1 - j];
            s[i] += pred >> shift;
        }
    }
    for (int i = 0; i < bs; i++) s[i] = (int64_t)((uint64_t)s[i] << wasted);
}

static void le(uint32_t v, int n) { while (n--) { putc(v & 255, out); v >>= 8; } }

static void wav_header(uint32_t rate, int ch, int bps, uint32_t size) {
    int bytes = (bps + 7) / 8;
    fputs("RIFF", out); le(36 + size + (size & 1), 4);
    fputs("WAVEfmt ", out); le(16, 4); le(1, 2); le(ch, 2); le(rate, 4);
    le(rate * ch * bytes, 4); le(ch * bytes, 2); le(bytes * 8, 2);
    fputs("data", out); le(size, 4);
}

int main(int argc, char **argv) {
    if (argc != 3) die("usage: unflac in.flac out.wav");
    if (!(in = fopen(argv[1], "rb"))) die("cannot open input");
    if (bits(32) != 0x664C6143) die("not a FLAC file");

    uint32_t rate = 0, size = 0;
    int ch = 0, bps = 0, last = 0;
    uint64_t total = 0, done = 0;
    while (!last) {                            /* metadata blocks */
        last = bits(1);
        int type = bits(7), len = bits(24);
        if (type == 0) {                       /* STREAMINFO */
            if (len != 34) die("bad STREAMINFO");
            bits(32); bits(48);
            rate = bits(20); ch = bits(3) + 1; bps = bits(5) + 1;
            total = bits(36);
            bits(32); bits(32); bits(32); bits(32);   /* MD5 */
        } else {
            while (len--) bits(8);
        }
    }
    if (!rate) die("missing STREAMINFO");
    if (!(out = fopen(argv[2], "wb"))) die("cannot open output");
    wav_header(rate, ch, bps, 0);

    static int64_t s[8][65536];
    while (!total || done < total) {
        int c = getc(in);
        if (c == EOF) break;
        ungetc(c, in);

        if (bits(15) != 0x7FFC) die("lost frame sync");
        bits(1);                               /* blocking strategy */
        int bscode = bits(4), srcode = bits(4);
        int assign = bits(4), depth = bits(3);
        bits(1);
        for (int x = bits(8); x & 0x80 && x & 0x40; x = (x << 1) & 255)
            bits(8);                           /* frame/sample number */

        int bs;
        if (bscode == 1) bs = 192;
        else if (bscode >= 2 && bscode <= 5) bs = 576 << (bscode - 2);
        else if (bscode == 6) bs = bits(8) + 1;
        else if (bscode == 7) bs = bits(16) + 1;
        else if (bscode >= 8) bs = 256 << (bscode - 8);
        else die("reserved block size");
        if (bs > 65536) die("block too large");
        if (srcode == 12) bits(8);
        else if (srcode == 13 || srcode == 14) bits(16);
        bits(8);                               /* CRC-8 */

        static const int depths[8] = {0, 8, 12, -1, 16, 20, 24, 32};
        int n = assign < 8 ? assign + 1 : 2;
        if (assign > 10 || n != ch || (depth && depths[depth] != bps))
            die("unsupported or changing format");

        for (int i = 0; i < n; i++) {
            /* the side channel needs one extra bit */
            int side = (assign == 8 && i == 1) || (assign == 9 && i == 0)
                    || (assign == 10 && i == 1);
            subframe(s[i], bs, bps + side);
        }
        nbits -= nbits % 8;                    /* byte align */
        bits(16);                              /* CRC-16 */

        for (int i = 0; i < bs; i++) {
            if (assign == 8) s[1][i] = s[0][i] - s[1][i];        /* left/side */
            else if (assign == 9) s[0][i] += s[1][i];            /* side/right */
            else if (assign == 10) {                             /* mid/side */
                int64_t side = s[1][i];
                int64_t mid = s[0][i] * 2 + (side & 1);
                s[0][i] = (mid + side) >> 1;
                s[1][i] = (mid - side) >> 1;
            }
            for (int j = 0; j < n; j++) {
                int bytes = (bps + 7) / 8;
                uint32_t v = (uint32_t)s[j][i] << (bytes * 8 - bps);
                if (bytes == 1) v += 128;      /* 8-bit WAV is unsigned */
                le(v, bytes);
                size += bytes;
            }
        }
        done += bs;
    }
    if (size & 1) putc(0, out);
    rewind(out);
    wav_header(rate, ch, bps, size);
    if (fclose(out)) die("write failed");
    return 0;
}

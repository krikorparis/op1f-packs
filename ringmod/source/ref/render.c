/*
 * render.c — offline test tool: run a WAV file through the MF-102 model.
 *
 *   ./mf102_render in.wav out.wav [freq=0.5] [range=hi|lo] [mix=1] [drive=0.3]
 *                  [rate=0.5] [amount=0] [wave=sine|square] [output=0.5]
 *                  [cnull=0.1] [anull=0.1] [drift=0.3] [noise=0.5]
 *
 * Reads 16/24/32-bit PCM or 32-bit float WAV, any channel count (each channel gets
 * its own MF-102 with identical settings). Writes 24-bit PCM WAV.
 */
#include "mf102.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

static uint32_t rd32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
static uint16_t rd16(const uint8_t *p) { return (uint16_t)(p[0] | p[1] << 8); }

static float *read_wav(const char *path, int *ch, int *sr, long *frames) {
    FILE *f = fopen(path, "rb");
    if (!f) { perror(path); return NULL; }
    fseek(f, 0, SEEK_END); long len = ftell(f); fseek(f, 0, SEEK_SET);
    uint8_t *b = malloc(len);
    if (!b || fread(b, 1, len, f) != (size_t)len) { fclose(f); free(b); return NULL; }
    fclose(f);
    if (len < 12 || memcmp(b, "RIFF", 4) || memcmp(b + 8, "WAVE", 4)) {
        fprintf(stderr, "%s: not a WAV file\n", path); free(b); return NULL;
    }
    int fmt = 0, bits = 0; const uint8_t *data = NULL; uint32_t dlen = 0;
    for (long p = 12; p + 8 <= len;) {
        uint32_t cl = rd32(b + p + 4);
        if (!memcmp(b + p, "fmt ", 4)) {
            fmt = rd16(b + p + 8); *ch = rd16(b + p + 10); *sr = (int)rd32(b + p + 12);
            bits = rd16(b + p + 22);
            if (fmt == 0xFFFE) fmt = rd16(b + p + 32);           /* WAVE_FORMAT_EXTENSIBLE */
        } else if (!memcmp(b + p, "data", 4)) {
            data = b + p + 8; dlen = cl;
            if (p + 8 + (long)dlen > len) dlen = (uint32_t)(len - p - 8);
        }
        p += 8 + cl + (cl & 1);
    }
    if (!data || !*ch || !(fmt == 1 || fmt == 3)) {
        fprintf(stderr, "%s: unsupported WAV (format %d, %d bits)\n", path, fmt, bits);
        free(b); return NULL;
    }
    int bps = bits / 8;
    *frames = dlen / (bps * *ch);
    float *x = malloc(sizeof(float) * *frames * *ch);
    for (long i = 0; i < *frames * *ch; i++) {
        const uint8_t *s = data + i * bps;
        float v = 0;
        if (fmt == 3 && bits == 32) { memcpy(&v, s, 4); }
        else if (bits == 16) v = (int16_t)rd16(s) / 32768.0f;
        else if (bits == 24) v = (float)((int32_t)((uint32_t)s[0] << 8 | (uint32_t)s[1] << 16 | (uint32_t)s[2] << 24) >> 8) / 8388608.0f;
        else if (bits == 32) v = (int32_t)rd32(s) / 2147483648.0f;
        x[i] = v;
    }
    free(b);
    return x;
}

static void wr32(FILE *f, uint32_t v) { uint8_t b[4] = { v, v >> 8, v >> 16, v >> 24 }; fwrite(b, 1, 4, f); }
static void wr16(FILE *f, uint16_t v) { uint8_t b[2] = { v, v >> 8 }; fwrite(b, 1, 2, f); }

static int write_wav24(const char *path, const float *x, int ch, int sr, long frames) {
    FILE *f = fopen(path, "wb");
    if (!f) { perror(path); return 1; }
    uint32_t dlen = (uint32_t)(frames * ch * 3);
    fwrite("RIFF", 1, 4, f); wr32(f, 36 + dlen); fwrite("WAVEfmt ", 1, 8, f);
    wr32(f, 16); wr16(f, 1); wr16(f, ch); wr32(f, sr); wr32(f, sr * ch * 3); wr16(f, ch * 3); wr16(f, 24);
    fwrite("data", 1, 4, f); wr32(f, dlen);
    for (long i = 0; i < frames * ch; i++) {
        float v = x[i] > 1 ? 1 : (x[i] < -1 ? -1 : x[i]);
        int32_t s = (int32_t)(v * 8388607.0f);
        uint8_t b[3] = { s, s >> 8, s >> 16 };
        fwrite(b, 1, 3, f);
    }
    fclose(f);
    return 0;
}

int main(int argc, char **argv) {
    if (argc < 3) {
        fprintf(stderr, "usage: %s in.wav out.wav [freq=0..1] [range=lo|hi] [mix=0..1] "
                        "[drive=0..1] [rate=0..1] [amount=0..1] [wave=sine|square] [output=0..1] "
                        "[cnull=0..1] [anull=0..1] [drift=0..1] [noise=0..1]\n", argv[0]);
        return 1;
    }
    int ch = 0, sr = 0; long frames = 0;
    float *x = read_wav(argv[1], &ch, &sr, &frames);
    if (!x) return 1;

    mf102_t *m = calloc(ch, sizeof(mf102_t));
    for (int c = 0; c < ch; c++) mf102_init(&m[c], (float)sr);
    for (int a = 3; a < argc; a++) {
        char key[32]; char val[32];
        if (sscanf(argv[a], "%31[^=]=%31s", key, val) != 2) { fprintf(stderr, "bad arg %s\n", argv[a]); return 1; }
        int id = -1; float v = (float)atof(val);
        if (!strcmp(key, "drive")) id = MF102_DRIVE;
        else if (!strcmp(key, "mix")) id = MF102_MIX;
        else if (!strcmp(key, "freq")) id = MF102_FREQ;
        else if (!strcmp(key, "range")) { id = MF102_RANGE; v = !strcmp(val, "lo") ? 0.f : 1.f; }
        else if (!strcmp(key, "rate")) id = MF102_RATE;
        else if (!strcmp(key, "amount")) id = MF102_AMOUNT;
        else if (!strcmp(key, "wave")) { id = MF102_LFO_WAVE; v = !strcmp(val, "square") ? 1.f : 0.f; }
        else if (!strcmp(key, "output")) id = MF102_OUTPUT;
        else if (!strcmp(key, "cnull")) id = MF102_CARRIER_NULL;
        else if (!strcmp(key, "anull")) id = MF102_AUDIO_NULL;
        else if (!strcmp(key, "drift")) id = MF102_DRIFT;
        else if (!strcmp(key, "noise")) id = MF102_NOISE;
        if (id < 0) { fprintf(stderr, "unknown parameter %s\n", key); return 1; }
        for (int c = 0; c < ch; c++) mf102_set(&m[c], (mf102_param)id, v);
    }
    /* start with the pots already at their positions (no 10 ms glide at t=0) */
    for (int c = 0; c < ch; c++) mf102_snap(&m[c]);

    float *buf = malloc(sizeof(float) * frames), *y = malloc(sizeof(float) * frames * ch);
    for (int c = 0; c < ch; c++) {
        for (long i = 0; i < frames; i++) buf[i] = x[i * ch + c];
        mf102_process(&m[c], buf, buf, (int)frames, NULL, NULL, NULL);
        for (long i = 0; i < frames; i++) y[i * ch + c] = buf[i];
    }
    int r = write_wav24(argv[2], y, ch, sr, frames);
    fprintf(stderr, "%s: %ld frames, %d ch, %d Hz -> %s  (carrier %.2f Hz, LFO %.2f Hz)\n",
            argv[1], frames, ch, sr, argv[2], mf102_carrier_hz(&m[0]), mf102_lfo_hz(&m[0]));
    free(x); free(buf); free(y); free(m);
    return r;
}

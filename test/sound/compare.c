/* Compares src/wave.c with the original's own loops: when the speaker changes,
 * in T-states. compare ROM TAP */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../rules/z80.h"
#include "../../src/wave.h"
static uint8_t m[65536]; static long long at[400000]; static uint8_t on[400000]; static int n;
uint8_t o8(uint16_t a) { return m[a]; }
static void out(uint16_t p, uint8_t v) { if (!(p & 1) && n < 400000) { at[n] = z.t; on[n++] = v >> 4 & 1; } }
static uint8_t in(uint16_t p) { (void)p; return 0xFF; }
int main(int argc, char **argv)
{
    FILE *f; int i, bad = 0;
    if (argc < 3) return 2;
    f = fopen(argv[2], "rb"); if (!f || fseek(f, 7050, 0) || fread(m + 0x4000, 1, 49152, f) != 49152) return 2; fclose(f);
    f = fopen(argv[1], "rb"); if (!f || fread(m, 1, 16384, f) != 16384) return 2; fclose(f);
    z80_out = out; z80_in = in;
    for (i = 0; i < 28; ++i) {
        long long t = 0, total; long worst = 0; int k = 0; uint16_t d;
        memcpy(z.m, m, 65536); z.sp = 0x8000; z.t = 0; n = 0;
        if (i < 23) { z.a = i; z80_call(0xD7C0, 90000000); wave_noise(i); }
        else { int a = 0x65F6 + 2 * (i - 23); z.h = m[a + 1]; z.l = m[a]; z80_call(0xD9DE, 900000000); wave_tune(i - 22); }
        total = z.t;
        for (; (d = wave_next()) != 0; ++k) {
            if (k < n) { long e = (long)(t - (at[k] - at[0])); if (labs(e) > labs(worst)) worst = e; if (i < 23 && wave_on != on[k]) bad |= 1; }
            t += d;
        }
        if (k != n || labs(worst) > total / 15 + 300) bad |= 2;
        printf("%s %d: %d changes, the original %d, %.2f frames, at most %ld T-states apart%s\n", i < 23 ? "noise" : "tune", i < 23 ? i : i - 22, k, n, total / 69888.0, worst, bad ? "  DIFFERENT" : "");
    }
    return bad;
}

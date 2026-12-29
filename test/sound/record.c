/* Writes what the speaker of the original does for a tune, or for noises, as one
 * byte for each video line: 0 off, 224 on. record TAP OUT tune N | noise N */
#include <stdio.h>
#include <stdlib.h>
#include "../../src/wave.h"
static unsigned char m[65536];
uint8_t o8(uint16_t a) { return m[a]; }
int main(int argc, char **argv)
{
    FILE *f; long left = 224, on = 0; uint16_t t;
    if (argc < 5 || !(f = fopen(argv[1], "rb")) || fseek(f, 7050, 0) || fread(m + 0x4000, 1, 49152, f) != 49152) return 2;
    fclose(f);
    if (argv[3][0] == 't') wave_tune(atoi(argv[4])); else wave_noise(atoi(argv[4]));
    f = fopen(argv[2], "wb");
    while ((t = wave_next()) != 0) {
        long n = t;
        while (n >= left) { fputc((int)(on + (wave_on ? left : 0)), f); n -= left; left = 224; on = 0; }
        left -= n; if (wave_on) on += n;
    }
    fclose(f);
    return 0;
}

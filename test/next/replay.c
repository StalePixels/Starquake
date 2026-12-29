/* Runs src/rules with the clock and the keys of a log from the Next, and compares
 * the state at each pass. replay TAP LOG */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../src/game.h"
#include "../../src/rules/rules.h"
static uint8_t m[65536]; static FILE *f; static char line[2000]; static long passes, rooms;
uint8_t o8(uint16_t a) { return m[a]; }
static void done(int bad) { printf("%s in %ld passes, %ld rooms%s\n", bad ? "DIFFERENT" : "the same", passes, rooms, bad ? "" : line[0] == 'E' ? "" : ", the log stops"); exit(bad); }
static char *want(char k)
{
    for (;;) {
        if (!fgets(line, sizeof line, f)) { line[0] = 0; done(0); }
        if (line[0] == k) return line + 2;
        if (line[0] == 'E') done(0);
        if (line[0] == 'G') { power[line[2] - '0'] = 127; continue; }
        if (line[0] == 'T') continue;
        printf("the log has %s here, not %c, after pass %ld\n", line, k, passes); done(1);
    }
}
static char *hex(char *to, const void *p, int n) { const uint8_t *q = p; while (n--) to += sprintf(to, "%02x", *q++); *to++ = ' '; *to = 0; return to; }
uint16_t clock_now(void) { ++rooms; return atoi(want('C')); }
uint8_t keys_read(void) { return atoi(want('K')); }
void show_frame(void)
{
    char mine[2000], *p = mine, *got = want('P'); int i; unsigned sum = 0;
    ++passes;
    p = hex(p, &room, 2); p = hex(p, &lives, 1); p = hex(p, power, 3); p = hex(p, rnd, 6); p = hex(p, digit, 6); p = hex(p, &blob, 22);
    for (i = 1; i < 6; ++i) { p = hex(p, being + i, 19); --p; }
    *p++ = ' ';
    p = hex(p, &voice, 9);
    for (i = 192; i < 768; ++i) sum = (sum * 3 + (cell[i] & 64) + (cell[i] == 0x64)) % 65521;
    sprintf(p, "%u\n", sum);
    if (strcmp(mine, got)) { printf("pass %ld\n here %s next %s", passes, mine, got); done(1); }
}
void show_room(void) {} void show_wait(uint8_t n) { (void)n; } void show_panel(void) {} void show_noise(uint8_t n) { (void)n; }
void show_scene(uint8_t a, uint8_t b) { (void)a; (void)b; }
uint8_t key_typed(uint8_t a, uint8_t b) { (void)b; done(0); return a; }
static void none(void) {}
int main(int argc, char **argv)
{
    FILE *t;
    if (argc < 3 || !(t = fopen(argv[1], "rb")) || fseek(t, 7050, 0) || fread(m + 0x4000, 1, 49152, t) != 49152) return 2;
    if (!(f = fopen(argv[2], "r"))) { puts("no log"); return 2; }
    rules_game_hook = none;
    rules_boot();
    rules_game();
    done(0);
}

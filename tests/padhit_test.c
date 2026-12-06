/* SPDX-License-Identifier: GPL-3.0-only */
/* SMK-37 Pro pad hits (firmware/hal/smk_input.h smk__pad): the stock detector. Rest noise, vibration and a shaken
 * keyboard play nothing; a hit plays one note with a velocity from its peak, held as long as the pad is pressed and
 * released once after the quiet samples. Built -O2 (the IRQ lock's asm is left out). */
#define BOARD_SMK37 1
#include "smk_input.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int fails, ons, offs;
static void check(int ok, const char *what) { printf("padhit: %-62s %s\n", what, ok ? "ok" : "FAIL"); fails += !ok; }

#define PAD 8u            /* bottom-left: white key 0, note bit 0 */
static uint32_t was;
static void feed(uint32_t raw)
{
    uint32_t now;
    smk__pad(PAD, raw);
    now = fm1_in.pnotes & 1u;
    ons += now && !was;
    offs += !now && was;
    was = now;
}
static void rest(unsigned n, unsigned level, unsigned noise)
{
    while (n--)
        feed(level + (noise ? (unsigned)rand() % (2u * noise + 1u) - noise : 0u));
}
static void reset(void)
{
    memset(&fm1_in, 0, sizeof fm1_in);
    memset(smk_pad_note, 0, sizeof smk_pad_note);
    fm1_in.pad_base[PAD] = 100u;
    ons = offs = 0;
    was = 0;
    rest(400, 10, 0);    /* the gate settles on the rest level (a pad at rest reads near 0) */
}

int main(void)
{
    static const uint16_t HIT[] = {10, 180, 380, 560, 740, 880, 940, 900, 820, 760, 740, 730, 720};
    unsigned i, k;
    srand(37);
    smk_trim_defaults();

    reset();
    rest(5000, 10, 3);
    check(ons == 0, "rest noise (10 +-3): nothing");

    reset();
    for (k = 0; k < 200; k++) {                  /* vibration: lone spikes below and above the floor */
        feed(10 + (unsigned)rand() % 200u);
        feed(k & 1 ? 420 : 250);
        feed(70);
        rest(5, 10, 3);
    }
    check(ons == 0, "vibration: lone spikes up to 420 play nothing");

    reset();
    for (k = 0; k < 300; k++)                    /* a shaken keyboard: the reading jumps up and down, up to 450 */
        feed(k & 1 ? 200 + (unsigned)rand() % 250u : 10 + (unsigned)rand() % 150u);
    check(ons == 0, "a shaken keyboard (zig-zag 10..450): nothing");

    reset();
    for (i = 0; i < sizeof HIT / sizeof HIT[0]; i++)
        feed(HIT[i]);
    check(ons == 1 && offs == 0, "a hit plays one note");
    check(fm1_in.key_vel[SMK_KEY_F3] > 90, "its velocity follows the peak (940: loud)");
    rest(500, 720, 20);
    check(ons == 1 && offs == 0, "held: one note, no re-trigger");
    check(fm1_in.pad_press[PAD] > 0, "held: pressure");
    rest(SMK_PAD_UPJET - 1u, 10, 0);
    check(offs == 0, "released: still on before the quiet samples");
    rest(1, 10, 0);
    check(offs == 1 && fm1_in.pad_press[PAD] == 0, "released: one note off after the quiet samples");
    rest(2000, 10, 3);
    check(ons == 1 && offs == 1, "after the release: rest noise plays nothing");

    reset();
    feed(300); feed(700); feed(450); feed(250);   /* a quick tap: its peak in one sample (2.4 ms) */
    check(ons == 1 && fm1_in.key_vel[SMK_KEY_F3] > 15, "a quick tap (up in 2 samples) plays");
    rest(100, 10, 2);
    check(offs == 1, "and ends");

    reset();
    feed(150); feed(290); feed(200); feed(120);   /* a light quick tap, just over the floor */
    check(ons == 1, "a light quick tap (peak 290) plays");
    rest(100, 10, 2);

    reset();
    for (k = 0; k < 2000; k++) {                 /* a smooth shake, 40 ms a cycle, up to 240: under the floor */
        unsigned ph = k % 16u;
        feed(10 + (ph < 8u ? ph : 16u - ph) * 29u);
    }
    check(ons == 0, "a smooth shake up to 240 (under the floor): nothing");

    reset();
    feed(150); feed(310); feed(330); feed(350); feed(360); feed(330); feed(200);   /* a soft hit */
    check(ons == 1, "a soft hit (peak 360) plays");
    check(fm1_in.key_vel[SMK_KEY_F3] < 50, "softly");
    rest(100, 10, 2);
    check(offs == 1, "and ends");

    reset();
    for (k = 0; k < 4; k++) {                    /* four hits in a row */
        for (i = 0; i < sizeof HIT / sizeof HIT[0]; i++)
            feed(HIT[i]);
        rest(60, 10, 2);
    }
    check(ons == 4 && offs == 4, "four hits in a row: four notes");

    reset();
    for (i = 0; i < 40; i++)                     /* a steady press: rising for 12 windows, 512 by then */
        feed(100 + i * 40u > 900u ? 900u : 100 + i * 40u);
    check(ons == 1, "a steady press plays at the 12th rising window (peak >= 512)");
    rest(100, 10, 2);
    check(offs == 1, "and ends");

    reset();
    for (i = 0; i < 400; i++)                    /* a slow lean: 12 rising windows below 512: swallowed, as the stock */
        feed(80 + i * 2u > 900u ? 900u : 80 + i * 2u);
    rest(100, 10, 2);
    check(ons == 0 && offs == 0, "a slow lean (under 512 at the 12th window) plays nothing (stock)");

    printf("padhit: %s\n", fails ? "FAILED" : "all ok");
    return fails != 0;
}

/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Daniel Zeug */
/* HAKKE 1.0: gabber, hardcore and techno. A straight 16-step sequencer (no swing) with eight song
 * slots that start blank, twelve two-bar drops (or random) that go on to the next section, random tonal patterns in
 * natural minor, per-sound delay, reverb, pan and kick pump, and synthesized voices: the 0.2 Ruffneck gabber sounds
 * plus acid, schranz and industrial techno ones for 134-150 BPM. Black keys perform: rolls, kick stop, drop, tape
 * stop, stutter, filter, horn, dive, crush. Drums render on the first core, the tonal voices on the second (or the
 * first, when there is only one). Part of the unity build: gfx.c and announce.c are in scope. */
#include "fastmath.h"

#define SR 44100.0f
#define ISR (1.0f / 44100.0f)
#define NSTEP 16
#define NPAT 4
#define TPS 12                            /* ticks a step: 16th = 12, 32nd = 6, 64th = 3 */

enum { P_KICK, P_SNARE, P_CLAP, P_HAT, P_OPEN, P_PERC, P_HOOVER, P_STAB, P_LEAD, P_FX, NP };
enum { EV_CRASH = NP, EV_HORN, EV_RISER, EV_TOM };
static const char *const PART_NAME[NP] = {"KICK", "SNARE", "CLAP", "HAT", "OPEN", "BREAK", "HOOVER", "STAB", "LEAD", "FX"};

/* ------------------------------------------------------------------ models --- */
typedef struct { const char *name; float fs, pdec, hold, dec, drive, g2, bias, lp, click, fuzz, rum; } kickm_t;   /* rum: the techno rumble under it */
static const kickm_t KICKM[] = {          /* measured on the records: ~50 Hz, a body ringing about three 16ths */
    {"RUFF 95", 800.0f, 0.016f, 0.040f, 0.17f, 14.0f, 1.8f, 0.00f, 3800.0f, 0.35f, 0.0f, 0.0f},
    {"HUMANOID", 900.0f, 0.015f, 0.050f, 0.19f, 20.0f, 2.2f, 0.08f, 3000.0f, 0.30f, 0.10f, 0.0f},
    {"BOUNCY", 600.0f, 0.020f, 0.025f, 0.14f, 9.0f, 1.5f, 0.00f, 4500.0f, 0.45f, 0.0f, 0.0f},
    {"POWER", 1100.0f, 0.013f, 0.045f, 0.18f, 24.0f, 2.4f, 0.10f, 3400.0f, 0.35f, 0.15f, 0.0f},
    {"909 DRIVE", 420.0f, 0.020f, 0.030f, 0.20f, 7.0f, 1.6f, 0.00f, 6000.0f, 0.45f, 0.0f, 0.0f},
    {"ROTTERDAM", 1300.0f, 0.013f, 0.060f, 0.19f, 26.0f, 2.6f, 0.00f, 3200.0f, 0.30f, 0.0f, 0.0f},
    /* techno, 134-150: */
    {"TECHNO 909", 320.0f, 0.022f, 0.010f, 0.30f, 2.2f, 1.2f, 0.00f, 7000.0f, 0.50f, 0.0f, 0.0f},
    {"RUMBLE", 520.0f, 0.016f, 0.015f, 0.22f, 4.0f, 1.4f, 0.00f, 2400.0f, 0.40f, 0.0f, 0.85f},
    {"INDUSTRIAL", 700.0f, 0.012f, 0.020f, 0.16f, 12.0f, 2.0f, 0.05f, 5000.0f, 0.60f, 0.25f, 0.0f},
    {"SCHRANZ", 520.0f, 0.014f, 0.030f, 0.12f, 18.0f, 2.2f, 0.00f, 2600.0f, 0.50f, 0.05f, 0.0f},
    {"ACID THUMP", 380.0f, 0.020f, 0.020f, 0.20f, 5.0f, 1.5f, 0.00f, 4000.0f, 0.55f, 0.0f, 0.3f},
    {"808 BOOM", 180.0f, 0.045f, 0.000f, 0.85f, 1.6f, 1.0f, 0.00f, 3000.0f, 0.15f, 0.0f, 0.0f},
};
typedef struct { const char *name; float f, tdec, ndec, tmix, nmix, hp, drive; int kind; } snarem_t;   /* kind 1 rim, 2 amiga, 3 metal */
static const snarem_t SNAREM[] = {
    {"BREAK SNR", 230.0f, 0.05f, 0.12f, 0.55f, 0.70f, 2000.0f, 2.2f, 0},
    {"RUFF SNARE", 210.0f, 0.07f, 0.15f, 0.60f, 0.65f, 1100.0f, 5.0f, 0},
    {"HIPHOP", 180.0f, 0.09f, 0.20f, 0.65f, 0.60f, 900.0f, 2.5f, 0},
    {"909 SNARE", 190.0f, 0.08f, 0.16f, 0.55f, 0.60f, 1200.0f, 1.6f, 0},
    {"AMIGA", 200.0f, 0.07f, 0.13f, 0.55f, 0.60f, 1500.0f, 2.5f, 2},
    {"RIMSHOT", 455.0f, 0.03f, 0.02f, 0.90f, 0.15f, 3000.0f, 7.0f, 1},
    {"TECHNO SNR", 200.0f, 0.05f, 0.10f, 0.40f, 0.80f, 1800.0f, 1.4f, 0},
    {"NOISE SNR", 180.0f, 0.02f, 0.18f, 0.15f, 1.00f, 900.0f, 6.0f, 0},
    {"808 SNARE", 240.0f, 0.06f, 0.09f, 0.60f, 0.45f, 2500.0f, 1.2f, 0},
    {"METAL SNR", 330.0f, 0.12f, 0.08f, 0.75f, 0.40f, 1500.0f, 3.0f, 3},
};
typedef struct { const char *name; float f, spacing, bdec, tail, drive; int bursts; } clapm_t;
static const clapm_t CLAPM[] = {
    {"909 CLAP", 1100.0f, 0.009f, 0.004f, 0.10f, 1.6f, 4},
    {"DIST CLAP", 1300.0f, 0.009f, 0.004f, 0.12f, 8.0f, 4},
    {"BIG CLAP", 1000.0f, 0.012f, 0.005f, 0.24f, 2.2f, 4},
    {"TIGHT", 1500.0f, 0.006f, 0.003f, 0.05f, 3.0f, 2},
    {"TECHNO CLAP", 1200.0f, 0.010f, 0.004f, 0.20f, 1.4f, 3},
    {"WAREHOUSE", 900.0f, 0.014f, 0.006f, 0.42f, 3.0f, 4},
    {"808 CLAP", 1000.0f, 0.008f, 0.003f, 0.12f, 1.2f, 3},
};
typedef struct { const char *name; float metal, noise, dec, hp, drive, scale, atk; } hatm_t;
static const hatm_t HATM[] = {
    {"909 CLOSED", 0.60f, 0.45f, 0.040f, 7000.0f, 1.0f, 1.0f, 0.0f},
    {"DIST HAT", 0.70f, 0.50f, 0.050f, 6000.0f, 6.0f, 1.0f, 0.0f},
    {"TICK", 0.20f, 0.80f, 0.012f, 9000.0f, 1.0f, 1.0f, 0.0f},
    {"SHAKER", 0.00f, 0.90f, 0.060f, 6000.0f, 1.0f, 1.0f, 0.004f},
    {"808 CLOSED", 0.90f, 0.10f, 0.030f, 7500.0f, 1.0f, 1.35f, 0.0f},
    {"SCHRANZ HAT", 0.50f, 0.60f, 0.090f, 5000.0f, 8.0f, 1.0f, 0.0f},
    {"NOISE TICK", 0.00f, 1.00f, 0.020f, 10000.0f, 2.5f, 1.0f, 0.0f},
};
static const hatm_t OPENM[] = {
    {"909 OPEN", 0.60f, 0.45f, 0.30f, 7000.0f, 1.0f, 1.0f, 0.0f},
    {"RIDE", 0.85f, 0.15f, 0.80f, 5000.0f, 1.0f, 1.35f, 0.0f},
    {"DIST OPEN", 0.70f, 0.50f, 0.25f, 6000.0f, 6.0f, 1.0f, 0.0f},
    {"CRASH", 0.45f, 0.75f, 1.20f, 4000.0f, 1.5f, 1.1f, 0.0f},
    {"TECHNO RIDE", 0.90f, 0.10f, 0.50f, 6000.0f, 1.0f, 1.35f, 0.0f},
    {"808 OPEN", 0.90f, 0.10f, 0.25f, 7000.0f, 1.0f, 1.35f, 0.0f},
    {"SIZZLE", 0.30f, 0.80f, 0.35f, 8000.0f, 3.0f, 1.0f, 0.010f},
};
typedef struct { const char *name; int kind; float f, fs, pdec, dec, drive; } percm_t;   /* kind 0 sine drop, 1 fm, 2 noise, 4 cowbell */
static const percm_t PERCM[] = {          /* kind 3: a breakbeat kit, the step's note picks the hit (0 kick, 1 snare, 2 hat) */
    {"AMEN KIT", 3, 200.0f, 1.0f, 0.0f, 0.13f, 2.0f},
    {"THINK KIT", 3, 240.0f, 1.0f, 0.0f, 0.09f, 2.6f},
    {"FUNKY KIT", 3, 185.0f, 1.0f, 0.0f, 0.16f, 1.6f},
    {"909 TOM", 0, 150.0f, 1.6f, 0.030f, 0.25f, 2.0f},
    {"ZAP", 0, 120.0f, 25.0f, 0.025f, 0.12f, 1.5f},
    {"METAL", 1, 330.0f, 1.0f, 0.0f, 0.30f, 2.0f},
    {"CLANK", 1, 520.0f, 1.0f, 0.0f, 0.12f, 3.0f},
    {"IND HIT", 2, 600.0f, 1.0f, 0.0f, 0.18f, 6.0f},
    {"BONGO", 0, 320.0f, 1.4f, 0.010f, 0.12f, 1.2f},
    {"COWBELL", 4, 540.0f, 1.0f, 0.0f, 0.20f, 1.5f},
};
typedef struct { const char *name; float l1, l2, l3, l4, pwm, lfo, pdepth, ptime, glide, cut, oct, rel, chorus, drive, rdive; int lofi; } hoovm_t;
static const hoovm_t HOOVM[] = {
    {"WHAT THE", 0.60f, 0.40f, 0.50f, 0.00f, 0.35f, 6.5f, 12.0f, 0.12f, 0.05f, 5000.0f, 12.0f, 0.08f, 0.8f, 1.5f, 0.0f, 0},
    {"DOMINATOR", 0.70f, 0.30f, 0.60f, 0.10f, 0.45f, 5.0f, 24.0f, 0.20f, 0.08f, 3500.0f, 0.0f, 0.12f, 1.0f, 2.0f, 12.0f, 0},
    {"MENTASM", 0.60f, 0.50f, 0.20f, 0.40f, 0.45f, 8.0f, 7.0f, 0.06f, 0.03f, 7000.0f, 12.0f, 0.10f, 1.0f, 1.8f, 0.0f, 0},
    {"PIERCER", 0.50f, 0.50f, 0.00f, 0.60f, 0.30f, 9.0f, 5.0f, 0.04f, 0.02f, 9000.0f, 24.0f, 0.06f, 0.6f, 2.5f, 0.0f, 1},
    {"TEARING", 0.80f, 0.20f, 0.50f, 0.20f, 0.48f, 3.5f, 12.0f, 0.25f, 0.12f, 4000.0f, 12.0f, 0.10f, 0.9f, 3.0f, 0.0f, 0},
    {"DIVE", 0.70f, 0.30f, 0.50f, 0.00f, 0.40f, 6.0f, 0.0f, 0.10f, 0.05f, 5000.0f, 12.0f, 0.30f, 0.8f, 1.5f, 24.0f, 0},
    {"DARK HOOV", 0.70f, 0.40f, 0.60f, 0.00f, 0.30f, 2.0f, 5.0f, 0.15f, 0.10f, 1800.0f, 0.0f, 0.15f, 0.7f, 2.5f, 0.0f, 0},
    {"SCREECH", 0.50f, 0.40f, 0.00f, 0.50f, 0.48f, 11.0f, 0.0f, 0.05f, 0.02f, 8000.0f, 24.0f, 0.05f, 0.3f, 3.5f, 0.0f, 0},
};
typedef struct { const char *name; int8_t iv[4]; int nn, wave; float det, chi, clo, fdec, adec, res, drive, noise, pdrop, oct, chorus; } stabm_t;
static const stabm_t STABM[] = {
    {"RAVE MINOR", {0, 3, 7, 12}, 4, 0, 0.012f, 6000.0f, 600.0f, 0.12f, 0.25f, 0.30f, 1.5f, 0.0f, 0.0f, 12.0f, 0.5f},
    {"HAPPY MAJOR", {0, 4, 7, 12}, 4, 0, 0.012f, 7000.0f, 800.0f, 0.12f, 0.25f, 0.25f, 1.3f, 0.0f, 0.0f, 12.0f, 0.5f},
    {"FIFTHS", {0, 7, 12, 19}, 4, 0, 0.008f, 4000.0f, 400.0f, 0.15f, 0.30f, 0.40f, 2.0f, 0.0f, 0.0f, 0.0f, 0.4f},
    {"ORGAN", {0, 3, 7, 0}, 3, 1, 0.0f, 3000.0f, 3000.0f, 1.00f, 0.35f, 0.10f, 1.2f, 0.0f, 0.0f, 12.0f, 0.3f},
    {"ORCH HIT", {0, 7, 12, 16}, 4, 0, 0.020f, 8000.0f, 1500.0f, 0.08f, 0.30f, 0.20f, 1.8f, 0.5f, 2.0f, 12.0f, 0.3f},
    {"JUNO", {0, 3, 7, 10}, 4, 2, 0.0f, 3000.0f, 500.0f, 0.20f, 0.30f, 0.30f, 1.3f, 0.0f, 0.0f, 12.0f, 1.0f},
    {"JUNO TEAR", {0, 7, 12, 15}, 4, 0, 0.020f, 5500.0f, 700.0f, 0.15f, 0.35f, 0.35f, 2.5f, 0.0f, 1.2f, 12.0f, 1.0f},
    {"INDUSTRIAL", {0, 1, 6, 12}, 4, 0, 0.030f, 2500.0f, 300.0f, 0.10f, 0.20f, 0.85f, 4.0f, 0.0f, 0.0f, 0.0f, 0.2f},
    {"DUB CHORD", {0, 3, 7, 10}, 4, 0, 0.006f, 2200.0f, 300.0f, 0.10f, 0.35f, 0.20f, 1.2f, 0.0f, 0.0f, 12.0f, 0.3f},
    {"SCHRANZ", {0, 7, 12, 0}, 3, 2, 0.030f, 3500.0f, 900.0f, 0.05f, 0.12f, 0.50f, 5.0f, 0.15f, 0.0f, 0.0f, 0.0f},
    {"METAL STAB", {0, 6, 11, 13}, 4, 1, 0.020f, 6000.0f, 1200.0f, 0.04f, 0.18f, 0.60f, 3.5f, 0.10f, 0.0f, 12.0f, 0.0f},
};
enum { L_SCREAM, L_ACID, L_AMIGA, L_BELL, L_PIANO, L_FARP, L_ACIDSQ, L_BASS, L_BLIP };
typedef struct { const char *name; int kind; float oct, cut, res, drive, rel; } leadm_t;
static const leadm_t LEADM[] = {
    {"SCREAM SAW", L_SCREAM, 24.0f, 3500.0f, 0.50f, 3.0f, 0.08f},
    {"FILTER ARP", L_FARP, 24.0f, 950.0f, 0.70f, 1.8f, 0.05f},
    {"ACID", L_ACID, 12.0f, 300.0f, 0.88f, 2.0f, 0.03f},
    {"AMIGA CHIP", L_AMIGA, 24.0f, 0.0f, 0.0f, 1.0f, 0.03f},
    {"HAUNT BELL", L_BELL, 24.0f, 0.0f, 0.0f, 1.0f, 1.20f},
    {"RAVE PIANO", L_PIANO, 24.0f, 0.0f, 0.0f, 1.0f, 0.90f},
    {"303 SQUARE", L_ACIDSQ, 12.0f, 280.0f, 0.86f, 2.2f, 0.03f},
    {"ACID DIST", L_ACID, 12.0f, 240.0f, 0.92f, 6.0f, 0.03f},
    {"RUMBLE BASS", L_BASS, 0.0f, 420.0f, 0.30f, 2.0f, 0.04f},
    {"BLIP SEQ", L_BLIP, 24.0f, 0.0f, 0.0f, 1.0f, 0.12f},
};
enum { F_POING, F_HORN, F_SIREN, F_LASER, F_ALARM, F_RISER, F_ROBOT, F_NOISEUP, F_DOWN, F_IMPACT };
static const char *const FXM[] = {"POING", "AIR HORN", "SIREN", "LASER", "ALARM", "RISER", "ROBOT", "NOISE UP", "DOWNLIFT", "IMPACT"};
#define NMODEL(a) ((int)(sizeof(a) / sizeof((a)[0])))
static const uint8_t NMOD[NP] = {NMODEL(KICKM), NMODEL(SNAREM), NMODEL(CLAPM), NMODEL(HATM), NMODEL(OPENM),
                                 NMODEL(PERCM), NMODEL(HOOVM), NMODEL(STABM), NMODEL(LEADM), NMODEL(FXM)};
static const char *model_name(int p, int m)
{
    switch (p) {
    case P_KICK: return KICKM[m].name;
    case P_SNARE: return SNAREM[m].name;
    case P_CLAP: return CLAPM[m].name;
    case P_HAT: return HATM[m].name;
    case P_OPEN: return OPENM[m].name;
    case P_PERC: return PERCM[m].name;
    case P_HOOVER: return HOOVM[m].name;
    case P_STAB: return STABM[m].name;
    case P_LEAD: return LEADM[m].name;
    default: return FXM[m];
    }
}
/* the fresh song's sends: a little room on the snares, claps and tonal parts, none on the kick and hats */
static const uint8_t VERB0[NP] = {0, 30, 60, 0, 20, 40, 24, 60, 50, 60};

/* --------------------------------------------------------------- settings --- */
/* A song: its sounds, its four patterns and its mix. Eight of them, each its own store object (flash, CRC-checked,
 * torn-write safe); the settings object keeps only which song was open last. A song never saved starts blank. */
#define SET_MAGIC 0x484B4533u            /* "HKE3" */
#define BOOT_MAGIC 0x484B4253u           /* "HKBS" */
#define NSONG 8
static const char *const SONG_NAME[8] = {"SONG 1", "SONG 2", "SONG 3", "SONG 4", "SONG 5", "SONG 6", "SONG 7", "SONG 8"};
#define NDROP 12
enum { DT_16, DT_8T, DT_8, DT_D8, NDT };
static const char *const DT_NAME[NDT] = {"1/16", "1/8T", "1/8", "3/16"};
static const float DT_STEPS[NDT] = {1.0f, 4.0f / 3.0f, 2.0f, 3.0f};
typedef struct { uint8_t model, level, decay, drive, echo, verb, pump, rsv; int8_t tune, pan; } part_t;
typedef struct {
    uint32_t magic;
    uint8_t song, bpm, root, drive, filt, space, autom, pat;
    uint16_t mutes;
    uint8_t vel_new, drop, dtime, dfb, vsize, rsv2;
    part_t part[NP];
    uint8_t vel[NPAT][NP][NSTEP];        /* bit 7: hold to the next note (tonal parts) */
    int8_t note[NPAT][NP][NSTEP];        /* semitones from the root */
} settings_t;
_Static_assert(sizeof(settings_t) <= PLAT_STORE_MAX, "a song must fit one store object");
typedef struct { uint32_t magic; uint8_t song, rsv[3]; } bootrec_t;   /* OBJ_SETTINGS: the song open last */
static settings_t set;
static uint8_t set_dirty;
static uint8_t song_used[NSONG];         /* a song saved in that slot */

/* ----------------------------------------------------------------- styles --- */
#ifdef PLAT_HOST   /* the 0.2 Ruffneck styles: for the host demo and measurements only; the device starts blank */
/* each pattern is ten groups of 16 steps, in part order KICK SNARE CLAP HAT OPEN PERC HOOVER STAB LEAD FX.
 * velocity: . off, o 64, x 100, X 127, L 100 held to the next note, M 127 held.
 * notes: 0-9 then a=10 .. o=24 semitones up; A=-1 .. L=-12 down; . is 0 */
typedef struct {
    const char *name, *about;
    uint8_t bpm, root, drive, filt, space;
    uint8_t model[NP], level[NP], decay[NP], echo[NP];
    const char *v[NPAT], *n[NPAT];
} style_t;
#define E "................"
static const style_t STYLES[] = {
    {"HUMANOID", "Knightvision, Ruffneck 1995: acid, robots, breaks", 175, 7, 45, 100, 30,
     {1, 1, 1, 0, 0, 0, 4, 6, 2, 6}, {70, 62, 50, 62, 50, 62, 60, 58, 74, 60}, {50, 50, 50, 45, 40, 50, 10, 50, 40, 100}, {0, 10, 10, 0, 0, 15, 15, 25, 25, 30},
     {"x...x...x...x..." "................" "................" "o.x.o.x.o.x.o.x." "................" "................" "................" "................" "X.xxLxx.XxLx.xXx" "L...............",
      "x...x...x...x..." "....x..g....x..g" "................" "o.x.o.x.o.x.o.x." "..x...x...x...x." "..x.X..o.ox.X..o" "................" "................" "X.xxLxx.XxLx.xXx" "................",
      "................" "................" "................" "o.x.o.x.o.x.o.x." "................" "..x.X..ogox.X.oo" "................" "x.....x.....x..." "................" "L...............",
      "X...X...X...X..." "....x..g....x..g" "....x.......x..." "o.x.o.x.o.x.o.x." "..x...x...x...x." "..x.X..ogox.X.oo" "L.....L.....L.L." "................" "X.xxLxx.XxLx.xXx" "................"},
     {"................" "................" "................" "................" "................" "................" "................" "................" "0.0c0a0.03c7.587" "0...............",
      "................" "................" "................" "................" "................" "..0.1..1.10.1..1" "................" "................" "0.0c0a0.03c7.587" "................",
      "................" "................" "................" "................" "................" "..0.1..1210.1.21" "................" "0.....0.....8..." "................" "0...............",
      "................" "................" "................" "................" "................" "..0.1..1210.1.21" "0.....8.....7.5." "................" "0.0c0a0.03cf.hj7" "................"}},
    {"GET ON DOWN", "Predator vs Wedlock, Ruffneck 1995: breaks, filtered arps", 175, 7, 40, 100, 30,
     {2, 0, 3, 2, 0, 1, 1, 5, 1, 3}, {70, 66, 50, 46, 42, 62, 58, 58, 64, 50}, {50, 50, 50, 50, 40, 50, 10, 50, 25, 40}, {0, 10, 0, 0, 0, 15, 15, 25, 30, 30},
     {"x...x...x...x..." "................" "................" "x.x.x.x.x.x.x.x." "................" "................" "................" "................" "xoxoxoxoxoxoxoxo" "................",
      "x...x...x...x..." "....X..g..x.g.x." "................" "x.x.x.x.x.x.x.x." "..x...x...x...x." "..x..g.x.g.x.g.g" "................" "................" "xoxoxoxoxoxoxoxo" "................",
      "................" "....X..g..x.g.x." "................" "x.x.x.x.x.x.x.x." "................" "..x..g.x.g.x.g.g" "................" "x.......x......." "xoxoxoxoxoxoxoxo" "................",
      "X...X...X...X..." "....X..g..x.g.x." "................" "x.x.x.x.x.x.x.x." "..x...x...x...x." "..x..g.x.g.x.g.g" "L.......L...L..." "................" "xoxoxoxoxoxoxoxo" "..............x."},
     {"................" "................" "................" "................" "................" "................" "................" "................" "07cf07cf8cfk7cfj" "................",
      "................" "................" "................" "................" "................" "..0..1.0.1.0.1.1" "................" "................" "07cf07cf8cfk7cfj" "................",
      "................" "................" "................" "................" "................" "..0..1.0.1.0.1.1" "................" "0.......8......." "07cf07cf8cfk7cfj" "................",
      "................" "................" "................" "................" "................" "..0..1.0.1.0.1.1" "0.......8...7..." "................" "07cf07cf8cfk7cfj" "..............c."}},
    {"FILLED POWER", "Predator, Ruffneck 1996: hoovers, Juno, 186 BPM", 186, 8, 50, 100, 30,
     {3, 1, 2, 1, 0, 0, 1, 6, 0, 1}, {70, 64, 55, 42, 42, 60, 62, 60, 56, 55}, {50, 50, 50, 45, 40, 50, 10, 50, 40, 40}, {0, 10, 10, 0, 0, 15, 15, 25, 30, 20},
     {"x...x...x...x..." "................" "................" "o.x.o.x.o.x.o.x." "................" "................" "................" "x.......x......." "................" "................",
      "x...x...x...x..." "....x.....x....." "................" "o.x.o.x.o.x.o.x." "..x...x...x...x." "..x.X..o.ox.X..o" "................" "x..x..x...x..x.." "................" "................",
      "................" "................" "................" "o.x.o.x.o.x.o.x." "................" "..x.X..ogox.X.oo" "L..............." "................" "L.......L......." "................",
      "X...X...X...X..." "....x.....x....." "............x..." "o.x.o.x.o.x.o.x." "..x...x...x...x." "..x.X..o.ox.X..o" "L..L..L.L..L..L." "................" "x...x...x.x.x..." "................"},
     {"................" "................" "................" "................" "................" "................" "................" "0.......7......." "................" "................",
      "................" "................" "................" "................" "................" "..0.1..1.10.1..1" "................" "0..0..3...5..3.." "................" "................",
      "................" "................" "................" "................" "................" "..0.1..1210.1.21" "0..............." "................" "c.......f......." "................",
      "................" "................" "................" "................" "................" "..0.1..1.10.1..1" "0..0..3.0..0..A." "................" "c...f...j.h.f..." "................"}},
    {"ARTCORE 96", "Ruffneck artcore: breaks, Juno, haunting bells", 180, 9, 45, 100, 40,
     {0, 0, 0, 0, 1, 2, 2, 5, 4, 4}, {70, 62, 52, 46, 38, 62, 58, 58, 58, 45}, {50, 50, 50, 45, 50, 50, 8, 50, 60, 60}, {0, 10, 10, 0, 0, 15, 15, 25, 35, 25},
     {"x...x...x...x..." "................" "................" "x.x.x.x.x.x.x.x." "................" "................" "................" "................" "x.....x.....x..." "................",
      "x...x...x...x..." "....x.......x..." "................" "x.x.x.x.x.x.x.x." "..x...x...x...x." "..x.X.g..xx.X.g." "................" "x..x..x...x..x.." "x.....x.....x..." "................",
      "................" "................" "................" "x.x.x.x.x.x.x.x." "................" "..x.X.g..xx.X.g." "................" "x.......x......." "x..x..x.x...x..." "................",
      "X...X...X...X..." "....x.......x..." "....x.......x..." "x.x.x.x.x.x.x.x." "..x...x...x...x." "..x.X.g..xx.X.g." "L..L..L.L..L..L." "x..x..x...x..x.." "................" "L..............."},
     {"................" "................" "................" "................" "................" "................" "................" "................" "c.....f.....h..." "................",
      "................" "................" "................" "................" "................" "..0.1.1..00.1.1." "................" "0..0..3...5..3.." "c.....f.....h..." "................",
      "................" "................" "................" "................" "................" "..0.1.1..00.1.1." "................" "0.......8......." "c..f..h.j...h..." "................",
      "................" "................" "................" "................" "................" "..0.1.1..00.1.1." "0..0..3.0..0..A." "0..0..3...5..3.." "................" "0..............."}},
};
#undef E
#define NSTYLE ((int)(sizeof STYLES / sizeof STYLES[0]))

static int vel_code(char c)
{
    switch (c) {
    case 'g': return 40;
    case 'o': return 64;
    case 'x': return 100;
    case 'X': return 127;
    case 'L': return 100 | 0x80;
    case 'M': return 127 | 0x80;
    default: return 0;
    }
}
static int note_code(char c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'o')
        return 10 + (c - 'a');
    if (c >= 'A' && c <= 'L')
        return -1 - (c - 'A');
    return 0;
}
#endif

/* a blank song: a Rotterdam kit dialled in (the sounds of 0.2's HUMANOID), every step empty */
static const uint8_t KIT_MODEL[NP] = {1, 1, 1, 0, 0, 0, 4, 6, 2, 6};
static const uint8_t KIT_LEVEL[NP] = {70, 62, 50, 62, 50, 62, 60, 58, 74, 60};
static const uint8_t KIT_DECAY[NP] = {50, 50, 50, 45, 40, 50, 10, 50, 40, 100};
static const uint8_t KIT_ECHO[NP] = {0, 10, 10, 0, 0, 15, 15, 25, 25, 30};
static void song_blank(int song)
{
    int p;
    memset(&set, 0, sizeof set);
    set.magic = SET_MAGIC;
    set.song = (uint8_t)song;
    set.bpm = 175;
    set.root = 7;
    set.drive = 45;
    set.filt = 100;
    set.space = 30;
    set.vel_new = 100;
    set.drop = 0;
    set.dtime = DT_D8;
    set.dfb = 42;
    set.vsize = 52;
    for (p = 0; p < NP; p++) {
        set.part[p].model = KIT_MODEL[p];
        set.part[p].level = KIT_LEVEL[p];
        set.part[p].decay = KIT_DECAY[p];
        set.part[p].echo = KIT_ECHO[p];
        set.part[p].verb = VERB0[p];
        set.part[p].drive = 50;
    }
}
#ifdef PLAT_HOST
static void style_load(int s)              /* the host's demo: a 0.2 style into the song open */
{
    const style_t *st = &STYLES[s];
    int p, k, i;
    set.bpm = st->bpm;
    set.root = st->root;
    set.drive = st->drive;
    set.filt = st->filt;
    set.space = st->space;
    for (p = 0; p < NP; p++) {
        set.part[p].model = st->model[p];
        set.part[p].level = st->level[p];
        set.part[p].decay = st->decay[p];
        set.part[p].echo = st->echo[p];
        set.part[p].drive = 50;
        set.part[p].tune = 0;
    }
    for (k = 0; k < NPAT; k++) {
        const char *v = st->v[k], *n = st->n[k];
        for (p = 0; p < NP; p++)
            for (i = 0; i < NSTEP; i++) {
                set.vel[k][p][i] = (uint8_t)(v ? vel_code(v[p * NSTEP + i]) : 0);
                set.note[k][p][i] = (int8_t)(n ? note_code(n[p * NSTEP + i]) : 0);
            }
    }
}
#endif
static int settings_ok(void)
{
    int p;
    if (set.magic != SET_MAGIC || set.song >= NSONG || set.bpm < 100 || set.bpm > 250 || set.root > 11 || set.pat >= NPAT
        || set.dtime >= NDT || set.dfb > 90 || set.vsize > 100 || set.drop > NDROP)
        return 0;
    for (p = 0; p < NP; p++)
        if (set.part[p].model >= NMOD[p] || set.part[p].level > 100 || set.part[p].decay > 100 || set.part[p].verb > 100
            || set.part[p].pump > 100 || set.part[p].pan < -50 || set.part[p].pan > 50)
            return 0;
    return 1;
}
static int song_load(int song)             /* 1: loaded; 0: none saved there (a blank song) */
{
    if (plat_store_load(OBJ_SONG0 + (uint32_t)song, &set, sizeof set) == (int)sizeof set && settings_ok() && set.song == song) {
        song_used[song] = 1;
        return 1;
    }
    song_blank(song);
    return 0;
}
static void boot_rec_save(void)            /* which song the next power-on opens */
{
    bootrec_t b, o;
    if (plat_store_load(OBJ_SETTINGS, &o, sizeof o) == (int)sizeof o && o.magic == BOOT_MAGIC && o.song == set.song)
        return;
    memset(&b, 0, sizeof b);
    b.magic = BOOT_MAGIC;
    b.song = set.song;
    plat_store_save(OBJ_SETTINGS, &b, sizeof b);
}
static int song_save(void)                 /* 0: saved, and read back the same */
{
    static settings_t chk;
    if (plat_store_save(OBJ_SONG0 + set.song, &set, sizeof set) != 0)
        return -1;
    if (plat_store_load(OBJ_SONG0 + set.song, &chk, sizeof chk) != (int)sizeof chk || memcmp(&chk, &set, sizeof set))
        return -2;
    song_used[set.song] = 1;
    boot_rec_save();
    return 0;
}
static void settings_load(void)            /* the power-on: the song open last, as saved */
{
    bootrec_t b;
    int i, song = 0;
    for (i = 0; i < NSONG; i++)
        song_used[i] = plat_store_size(OBJ_SONG0 + (uint32_t)i) == (int)sizeof set;
    if (plat_store_load(OBJ_SETTINGS, &b, sizeof b) == (int)sizeof b && b.magic == BOOT_MAGIC && b.song < NSONG)
        song = b.song;
    song_load(song);
}

/* ------------------------------------------------------------- dsp helpers --- */
static uint32_t rng1 = 0x9E3779B9u, rng2 = 0x2545F491u;
static inline float noise1(void)
{
    rng1 ^= rng1 << 13;
    rng1 ^= rng1 >> 17;
    rng1 ^= rng1 << 5;
    return (float)(int32_t)rng1 * 4.656612873e-10f;
}
static inline float noise2(void)
{
    rng2 ^= rng2 << 13;
    rng2 ^= rng2 >> 17;
    rng2 ^= rng2 << 5;
    return (float)(int32_t)rng2 * 4.656612873e-10f;
}
static inline float clip1(float x) { return x > 1.0f ? 1.0f : x < -1.0f ? -1.0f : x; }
static inline float dk(float t) { return t <= 0.0f ? 0.0f : fm_expf(-ISR / t); }   /* exp decay a sample */
static inline float lpk(float hz) { return 1.0f - fm_expf(-FM_TWO_PI * hz * ISR); }
static inline float mtof(float m) { return 440.0f * fm_exp2f((m - 69.0f) / 12.0f); }
static inline float frac(float x) { return x - fm_floorf(x); }

typedef struct { float lp, bp; } svf_t;   /* Chamberlin, used below SR/8 */
static inline float svf_lp(svf_t *s, float x, float f, float q)
{
    float hp = x - s->lp - q * s->bp;
    s->bp += f * hp;
    s->lp += f * s->bp;
    return s->lp;
}
static inline float svf_f(float hz)
{
    if (hz > 5500.0f)
        hz = 5500.0f;
    return 2.0f * fm_sinf(FM_PI * hz * ISR);
}

/* ------------------------------------------------------------------- events --- */
typedef struct { uint16_t off; uint8_t part, vel; int8_t note; uint8_t tie; uint32_t gate; } ev_t;
#define NEV 48
static ev_t evs[NEV];
static int nev;
static void ev_add(uint32_t off, int part, int vel, int note, int tie, uint32_t gate)
{
    if (nev >= NEV)
        return;
    evs[nev].off = (uint16_t)off;
    evs[nev].part = (uint8_t)part;
    evs[nev].vel = (uint8_t)vel;
    evs[nev].note = (int8_t)note;
    evs[nev].tie = (uint8_t)tie;
    evs[nev].gate = gate;
    nev++;
}

/* ------------------------------------------------------------------ drums --- */
typedef struct { const kickm_t *m; float ph, fe, pd, fk, amp, ak, hold, cl, clk, lp, lpc, vel, rel, out, len, post, pk, rt, r1, r2; int on; } kick_t;
static kick_t kv[2];
static int kcur;
static float kick_hz(int note)
{
    int pc = set.root, m = 28 + ((pc - 4 + 12) % 12);
    return mtof((float)(m + note + set.part[P_KICK].tune));
}
static void kick_trig(int vel, int note)
{
    kick_t *o = &kv[kcur], *k;
    const kickm_t *m = &KICKM[set.part[P_KICK].model];
    float dsc = 0.4f + 1.2f * (float)set.part[P_KICK].decay / 100.0f;
    if (o->on)
        o->rel = 0.992f;                  /* the old one fades in about 3 ms */
    kcur ^= 1;
    k = &kv[kcur];
    k->m = m;
    k->ph = 0.0f;
    k->fe = kick_hz(note);
    k->pd = m->fs - k->fe;
    k->fk = dk(m->pdec);
    k->amp = 1.0f;
    k->hold = m->hold * SR;
    k->ak = dk(m->dec * dsc);
    k->len = (m->hold + m->dec * dsc * 1.1f + m->rum * 0.22f * dsc) * SR;   /* the distortion holds the body up; this cuts it off */
    k->rt = 0.0f;
    k->post = 1.0f;
    k->pk = dk(0.018f);
    k->cl = m->click;
    k->clk = dk(0.0015f);
    k->lpc = lpk(m->lp);
    k->vel = (float)vel / 127.0f;
    k->rel = 1.0f;
    k->on = 1;
}
static inline float kick_tick(kick_t *k)
{
    const kickm_t *m = k->m;
    float s, x, dr = m->drive * (0.4f + 1.2f * (float)set.part[P_KICK].drive / 100.0f);
    k->ph += (k->fe + k->pd) * ISR;
    k->pd *= k->fk;
    if (k->ph >= 1.0f)
        k->ph -= 1.0f;
    s = fm_sin_turns(k->ph);
    if (k->hold > 0.0f)
        k->hold -= 1.0f;
    else
        k->amp *= k->ak;
    x = s * k->amp;
    if (k->cl > 0.002f) {
        x += k->cl * noise1();
        k->cl *= k->clk;
    }
    if (m->fuzz > 0.0f)
        x += m->fuzz * k->amp * noise1() * 0.15f;
    if (m->rum > 0.0f) {                  /* the rumble: the kick's own tone and noise, low-passed, swelling after the hit */
        float r, src;
        k->rt += ISR;
        r = m->rum * (1.0f - fm_expf(-k->rt * 30.0f)) * fm_expf(-k->rt * 4.5f);
        src = s * 0.7f + noise1() * 0.5f;
        k->r1 += 0.016f * (src - k->r1);
        k->r2 += 0.016f * (k->r1 - k->r2);
        x += k->r2 * r * 2.2f;
    }
    x = fm_tanhf(x * dr);                 /* the first channel pushed into the red */
    x = clip1(x * m->g2 + m->bias) - m->bias * 0.5f;   /* the second, gain-stacked into a hard clip */
    k->lp += k->lpc * (x - k->lp);
    k->post *= k->rel;
    if (k->len > 0.0f)
        k->len -= 1.0f;
    else
        k->post *= k->pk;
    if (k->post < 0.0005f)
        k->on = 0;
    return k->lp * k->post * k->vel;
}

typedef struct { const snarem_t *m; float ph, ph2, f, pd, fk, ta, tk, na, nk, hp, sh, shc; float vel; int on; } snare_t;
static snare_t sv;
static void snare_trig(int vel, int note)
{
    const snarem_t *m = &SNAREM[set.part[P_SNARE].model];
    float dsc = 0.4f + 1.2f * (float)set.part[P_SNARE].decay / 100.0f;
    sv.m = m;
    sv.f = m->f * fm_exp2f((float)(note + set.part[P_SNARE].tune) / 12.0f);
    sv.pd = sv.f * 0.6f;
    sv.fk = dk(0.008f);
    sv.ta = m->tmix;
    sv.tk = dk(m->tdec * dsc);
    sv.na = m->nmix;
    sv.nk = dk(m->ndec * dsc);
    sv.ph = sv.ph2 = 0.0f;
    sv.vel = (float)vel / 127.0f;
    sv.on = 1;
}
static inline float snare_tick(void)
{
    const snarem_t *m = sv.m;
    float t, n, x;
    sv.ph += (sv.f + sv.pd) * ISR;
    sv.pd *= sv.fk;
    if (sv.ph >= 1.0f)
        sv.ph -= 1.0f;
    t = fm_sin_turns(sv.ph);
    if (m->kind == 1) {                   /* the 909 rim: two high tones */
        sv.ph2 += sv.f * 3.66f * ISR;
        if (sv.ph2 >= 1.0f)
            sv.ph2 -= 1.0f;
        t = 0.6f * t + 0.5f * fm_sin_turns(sv.ph2);
    } else if (m->kind == 3) {            /* metal: the drum and an inharmonic ring, a sheet hit */
        sv.ph2 += sv.f * 2.73f * ISR;
        if (sv.ph2 >= 1.0f)
            sv.ph2 -= 1.0f;
        t = 0.45f * t + 0.6f * fm_sin_turns(sv.ph2 + 0.25f * t);
    }
    n = noise1();
    sv.hp += lpk(m->hp) * (n - sv.hp);
    n -= sv.hp;
    x = t * sv.ta + n * sv.na;
    sv.ta *= sv.tk;
    sv.na *= sv.nk;
    x = fm_tanhf(x * m->drive * (0.4f + 1.2f * (float)set.part[P_SNARE].drive / 100.0f));
    if (m->kind == 2) {                   /* the Amiga's 8 bits at a tracker's rate */
        sv.shc += 0.19f;
        if (sv.shc >= 1.0f) {
            sv.shc -= 1.0f;
            sv.sh = fm_floorf(x * 48.0f) / 48.0f;
        }
        x = sv.sh;
    }
    if (sv.ta < 0.0005f && sv.na < 0.0005f)
        sv.on = 0;
    return x * sv.vel;
}

typedef struct { const clapm_t *m; svf_t bp; float eb, ebk, tail, tk, t, sp, vel, fq; int burst, on; } clap_t;
static clap_t cv;
static void clap_trig(int vel)
{
    const clapm_t *m = &CLAPM[set.part[P_CLAP].model];
    float dsc = 0.4f + 1.2f * (float)set.part[P_CLAP].decay / 100.0f;
    cv.m = m;
    cv.eb = 1.0f;
    cv.ebk = dk(m->bdec);
    cv.tail = 0.0f;
    cv.tk = dk(m->tail * dsc);
    cv.t = 0.0f;
    cv.sp = m->spacing * SR;
    cv.burst = 1;
    cv.fq = svf_f(m->f * fm_exp2f((float)set.part[P_CLAP].tune / 12.0f));
    cv.vel = (float)vel / 127.0f;
    cv.on = 1;
}
static inline float clap_tick(void)
{
    const clapm_t *m = cv.m;
    float x, b;
    cv.t += 1.0f;
    if (cv.burst < m->bursts && cv.t >= cv.sp * (float)cv.burst) {
        cv.burst++;
        cv.eb = 1.0f;
        if (cv.burst == m->bursts)
            cv.tail = 0.8f;
    }
    svf_lp(&cv.bp, noise1(), cv.fq, 0.5f);
    b = cv.bp.bp;
    x = b * (cv.eb + cv.tail) * 1.6f;
    cv.eb *= cv.ebk;
    cv.tail *= cv.tk;
    x = fm_tanhf(x * m->drive * (0.4f + 1.2f * (float)set.part[P_CLAP].drive / 100.0f));
    if (cv.burst >= m->bursts && cv.tail < 0.0005f && cv.eb < 0.0005f)
        cv.on = 0;
    return x * cv.vel;
}

/* the 909's cymbal bank: six square waves at the 808/909 ratios, shared by the hats */
static float mph[6];
static const float MF[6] = {205.3f, 304.4f, 369.6f, 522.7f, 540.0f, 800.0f};
typedef struct { const hatm_t *m; float a, ak, at, hp1, hp2, hpc, vel, lvl, drv; int part, on; } hat_t;
static hat_t hv[3];                       /* closed, open, the phrase crash */
static void hat_trig(hat_t *h, const hatm_t *m, int part, int vel, float dsc)
{
    h->m = m;
    h->a = m->atk > 0.0f ? 0.0f : 1.0f;
    h->at = m->atk > 0.0f ? lpk(1.0f / m->atk) : 1.0f;
    h->ak = dk(m->dec * dsc);
    h->hpc = lpk(m->hp);
    h->vel = (float)vel / 127.0f;
    h->part = part;
    h->drv = m->drive;
    h->on = 1;
}
static inline float hat_tick(hat_t *h, float metal, float metal2)
{
    const hatm_t *m = h->m;
    float x = (m->scale > 1.2f ? metal2 : metal) * m->metal + noise1() * m->noise, y;
    h->hp1 += h->hpc * (x - h->hp1);
    x -= h->hp1;
    h->hp2 += h->hpc * (x - h->hp2);
    y = x - h->hp2;
    if (h->at < 1.0f) {
        h->a += h->at * (1.05f - h->a);
        if (h->a >= 1.0f)
            h->at = 1.0f;
    } else {
        h->a *= h->ak;
    }
    y *= h->a;
    if (h->drv > 1.5f)
        y = fm_tanhf(y * h->drv) * 0.5f;
    if (h->a < 0.0005f && h->at >= 1.0f)
        h->on = 0;
    return y * h->vel * 5.5f;
}

typedef struct { const percm_t *m; float ph, mph, f, pd, fk, a, ak, ix, ixk, vel; svf_t bp; float fq; int on, hit; float na, nk, hp, hpc, sh, shc; } perc_t;
static perc_t pv;
static void perc_trig(const percm_t *m, int vel, int note)
{
    float dsc = 0.4f + 1.2f * (float)set.part[P_PERC].decay / 100.0f;
    pv.m = m;
    pv.f = m->f * fm_exp2f((float)(note + set.part[P_PERC].tune) / 12.0f);
    pv.pd = pv.f * (m->fs - 1.0f);
    pv.fk = dk(m->pdec);
    pv.a = 1.0f;
    pv.ak = dk(m->dec * dsc);
    pv.ix = 4.0f;
    pv.ixk = dk(0.08f);
    pv.ph = pv.mph = 0.0f;
    pv.fq = svf_f(pv.f);
    pv.vel = (float)vel / 127.0f;
    pv.on = 1;
    if (m->kind == 3) {                   /* the break: a sampler's kick, snare or hat, from the step's note */
        pv.hit = (note - set.part[P_PERC].tune) % 3;
        if (pv.hit < 0)
            pv.hit += 3;
        if (pv.hit == 0) {                /* a short thud, tuned well above the gabber kick */
            pv.f = 95.0f;
            pv.pd = 140.0f;
            pv.fk = dk(0.012f);
            pv.ak = dk(0.07f * dsc);
            pv.na = 0.25f;
            pv.nk = dk(0.004f);
            pv.hpc = lpk(3000.0f);
        } else if (pv.hit == 1) {         /* the snare: the drum's ring and the wires */
            pv.f = m->f * fm_exp2f((float)set.part[P_PERC].tune / 12.0f);
            pv.pd = pv.f * 0.5f;
            pv.fk = dk(0.006f);
            pv.ak = dk(0.045f * dsc);
            pv.na = 1.0f;
            pv.nk = dk(m->dec * dsc);
            pv.hpc = lpk(1400.0f);
        } else {                          /* the hat */
            pv.pd = 0.0f;
            pv.a = 0.0f;
            pv.ak = 0.0f;
            pv.na = 0.45f;
            pv.nk = dk(0.028f * dsc);
            pv.hpc = lpk(7000.0f);
        }
    }
}
static inline float perc_tick(void)
{
    const percm_t *m = pv.m;
    float x;
    if (m->kind == 0) {
        pv.ph += (pv.f + pv.pd) * ISR;
        pv.pd *= pv.fk;
        x = fm_sin_turns(pv.ph);
    } else if (m->kind == 1) {            /* a clang: a sine modulated at an inharmonic ratio */
        pv.mph += pv.f * 1.414f * ISR;
        pv.ph += pv.f * ISR;
        x = fm_sin_turns(pv.ph + pv.ix * 0.159f * fm_sin_turns(pv.mph));
        pv.ix *= pv.ixk;
    } else if (m->kind == 3) {
        float n = noise1(), t;
        pv.ph += (pv.f + pv.pd) * ISR;
        pv.pd *= pv.fk;
        if (pv.ph >= 1.0f)
            pv.ph -= 1.0f;
        t = fm_sin_turns(pv.ph) * pv.a;
        pv.hp += pv.hpc * (n - pv.hp);
        n = (n - pv.hp) * pv.na;
        pv.a *= pv.ak;
        pv.na *= pv.nk;
        x = fm_tanhf((t * (pv.hit == 1 ? 0.8f : 1.2f) + n) * m->drive) * 0.8f;
        pv.shc += 0.6f;                   /* the sampler's 26 kHz and 12 bits */
        if (pv.shc >= 1.0f) {
            pv.shc -= 1.0f;
            pv.sh = fm_floorf(x * 2048.0f) / 2048.0f;
        }
        if (pv.a < 0.0005f && pv.na < 0.0005f)
            pv.on = 0;
        return pv.sh * pv.vel;
    } else if (m->kind == 4) {            /* the 808's cowbell: two squares, 540 and 800 Hz, band-passed */
        pv.ph += pv.f * ISR;
        pv.mph += pv.f * 1.4815f * ISR;
        x = (pv.ph - fm_floorf(pv.ph) < 0.5f ? 0.5f : -0.5f) + (pv.mph < 0.5f ? 0.5f : -0.5f);
        svf_lp(&pv.bp, x, svf_f(pv.f * 1.5f), 0.5f);
        x = pv.bp.bp * 1.6f;
    } else {
        svf_lp(&pv.bp, noise1(), pv.fq, 0.4f);
        x = pv.bp.bp * 2.0f;
    }
    if (pv.ph >= 1.0f)
        pv.ph -= fm_floorf(pv.ph);
    if (pv.mph >= 1.0f)
        pv.mph -= 1.0f;
    x = fm_tanhf(x * pv.a * m->drive);
    pv.a *= pv.ak;
    if (pv.a < 0.0005f)
        pv.on = 0;
    return x * pv.vel;
}

/* --------------------------------------------------------------- tonal ---- */
static float tone_base(void) { return (float)(36 + set.root); }   /* C2..B2 */

typedef struct { const hoovm_t *m; float ph, phs, phh, f, ft, gk, env, atk, rk, pe, pk, lfo, vel, rd; svf_t flt; float fq; uint32_t gate; int on, held; float sh, shc; } hoov_t;
static hoov_t hov;
static void hoov_trig(int vel, int note, int tie, uint32_t gate)
{
    const hoovm_t *m = &HOOVM[set.part[P_HOOVER].model];
    float f = mtof(tone_base() + m->oct + (float)(note + set.part[P_HOOVER].tune));
    int legato = hov.on && hov.held;
    hov.m = m;
    hov.ft = f;
    if (!legato || hov.f <= 0.0f) {
        hov.f = f;
        hov.pe = -m->pdepth;
        hov.env = hov.on ? hov.env : 0.0f;
    }
    hov.gk = lpk(1.0f / (m->glide + 0.001f));
    hov.pk = dk(m->ptime);
    hov.atk = lpk(1.0f / 0.004f);
    hov.rk = dk(m->rel);
    hov.fq = svf_f(m->cut * (0.5f + (float)vel / 254.0f));
    hov.vel = (float)vel / 127.0f;
    hov.gate = gate;
    hov.held = tie;
    hov.rd = 0.0f;
    hov.on = 1;
    (void)tie;
}
static float bend_now;                    /* DIVE, semitones (render sets it) */
static float tone_drive(int p) { return 0.4f + 1.2f * (float)set.part[p].drive / 100.0f; }
static inline float hoov_tick(void)
{
    const hoovm_t *m = hov.m;
    float inc, a, b, pw, x, mult;
    hov.f += (hov.ft - hov.f) * hov.gk;
    hov.pe *= hov.pk;
    if (hov.gate) {
        hov.gate--;
        hov.env += hov.atk * (1.0f - hov.env);
    } else {
        hov.held = 0;
        hov.env *= hov.rk;
        if (m->rdive > 0.0f)
            hov.rd -= m->rdive * ISR / (m->rel + 0.01f);
    }
    mult = fm_exp2f((hov.pe + hov.rd + bend_now) * (1.0f / 12.0f));
    inc = hov.f * mult * ISR;
    hov.lfo += m->lfo * ISR;
    if (hov.lfo >= 1.0f)
        hov.lfo -= 1.0f;
    pw = 0.5f + m->pwm * fm_sin_turns(hov.lfo);
    hov.ph += inc;
    if (hov.ph >= 1.0f)
        hov.ph -= 1.0f;
    hov.phs += inc * 0.5f;
    if (hov.phs >= 1.0f)
        hov.phs -= 1.0f;
    hov.phh += inc * 2.0f;
    if (hov.phh >= 1.0f)
        hov.phh -= 1.0f;
    a = 2.0f * hov.ph - 1.0f;
    b = 2.0f * frac(hov.ph + pw) - 1.0f;
    x = m->l1 * (a + b) * 0.6f;           /* the PWM saw: two saws, their offset swept */
    x += m->l2 * (hov.ph < pw ? 0.8f : -0.8f);
    x += m->l3 * (hov.phs < 0.5f ? 0.7f : -0.7f);
    if (m->l4 > 0.0f)
        x += m->l4 * ((2.0f * hov.phh - 1.0f) + (2.0f * frac(hov.phh + pw) - 1.0f)) * 0.4f;
    x = svf_lp(&hov.flt, x, hov.fq, 0.6f);
    x = fm_tanhf(x * m->drive * tone_drive(P_HOOVER)) * 0.8f;
    if (m->lofi) {
        hov.shc += 0.42f;
        if (hov.shc >= 1.0f) {
            hov.shc -= 1.0f;
            hov.sh = fm_floorf(x * 24.0f) / 24.0f;
        }
        x = hov.sh;
    }
    if (!hov.gate && hov.env < 0.0005f)
        hov.on = 0;
    return x * hov.env * hov.vel;
}

typedef struct { const stabm_t *m; float ph[8], inc[8], a, ak, fc, fk, flo, pdr, pk, nz, vel; svf_t flt; int on; } stab_t;
static stab_t stv;
static void stab_trig(int vel, int note)
{
    const stabm_t *m = &STABM[set.part[P_STAB].model];
    float dsc = 0.4f + 1.2f * (float)set.part[P_STAB].decay / 100.0f;
    int i;
    stv.m = m;
    for (i = 0; i < m->nn; i++) {
        float f = mtof(tone_base() + m->oct + (float)(note + set.part[P_STAB].tune + m->iv[i]));
        if (m->wave == 1) {
            stv.inc[2 * i] = f * ISR;
            stv.inc[2 * i + 1] = 2.0f * f * ISR;
        } else {
            stv.inc[2 * i] = f * (1.0f + m->det) * ISR;
            stv.inc[2 * i + 1] = f * (1.0f - m->det) * ISR;
        }
    }
    stv.a = 1.0f;
    stv.ak = dk(m->adec * dsc);
    stv.fc = m->chi - m->clo;
    stv.flo = m->clo;
    stv.fk = dk(m->fdec);
    stv.pdr = m->pdrop;
    stv.pk = dk(0.03f);
    stv.nz = m->noise;
    stv.vel = (float)vel / 127.0f;
    stv.on = 1;
}
static inline float stab_tick(void)
{
    const stabm_t *m = stv.m;
    float x = 0.0f, mul = 1.0f, q;
    int i, n = 2 * m->nn;
    if (stv.pdr > 0.01f) {
        mul = 1.0f + stv.pdr * 0.059f;
        stv.pdr *= stv.pk;
    }
    for (i = 0; i < n; i++) {
        float p = stv.ph[i] + stv.inc[i] * mul;
        if (p >= 1.0f)
            p -= 1.0f;
        stv.ph[i] = p;
        if (m->wave == 0)
            x += 2.0f * p - 1.0f;
        else if (m->wave == 1)
            x += p < 0.5f ? 0.6f : -0.6f;
        else
            x += p < 0.3f ? 0.8f : -0.8f;
    }
    x *= 0.22f;
    if (stv.nz > 0.0f) {
        x += noise2() * stv.nz * stv.a;
        stv.nz *= 0.9995f;
    }
    stv.fc *= stv.fk;
    q = 1.0f - m->res * 0.85f;
    x = svf_lp(&stv.flt, x, svf_f(stv.flo + stv.fc), q);
    x = fm_tanhf(x * m->drive * tone_drive(P_STAB));
    stv.a *= stv.ak;
    if (stv.a < 0.0005f)
        stv.on = 0;
    return x * stv.a * stv.vel;
}

typedef struct { const leadm_t *m; float ph, ph2, mph, f, ft, gk, env, rk, vib, vt, fe, fek, ix, ixk, vel, sh, shc, arp; int ai; svf_t flt, flt2; uint32_t gate; int on, held; } lead_t;
static float farp_lfo;                    /* FILTER ARP: the cutoff swept over four bars, note to note */
static lead_t ldv;
static void lead_trig(int vel, int note, int tie, uint32_t gate)
{
    const leadm_t *m = &LEADM[set.part[P_LEAD].model];
    float f = mtof(tone_base() + m->oct + (float)(note + set.part[P_LEAD].tune));
    int legato = ldv.on && ldv.held && (m->kind == L_ACID || m->kind == L_ACIDSQ || m->kind == L_SCREAM || m->kind == L_BASS);
    int perc = m->kind == L_BELL || m->kind == L_PIANO || m->kind == L_BLIP;
    ldv.m = m;
    ldv.ft = f;
    if (!legato) {
        ldv.f = f;
        ldv.fe = 1.0f;
        ldv.ix = 1.0f;
        ldv.env = perc ? 1.0f : 0.0f;
        ldv.vt = 0.0f;
        ldv.ph = ldv.ph2 = ldv.mph = 0.0f;
    }
    ldv.gk = lpk(legato ? 18.0f : 2000.0f);
    ldv.fek = dk(0.12f + 0.25f * (float)set.part[P_LEAD].decay / 100.0f);
    ldv.ixk = dk(m->kind == L_BELL ? 0.6f : m->kind == L_BLIP ? 0.03f : 0.25f);
    ldv.rk = dk(perc ? m->rel * (0.4f + 1.2f * (float)set.part[P_LEAD].decay / 100.0f) : m->rel);
    ldv.vel = (float)vel / 127.0f;
    ldv.gate = gate;
    ldv.held = tie;
    ldv.on = 1;
}
static inline float lead_tick(void)
{
    const leadm_t *m = ldv.m;
    float x, f, mult = fm_exp2f(bend_now * (1.0f / 12.0f));
    int perc = m->kind == L_BELL || m->kind == L_PIANO || m->kind == L_BLIP;
    ldv.f += (ldv.ft - ldv.f) * ldv.gk;
    if (perc) {
        ldv.env *= ldv.rk;
        if (ldv.gate)
            ldv.gate--;
    } else if (ldv.gate) {
        ldv.gate--;
        ldv.env += 0.01f * (1.0f - ldv.env);
    } else {
        ldv.held = 0;
        ldv.env *= ldv.rk;
    }
    f = ldv.f * mult;
    switch (m->kind) {
    case L_SCREAM:                        /* two saws with a fast vibrato: the scream */
        ldv.vt += ISR;
        ldv.vib += 7.0f * ISR;
        if (ldv.vib >= 1.0f)
            ldv.vib -= 1.0f;
        f *= 1.0f + 0.03f * fm_minf(ldv.vt * 8.0f, 1.0f) * fm_sin_turns(ldv.vib);
        ldv.ph += f * 1.006f * ISR;
        ldv.ph2 += f * 0.994f * ISR;
        if (ldv.ph >= 1.0f)
            ldv.ph -= 1.0f;
        if (ldv.ph2 >= 1.0f)
            ldv.ph2 -= 1.0f;
        x = (ldv.ph + ldv.ph2 - 1.0f);
        x = svf_lp(&ldv.flt, x, svf_f(m->cut), 1.0f - m->res);
        x = fm_tanhf(x * m->drive * tone_drive(P_LEAD)) * 0.7f;
        break;
    case L_ACID: {                        /* a 303-ish line */
        float acc = ldv.vel > 0.95f ? 1.6f : 1.0f, fc;
        ldv.ph += f * ISR;
        if (ldv.ph >= 1.0f)
            ldv.ph -= 1.0f;
        x = 2.0f * ldv.ph - 1.0f;
        ldv.fe *= ldv.fek;
        fc = m->cut + 2600.0f * ldv.fe * acc;
        x = svf_lp(&ldv.flt, x, svf_f(fc), 1.0f - m->res);
        x = fm_tanhf(x * m->drive * tone_drive(P_LEAD) * acc) * 0.7f;
        break;
    }
    case L_ACIDSQ: {                      /* the 303's square: hollower, the same filter */
        float acc = ldv.vel > 0.95f ? 1.6f : 1.0f, fc;
        ldv.ph += f * ISR;
        if (ldv.ph >= 1.0f)
            ldv.ph -= 1.0f;
        x = ldv.ph < 0.5f ? 0.8f : -0.8f;
        ldv.fe *= ldv.fek;
        fc = m->cut + 2400.0f * ldv.fe * acc;
        x = svf_lp(&ldv.flt, x, svf_f(fc), 1.0f - m->res);
        x = fm_tanhf(x * m->drive * tone_drive(P_LEAD) * acc) * 0.7f;
        break;
    }
    case L_BASS: {                        /* the techno bass on the offbeat: a sine and a soft saw, closed down */
        float fc;
        ldv.ph += f * ISR;
        if (ldv.ph >= 1.0f)
            ldv.ph -= 1.0f;
        x = fm_sin_turns(ldv.ph) * 0.8f + (2.0f * ldv.ph - 1.0f) * 0.35f;
        ldv.fe *= ldv.fek;
        fc = m->cut + 900.0f * ldv.fe;
        x = svf_lp(&ldv.flt, x, svf_f(fc), 1.0f - m->res);
        x = fm_tanhf(x * m->drive * tone_drive(P_LEAD)) * 0.85f;
        break;
    }
    case L_BLIP:                          /* the blip: FM, the index gone in 30 ms, a sine left ringing */
        ldv.mph += f * 2.0f * ISR;
        ldv.ph += f * ISR;
        if (ldv.mph >= 1.0f)
            ldv.mph -= 1.0f;
        if (ldv.ph >= 1.0f)
            ldv.ph -= 1.0f;
        x = fm_sin_turns(ldv.ph + 0.5f * ldv.ix * fm_sin_turns(ldv.mph)) * 0.75f;
        ldv.ix *= ldv.ixk;
        break;
    case L_AMIGA: {                       /* a tracker's square, its chord arpeggio at 50 Hz, in 8 bits */
        static const float ARP[3] = {1.0f, 1.189207f, 1.498307f};
        ldv.arp += 50.0f * ISR;
        if (ldv.arp >= 1.0f) {
            ldv.arp -= 1.0f;
            ldv.ai = (ldv.ai + 1) % 3;
        }
        ldv.ph += f * ARP[ldv.ai] * ISR;
        if (ldv.ph >= 1.0f)
            ldv.ph -= 1.0f;
        ldv.shc += 0.38f;
        if (ldv.shc >= 1.0f) {
            ldv.shc -= 1.0f;
            ldv.sh = ldv.ph < 0.5f ? 0.5f : -0.5f;
        }
        x = ldv.sh;
        break;
    }
    case L_BELL:                          /* FM bell, haunting */
        ldv.mph += f * 3.5f * ISR;
        ldv.ph += f * ISR;
        if (ldv.mph >= 1.0f)
            ldv.mph -= 1.0f;
        if (ldv.ph >= 1.0f)
            ldv.ph -= 1.0f;
        x = fm_sin_turns(ldv.ph + 0.35f * ldv.ix * fm_sin_turns(ldv.mph)) * 0.7f;
        ldv.ix *= ldv.ixk;
        break;
    case L_FARP: {                        /* the filtered arp: saw and square, a resonant low-pass breathing slowly */
        float sw, fc;
        farp_lfo += ISR * (float)set.bpm / 960.0f;
        if (farp_lfo >= 1.0f)
            farp_lfo -= 1.0f;
        sw = 0.5f - 0.5f * fm_cosf(FM_TWO_PI * farp_lfo);
        ldv.ph += f * ISR;
        ldv.ph2 += f * 1.004f * ISR;
        if (ldv.ph >= 1.0f)
            ldv.ph -= 1.0f;
        if (ldv.ph2 >= 1.0f)
            ldv.ph2 -= 1.0f;
        x = (2.0f * ldv.ph - 1.0f) * 0.5f + (ldv.ph2 < 0.5f ? 0.4f : -0.4f);
        ldv.fe *= ldv.fek;
        fc = m->cut * fm_exp2f(3.2f * sw) + 1800.0f * ldv.fe;
        x = svf_lp(&ldv.flt, x, svf_f(fc), 1.0f - m->res);
        x = fm_tanhf(x * m->drive * tone_drive(P_LEAD)) * 0.75f;
        break;
    }
    default:                              /* rave piano: FM, the hammer's brightness falling fast */
        ldv.mph += f * ISR;
        ldv.ph += f * ISR;
        ldv.ph2 += f * 2.0f * ISR;
        if (ldv.mph >= 1.0f)
            ldv.mph -= 1.0f;
        if (ldv.ph >= 1.0f)
            ldv.ph -= 1.0f;
        if (ldv.ph2 >= 1.0f)
            ldv.ph2 -= 1.0f;
        x = fm_sin_turns(ldv.ph + 0.3f * ldv.ix * fm_sin_turns(ldv.mph)) * 0.55f + 0.2f * fm_sin_turns(ldv.ph2) * ldv.ix;
        ldv.ix *= ldv.ixk;
        break;
    }
    if (ldv.env < 0.0005f && (!ldv.gate || perc))
        ldv.on = 0;
    return x * ldv.env * ldv.vel;
}

typedef struct { int kind; float ph, ph2, ph3, f, a, t, len, vel, lvl, sh, shc; svf_t flt, flt2; uint32_t gate; int on; } fx_t;
static fx_t fxv[3];                      /* the FX part, the HORN key, BUILD's riser */
static void fx_trig(fx_t *v, int kind, float f, int vel, uint32_t gate, float lvl)
{
    v->kind = kind;
    v->f = f;
    v->a = 1.0f;
    v->t = 0.0f;
    v->len = (float)gate * ISR;
    v->gate = gate;
    v->vel = (float)vel / 127.0f;
    v->lvl = lvl;
    v->ph = v->ph2 = v->ph3 = 0.0f;
    v->on = 1;
}
static inline float fx_tick(fx_t *v)
{
    float x = 0.0f, f = v->f, e;
    v->t += ISR;
    if (v->gate)
        v->gate--;
    switch (v->kind) {
    case F_POING: {                       /* a jaw harp: a low buzz through a formant that springs */
        float sp = fm_expf(-v->t * 9.0f), fc = 350.0f + 1700.0f * sp * (0.55f + 0.45f * fm_cosf(FM_TWO_PI * 11.0f * v->t));
        v->ph += f * ISR;
        if (v->ph >= 1.0f)
            v->ph -= 1.0f;
        x = svf_lp(&v->flt, 2.0f * v->ph - 1.0f, svf_f(fc), 0.12f);
        x = v->flt.bp * 0.5f;
        v->a = fm_expf(-v->t * 4.5f);
        x *= v->a * fm_minf(v->t * 400.0f, 1.0f);
        if (v->a < 0.001f)
            v->on = 0;
        break;
    }
    case F_HORN: {                        /* air horn: a brassy chord falling into place */
        float m = 1.0f + 0.12f * fm_expf(-v->t * 35.0f);
        v->ph += f * m * ISR;
        v->ph2 += f * m * 1.007f * ISR;
        v->ph3 += f * m * 1.5f * ISR;
        if (v->ph >= 1.0f)
            v->ph -= 1.0f;
        if (v->ph2 >= 1.0f)
            v->ph2 -= 1.0f;
        if (v->ph3 >= 1.0f)
            v->ph3 -= 1.0f;
        x = (v->ph + v->ph2 + v->ph3 - 1.5f) * 0.5f;
        x = svf_lp(&v->flt, x, svf_f(2600.0f), 0.5f);
        x = fm_tanhf(x * 2.5f);
        e = v->gate ? fm_minf(v->t * 200.0f, 1.0f) : (v->a *= 0.9992f);
        x *= e;
        if (!v->gate && v->a < 0.001f)
            v->on = 0;
        break;
    }
    case F_SIREN: {
        float sw = 2.0f * frac(v->t * 0.8f);
        sw = sw > 1.0f ? 2.0f - sw : sw;
        v->ph += f * fm_exp2f(sw) * ISR;
        if (v->ph >= 1.0f)
            v->ph -= 1.0f;
        x = (v->ph < 0.5f ? 4.0f * v->ph - 1.0f : 3.0f - 4.0f * v->ph) * 0.8f;
        e = v->gate ? fm_minf(v->t * 100.0f, 1.0f) : (v->a *= 0.9995f);
        x *= e;
        if (!v->gate && v->a < 0.001f)
            v->on = 0;
        break;
    }
    case F_LASER: {
        float lt = frac(v->t * 9.0f) / 9.0f;
        v->ph += f * (1.0f + 15.0f * fm_expf(-lt * 40.0f)) * ISR;
        if (v->ph >= 1.0f)
            v->ph -= 1.0f;
        x = (v->ph < 0.5f ? 0.5f : -0.5f) * fm_expf(-lt * 14.0f);
        if (!v->gate) {
            v->a *= 0.999f;
            x *= v->a;
            if (v->a < 0.001f)
                v->on = 0;
        }
        break;
    }
    case F_ALARM: {
        float m = frac(v->t * 8.0f) < 0.5f ? 1.0f : 1.4142f;
        v->ph += f * m * ISR;
        if (v->ph >= 1.0f)
            v->ph -= 1.0f;
        x = v->ph < 0.5f ? 0.45f : -0.45f;
        e = v->gate ? 1.0f : (v->a *= 0.999f);
        x *= e;
        if (!v->gate && v->a < 0.001f)
            v->on = 0;
        break;
    }
    case F_ROBOT: {                       /* a robot voice: a buzz through two formants, the vowel changing each 8th, 8 bits */
        static const float F1[4] = {320.0f, 730.0f, 570.0f, 300.0f}, F2[4] = {870.0f, 1090.0f, 840.0f, 2300.0f};
        float sy = v->t * (float)set.bpm / 30.0f, b, y;
        int vw = ((int)sy) & 3;
        float pr = sy - fm_floorf(sy);
        v->ph += f * ISR;
        if (v->ph >= 1.0f)
            v->ph -= 1.0f;
        b = v->ph < 0.12f ? 1.0f : -0.14f;
        svf_lp(&v->flt, b, svf_f(F1[vw]), 0.12f);
        svf_lp(&v->flt2, b, svf_f(F2[vw]), 0.10f);
        y = v->flt.bp * 1.2f + v->flt2.bp * 0.9f;
        y *= pr < 0.08f ? pr * 12.5f : pr > 0.85f ? (1.0f - pr) * 6.6f : 1.0f;
        v->shc += 0.25f;
        if (v->shc >= 1.0f) {
            v->shc -= 1.0f;
            v->sh = fm_floorf(fm_tanhf(y * 1.5f) * 16.0f) / 16.0f;
        }
        x = v->sh * 0.8f;
        if (!v->gate) {
            v->a *= 0.9985f;
            x *= v->a;
            if (v->a < 0.001f)
                v->on = 0;
        }
        break;
    }
    case F_NOISEUP: {                     /* white noise, the filter and the level rising over the gate */
        float pr = v->len > 0.0f ? fm_minf(v->t / v->len, 1.0f) : 1.0f;
        x = svf_lp(&v->flt, noise2(), svf_f(250.0f + 5200.0f * pr * pr), 0.5f);
        x = (x - v->flt.bp * 0.3f) * pr * 0.9f;
        if (!v->gate) {
            v->a *= 0.995f;
            x *= v->a;
            if (v->a < 0.001f)
                v->on = 0;
        }
        break;
    }
    case F_DOWN: {                        /* the downlifter: noise and a sine falling three octaves, fading */
        float pr = fm_minf(v->t / 1.4f, 1.0f);
        v->ph += f * fm_exp2f(-3.0f * pr) * ISR;
        if (v->ph >= 1.0f)
            v->ph -= 1.0f;
        x = fm_sin_turns(v->ph) * 0.5f + svf_lp(&v->flt, noise2(), svf_f(5000.0f * (1.0f - pr) + 200.0f), 0.6f) * 0.6f;
        x *= (1.0f - pr) * fm_minf(v->t * 200.0f, 1.0f);
        if (pr >= 1.0f)
            v->on = 0;
        break;
    }
    case F_IMPACT: {                      /* the impact: a boom dropping and a burst of noise, long */
        float e2 = fm_expf(-v->t * 2.2f);
        v->ph += f * (1.0f + 2.0f * fm_expf(-v->t * 18.0f)) * ISR;
        if (v->ph >= 1.0f)
            v->ph -= 1.0f;
        x = fm_tanhf(fm_sin_turns(v->ph) * 2.5f) * e2 * 0.8f + noise2() * fm_expf(-v->t * 9.0f) * 0.5f;
        if (e2 < 0.001f)
            v->on = 0;
        break;
    }
    default: {                            /* riser: noise and a saw, up two octaves over the gate */
        float pr = v->len > 0.0f ? fm_minf(v->t / v->len, 1.0f) : 1.0f;
        v->ph += f * fm_exp2f(2.0f * pr) * ISR;
        if (v->ph >= 1.0f)
            v->ph -= 1.0f;
        x = (2.0f * v->ph - 1.0f) * 0.3f + noise2() * 0.5f;
        x = svf_lp(&v->flt, x, svf_f(300.0f + 5000.0f * pr * pr), 0.6f);
        x *= pr * 0.9f;
        if (!v->gate) {
            v->a *= 0.996f;
            x *= v->a;
            if (v->a < 0.001f)
                v->on = 0;
        }
        break;
    }
    }
    return x * v->vel * v->lvl;
}

/* ------------------------------------------------------------- the buses --- */
static float lvl_of(int p) { float l = (float)set.part[p].level / 100.0f; return l * l * 0.75f; }
static float mute_of(int p) { return (set.mutes >> p & 1u) ? 0.0f : 1.0f; }
/* a part's place in the stereo: the balance law, both sides at full in the middle (the mix as it was) */
static void pan_of(int p, float g, float *gl, float *gr)
{
    float a = (float)(set.part[p].pan + 50) / 100.0f;
    *gl = g * (a <= 0.5f ? 1.0f : (1.0f - a) * 2.0f);
    *gr = g * (a >= 0.5f ? 1.0f : a * 2.0f);
}
/* the pump: every kick ducks the parts that ask for it (their PUMP), back up over about a beat */
static float duck[APP_BLOCK];
static float duck_env, duck_tgt;
static float pump_of(int p) { return (float)set.part[p].pump / 100.0f * 0.92f; }
static float vsend_of(int p) { return (float)set.part[p].verb / 100.0f * 0.5f; }

static float tbuf[APP_BLOCK], tdel[APP_BLOCK], tverb[APP_BLOCK];   /* the second core's: tonal, its sends */
static const ev_t *job_ev;
static int job_nev;
static float job_cho;
#define CHO_N 1024
static float cho_buf[CHO_N];
static int cho_w;
static float cho_lfo;
static float tL[APP_BLOCK], tR[APP_BLOCK];
static void tonal_event(const ev_t *e)
{
    int p = e->part;
    switch (p) {
    case P_HOOVER: hoov_trig(e->vel, e->note, e->tie, e->gate); break;
    case P_STAB: stab_trig(e->vel, e->note); break;
    case P_LEAD: lead_trig(e->vel, e->note, e->tie, e->gate); break;
    case P_FX: fx_trig(&fxv[0], set.part[P_FX].model, mtof(tone_base() + 24.0f + (float)(e->note + set.part[P_FX].tune)) * (set.part[P_FX].model == F_POING ? 0.5f : set.part[P_FX].model == F_ROBOT ? 0.25f : set.part[P_FX].model == F_IMPACT ? 0.18f : 1.0f), e->vel, e->gate, 1.0f); break;
    case EV_HORN: fx_trig(&fxv[1], F_HORN, mtof(tone_base() + 24.0f), 110, e->gate, 0.9f); break;
    case EV_RISER: fx_trig(&fxv[2], F_RISER, mtof(tone_base() + 12.0f), 100, e->gate, 0.8f); break;
    default: break;
    }
}
static void tonal_job(uint32_t n)
{
    uint32_t i;
    int ei = 0, p;
    float gl[NP], gr[NP], ec[NP], vs[NP], pm[NP];
    float depth = 40.0f + 110.0f * job_cho;
    for (p = P_HOOVER; p < NP; p++) {
        pan_of(p, lvl_of(p) * mute_of(p), &gl[p], &gr[p]);
        ec[p] = set.part[p].echo / 100.0f;
        vs[p] = vsend_of(p);
        pm[p] = pump_of(p);
    }
    for (i = 0; i < n; i++) {
        float h = 0.0f, s = 0.0f, l = 0.0f, f = 0.0f, fk = 0.0f, xl, xr, d1, d2, dk1 = duck[i];
        int r1, r2;
        float fr1, fr2;
        while (ei < job_nev && job_ev[ei].off <= i)
            tonal_event(&job_ev[ei++]);
        if (hov.on)
            h = hoov_tick() * (1.0f - pm[P_HOOVER] * dk1);
        if (stv.on)
            s = stab_tick() * (1.0f - pm[P_STAB] * dk1);
        if (ldv.on)
            l = lead_tick() * (1.0f - pm[P_LEAD] * dk1);
        if (fxv[0].on)
            f = fx_tick(&fxv[0]) * (1.0f - pm[P_FX] * dk1);
        if (fxv[1].on)
            fk = fx_tick(&fxv[1]) * 0.6f;
        if (fxv[2].on)
            fk += fx_tick(&fxv[2]) * 0.5f;
        xl = h * gl[P_HOOVER] + s * gl[P_STAB] + l * gl[P_LEAD] + f * gl[P_FX] + fk;
        xr = h * gr[P_HOOVER] + s * gr[P_STAB] + l * gr[P_LEAD] + f * gr[P_FX] + fk;
        h *= 0.5f * (gl[P_HOOVER] + gr[P_HOOVER]);
        s *= 0.5f * (gl[P_STAB] + gr[P_STAB]);
        l *= 0.5f * (gl[P_LEAD] + gr[P_LEAD]);
        f *= 0.5f * (gl[P_FX] + gr[P_FX]);
        tdel[i] = h * ec[P_HOOVER] + s * ec[P_STAB] + l * ec[P_LEAD] + f * ec[P_FX];
        tverb[i] = h * vs[P_HOOVER] + s * vs[P_STAB] + l * vs[P_LEAD] + f * vs[P_FX] + fk * 0.3f;
        /* the Juno's chorus: two taps swept against each other, the stack wide */
        cho_buf[cho_w] = h + s;
        cho_lfo += 0.9f * ISR;
        if (cho_lfo >= 1.0f)
            cho_lfo -= 1.0f;
        d1 = 300.0f + depth * fm_sin_turns(cho_lfo);
        d2 = 300.0f - depth * fm_sin_turns(cho_lfo);
        fr1 = (float)cho_w - d1 + CHO_N;
        fr2 = (float)cho_w - d2 + CHO_N;
        r1 = (int)fr1;
        r2 = (int)fr2;
        fr1 -= (float)r1;
        fr2 -= (float)r2;
        d1 = cho_buf[r1 & (CHO_N - 1)] * (1.0f - fr1) + cho_buf[(r1 + 1) & (CHO_N - 1)] * fr1;
        d2 = cho_buf[r2 & (CHO_N - 1)] * (1.0f - fr2) + cho_buf[(r2 + 1) & (CHO_N - 1)] * fr2;
        cho_w = (cho_w + 1) & (CHO_N - 1);
        tL[i] = (xl * 0.75f + d1 * 0.6f) * 0.95f;
        tR[i] = (xr * 0.75f + d2 * 0.6f) * 0.95f;
    }
    (void)tbuf;
}


/* ------------------------------------------------------- effects and state --- */
#define DLY_N 16384
static int16_t dlyL[DLY_N] PLAT_POOL, dlyR[DLY_N] PLAT_POOL;
static int dly_w;
static float dly_lp;
#define TAPE_N 16384
static int16_t tapeL[TAPE_N] PLAT_POOL, tapeR[TAPE_N] PLAT_POOL;
static int tape_w;
static const int COMB_N[4] = {1116, 1188, 1277, 1356};
static const int AP_N[2] = {556, 441};
static float comb0[1116] PLAT_POOL, comb1[1188] PLAT_POOL, comb2[1277] PLAT_POOL, comb3[1356] PLAT_POOL, ap0[556] PLAT_POOL, ap1[441] PLAT_POOL;
static float *const COMB[4] = {comb0, comb1, comb2, comb3};
static float *const AP[2] = {ap0, ap1};
static int comb_i[4], ap_i[2];
static float comb_f[4];

/* the performance: the black keys, set by the main loop, read in the render */
enum { FX_KROLL, FX_SROLL, FX_CROLL, FX_KSTOP, FX_BUILD, FX_TAPE, FX_STUTTER, FX_FILTER, FX_HORN, FX_DIVE, FX_CRUSH, NFX };
static const char *const FX_NAME[NFX] = {"KICK ROLL", "SNARE ROLL", "CLAP ROLL", "KICK STOP", "DROP", "TAPE STOP", "STUTTER", "FILTER", "HORN", "DIVE", "CRUSH"};
static volatile uint16_t perf_held;       /* bit FX_*: held */
static volatile uint8_t kick_stop, build_req, horn_req;

static struct {
    volatile int playing;
    int step, bar, tick;                  /* step 0..15, ticks 0..TPS-1 in it */
    float tphase;                         /* samples into the tick */
    uint32_t abs_tick;
    int pat, queued;                      /* the pattern playing; one asked for (-1: none) */
    int sect, sbar;                       /* AUTO: the section and its bar */
    int build_bar;                        /* -1 none, else the bar of the DROP's build (0, 1) */
    int build_pending;
    int drop_kind, drop_last, drop_user;
    uint32_t rnd_count;  /* the build playing, the one before, pressed in AUTO (not the arrangement's) */
    uint32_t roll_t0[3];                  /* when each roll started (abs tick) */
    uint8_t roll_on[3];
    uint32_t flash[NP];                   /* a part's last hit, for the screen (blocks) */
    float tape_rate, tape_pos;
    int tape_on, stut_on, stut_phase;
    int stut_start, stut_len;
    uint32_t stut_t0;
    float filt_sweep, dive;
    float sh_l, sh_r, sh_c;
    float flt_s1[2], flt_s2[2];
    float drive_now;
    uint32_t blocks;
    /* the MIDI clock in */
    uint32_t clk_last_blk, clk_period, clk_n;
    int ext, clk_cnt;
    float ext_due;
    int ext_pending;
    volatile uint32_t ext_seen;
} sq;
static volatile int start_req, stop_req;

typedef struct { int pat, bars; const char *name; int crash, rollout, build; } sect_t;
static const sect_t SECT[] = {
    {0, 8, "INTRO", 0, 0, 0},
    {1, 16, "MAIN", 1, 1, 0},
    {2, 8, "BREAK", 0, 0, 0},
    {2, 2, "BUILD", 0, 0, 1},
    {3, 16, "DROP", 1, 0, 0},
    {1, 8, "MAIN", 1, 1, 0},
    {2, 8, "BREAK", 0, 0, 0},
    {2, 2, "BUILD", 0, 0, 1},
    {3, 16, "DROP", 1, 1, 0},
};
#define NSECT ((int)(sizeof SECT / sizeof SECT[0]))

static float step_samples(void)
{
    if (sq.ext && sq.clk_period)
        return (float)sq.clk_period * 6.0f;
    return SR * 60.0f / ((float)set.bpm * 4.0f);
}
static int next_note_dist(int pat, int p, int s)
{
    int d;
    for (d = 1; d < NSTEP; d++)
        if (set.vel[pat][p][(s + d) % NSTEP] & 127)
            return d;
    return NSTEP;
}
static int is_tonal(int p) { return p >= P_HOOVER; }

/* ------------------------------------------------------------------ drops --- */
/* DROP: two bars of one of twelve builds, then the next section (A to B, B to C, C to D, D to A; in AUTO the
 * arrangement's next). The kind: one chosen on the main page's second knobs, or RANDOM, a different one each time. */
enum { D_SNARE, D_KICK, D_BREAKDOWN, D_FILTER, D_STUTTER, D_GAP, D_CLAP, D_TOMS, D_TAPE, D_HALF, D_RISER, D_UNISON, NDROPK };
static const char *const DROP_NAME[NDROPK + 1] = {"RANDOM", "SNARE ROLL", "KICK ROLL", "BREAKDOWN", "FILTER DOWN", "STUTTER",
                                                  "GAP + HORN", "CLAP ROLL", "TOM FILL", "TAPE STOP", "HALF TIME", "RISER",
                                                  "UNISON ROLL"};
static uint32_t drop_rng = 0x6A09E667u;
static uint32_t rnd_next(uint32_t *r)
{
    *r ^= *r << 13;
    *r ^= *r >> 17;
    *r ^= *r << 5;
    return *r;
}
static int drop_pick(void)
{
    int k;
    if (set.drop)
        return set.drop - 1;
    drop_rng ^= sq.abs_tick * 2654435761u;
    do
        k = (int)(rnd_next(&drop_rng) % NDROPK);
    while (k == sq.drop_last);
    return k;
}
static void drop_begin(uint32_t off)
{
    int k = drop_pick();
    sq.drop_kind = k;
    sq.drop_last = k;
    sq.build_bar = 0;
    if (k == D_SNARE || k == D_BREAKDOWN || k == D_RISER || k == D_STUTTER || k == D_UNISON)
        ev_add(off, EV_RISER, 100, 0, 0, (uint32_t)(step_samples() * 32.0f));
}
static void drop_land(uint32_t off)        /* the first beat after it: the crash, and the horn after a gap */
{
    ev_add(off, EV_CRASH, 120, 0, 0, 0);
    if (sq.drop_kind == D_GAP)
        ev_add(off, EV_HORN, 120, 0, 0, (uint32_t)(0.38f * SR));
}
static int drop_pos(void) { return sq.build_bar >= 0 ? sq.build_bar * 16 + sq.step : -1; }   /* 0..31 */
/* the pattern's own hits a drop takes out (bit per part) at this step */
static uint32_t drop_skip(void)
{
    int pos = drop_pos(), s = sq.step;
    if (pos < 0)
        return 0;
    switch (sq.drop_kind) {
    case D_SNARE: return pos >= 24 ? 1u << P_KICK : 0;
    case D_KICK: return 1u << P_KICK;
    case D_BREAKDOWN: return 1u << P_KICK | (pos >= 16 ? 1u << P_SNARE : 0);
    case D_FILTER: return pos >= 28 ? 1u << P_KICK : 0;
    case D_GAP: return pos >= 16 ? 1u << P_KICK | 1u << P_SNARE | 1u << P_CLAP : 0;
    case D_CLAP: return pos >= 28 ? 1u << P_KICK : 1u << P_CLAP;
    case D_TOMS: return pos >= 16 ? 1u << P_KICK | 1u << P_SNARE | 1u << P_PERC : 0;
    case D_HALF: return 1u << P_KICK | 1u << P_SNARE | 1u << P_CLAP;
    case D_RISER: return pos >= 16 ? 1u << P_KICK : 0;
    case D_UNISON: return 1u << P_KICK | 1u << P_SNARE | 1u << P_CLAP;
    default: (void)s; return 0;
    }
}
static void hit(uint32_t off, int part, int vel, int note)
{
    int mp = part == EV_TOM ? P_PERC : part;
    if (mp < NP && (set.mutes >> mp & 1u))
        return;
    if (mp == P_KICK && kick_stop)
        return;
    ev_add(off, part, vel, note, 0, 0);
}
/* the drop's own hits, a tick at a time: at = ticks into the two bars (12 a 16th) */
static void drop_tick(uint32_t off)
{
    int pos = drop_pos(), at, q;
    float pr;
    if (pos < 0)
        return;
    at = pos * TPS + sq.tick;
    pr = (float)at / (32.0f * TPS);
    switch (sq.drop_kind) {
    case D_SNARE:                             /* the snare in 16ths, 32nds, 64ths, rising; the kick in 16ths, then out */
        q = pos < 16 ? TPS : pos < 24 ? TPS / 2 : TPS / 4;
        if (at % q == 0)
            hit(off, P_SNARE, 60 + (int)(67.0f * pr), (int)(12.0f * pr));
        if (pos >= 24 && pos < 28 && sq.tick == 0)
            hit(off, P_KICK, 110, 0);
        break;
    case D_KICK:                              /* the kick in quarters, 8ths, 16ths, 32nds, climbing, then silence */
        q = pos < 8 ? 4 * TPS : pos < 16 ? 2 * TPS : pos < 24 ? TPS : TPS / 2;
        if (pos < 30 && at % q == 0)
            hit(off, P_KICK, 96 + (int)(31.0f * pr), (int)(7.0f * pr));
        break;
    case D_BREAKDOWN:                         /* no kick; the snare comes back in 8ths, then 16ths */
        if (pos >= 16 && at % (pos < 28 ? 2 * TPS : TPS) == 0)
            hit(off, P_SNARE, 70 + (int)(50.0f * pr), (int)(5.0f * pr));
        break;
    case D_FILTER:                            /* the pattern under the filter closing; a snare on each beat of the last bar */
        if (pos >= 16 && at % (4 * TPS) == 0)
            hit(off, P_SNARE, 100, 0);
        break;
    case D_STUTTER:                           /* the audio does it (render); the kick holds the beat */
        break;
    case D_GAP:                               /* the second bar silent but a snare in 8ths falling away */
        if (pos >= 16 && pos < 24 && at % (2 * TPS) == 0)
            hit(off, P_SNARE, 110 - (pos - 16) * 6, 0);
        break;
    case D_CLAP:                              /* the clap in 8ths, 16ths, then 32nds with the snare */
        q = pos < 16 ? 2 * TPS : pos < 28 ? TPS : TPS / 2;
        if (at % q == 0) {
            hit(off, P_CLAP, 70 + (int)(57.0f * pr), 0);
            if (pos >= 28)
                hit(off, P_SNARE, 100, 0);
        }
        break;
    case D_TOMS:                              /* the 909 toms down the kit in 16ths, the last beat in 32nds */
        if (pos >= 12 && at % (pos < 28 ? TPS : TPS / 2) == 0)
            hit(off, EV_TOM, 90 + (int)(37.0f * pr), 12 - (pos - 12));
        break;
    case D_TAPE:                              /* the tape stops over the last two beats (render) */
        break;
    case D_HALF:                              /* half time: the kick on one, the snare on three, then a kick roll */
        if (sq.tick == 0 && pos < 28) {
            int s = pos & 15;
            if (s == 0 || s == 10)
                hit(off, P_KICK, 115, 0);
            if (s == 8)
                hit(off, P_SNARE, 120, 0);
        }
        if (pos >= 28 && at % (TPS / 2) == 0)
            hit(off, P_KICK, 110, (int)(4.0f * pr));
        break;
    case D_RISER:                             /* the second bar: no kick, the snare in 16ths under the riser */
        if (pos >= 16 && sq.tick == 0)
            hit(off, P_SNARE, 60 + (pos - 16) * 4, (pos - 16) / 2);
        break;
    case D_UNISON:                            /* the kick and snare together in 8ths, 16ths, 32nds */
        q = pos < 16 ? 2 * TPS : pos < 24 ? TPS : TPS / 2;
        if (pos < 31 && at % q == 0) {
            hit(off, P_KICK, 110, 0);
            hit(off, P_SNARE, 80 + (int)(47.0f * pr), (int)(5.0f * pr));
        }
        break;
    default: break;
    }
}

static void bar_start(uint32_t off)
{
    int landed = 0;
    if (set.autom) {
        if (sq.bar >= 0) {
            if (sq.build_bar >= 0 && sq.drop_user) {   /* DROP pressed: two bars, then the next section */
                if (++sq.build_bar >= 2) {
                    sq.build_bar = -1;
                    sq.drop_user = 0;
                    sq.sect = sq.sect + 1 >= NSECT ? 1 : sq.sect + 1;
                    sq.sbar = 0;
                    landed = 1;
                }
            } else if (++sq.sbar >= SECT[sq.sect].bars) {
                sq.sbar = 0;
                if (SECT[sq.sect].build)
                    landed = 1;
                sq.sect = sq.sect + 1 >= NSECT ? 1 : sq.sect + 1;
                if (SECT[sq.sect].crash && !landed)
                    ev_add(off, EV_CRASH, 110, 0, 0, 0);
            }
        }
        if (landed)
            drop_land(off);
        if (sq.build_pending) {
            sq.build_pending = 0;
            if (sq.build_bar < 0) {
                sq.drop_user = 1;
                drop_begin(off);
            }
        }
        sq.pat = SECT[sq.sect].pat;
        if (!sq.drop_user) {
            if (SECT[sq.sect].build && sq.sbar == 0)
                drop_begin(off);
            else if (SECT[sq.sect].build)
                sq.build_bar = sq.sbar;
            else
                sq.build_bar = -1;
        }
    } else {
        if (sq.build_bar >= 0 && ++sq.build_bar >= 2) {   /* the drop: the section after */
            sq.build_bar = -1;
            sq.pat = sq.queued >= 0 ? sq.queued : (sq.pat + 1) % NPAT;
            sq.queued = -1;
            drop_land(off);
        }
        if (sq.build_pending) {
            sq.build_pending = 0;
            if (sq.build_bar < 0)
                drop_begin(off);
        }
        if (sq.queued >= 0 && sq.build_bar < 0) {
            sq.pat = sq.queued;
            sq.queued = -1;
            if (sq.pat == 3)
                ev_add(off, EV_CRASH, 110, 0, 0, 0);
        }
        set.pat = (uint8_t)sq.pat;
    }
    sq.bar++;
}

static void step_start(uint32_t off)
{
    int p, s = sq.step, pat;
    float sl = step_samples();
    int rollout;
    uint32_t skip;
    if (s == 0)
        bar_start(off);
    pat = sq.pat;
    rollout = set.autom && !sq.drop_user && SECT[sq.sect].rollout && sq.sbar == SECT[sq.sect].bars - 1;
    skip = drop_skip();
    for (p = 0; p < NP; p++) {
        int v = set.vel[pat][p][s], vv = v & 127, tie = v >> 7, note = set.note[pat][p][s];
        uint32_t gate = 0;
        if (!vv || (set.mutes >> p & 1u) || (skip >> p & 1u))
            continue;
        if (p == P_KICK && (kick_stop || sq.roll_on[0] || (rollout && s >= 8)))
            continue;
        if (is_tonal(p)) {
            int d = next_note_dist(pat, p, s);
            int g = 1 + set.part[p].decay * 15 / 100;
            if (p == P_FX && (set.part[P_FX].model == F_RISER || set.part[P_FX].model == F_NOISEUP))
                g = 16;
            gate = (uint32_t)(sl * (float)(tie ? d : (g < d ? g : d)) - (tie ? 0.0f : sl * 0.25f));
        }
        ev_add(off, p, vv, note, tie, gate);
    }
    /* AUTO's roll out of a main section: the kick in 16ths through the bar's second half */
    if (rollout && s >= 8 && !kick_stop && !(set.mutes & 1u))
        ev_add(off, P_KICK, 110, 0, 0, 0);
}

static void tick_rolls(uint32_t off)
{
    int r;
    /* the held rolls */
    for (r = 0; r < 3; r++) {
        uint32_t el;
        int every, vel, part = r == 0 ? P_KICK : r == 1 ? P_SNARE : P_CLAP;
        if (!sq.roll_on[r])
            continue;
        el = sq.abs_tick - sq.roll_t0[r];
        if (r == 0)
            every = el < 4u * TPS ? TPS : TPS / 2;
        else
            every = el < 4u * TPS ? TPS : el < 8u * TPS ? TPS / 2 : TPS / 4;
        if (r == 2 && every < TPS / 2)
            every = TPS / 2;
        if (el % (uint32_t)every)
            continue;
        vel = r == 0 ? 115 : 70 + (int)(57.0f * fm_minf((float)el / (12.0f * TPS), 1.0f));
        if (!(set.mutes >> part & 1u))
            ev_add(off, part, vel, 0, 0, 0);
    }
    drop_tick(off);
    /* AUTO's roll out: the kick at 32nds through the bar's last beat */
    if (set.autom && !sq.drop_user && SECT[sq.sect].rollout && sq.sbar == SECT[sq.sect].bars - 1 && sq.step >= 12
        && sq.tick == TPS / 2 && !kick_stop && !(set.mutes & 1u))
        ev_add(off, P_KICK, 110, 0, 0, 0);
}

static void seq_tick(uint32_t off)    /* one tick, at sample off of the block */
{
    if (sq.tick == 0)
        step_start(off);
    tick_rolls(off);
    sq.abs_tick++;
    sq.tick++;
    if (sq.tick >= TPS) {
        sq.tick = 0;
        sq.step = (sq.step + 1) % NSTEP;
    }
}

static void seq_reset(void)
{
    sq.step = 0;
    sq.tick = 0;
    sq.tphase = 0.0f;
    sq.bar = -1;
    sq.sect = 0;
    sq.sbar = 0;
    sq.build_bar = -1;
    sq.build_pending = 0;
    sq.drop_user = 0;
    sq.queued = -1;
    sq.pat = set.autom ? 0 : set.pat;
}

static void midi_in(void)
{
    uint32_t pkt;
    int port;
    while (plat_midi_in(&pkt, &port)) {
        uint32_t st = (pkt >> 8) & 0xFFu;
        if (st == 0xF8u) {
            if (sq.clk_n && sq.blocks > sq.clk_last_blk) {
                uint32_t per = (sq.blocks - sq.clk_last_blk) * APP_BLOCK;
                if (per < 8000u)          /* (a gap: the clock stopped and came back) */
                    sq.clk_period = sq.clk_period ? (sq.clk_period * 7u + per) / 8u : per;
            }
            sq.clk_last_blk = sq.blocks;
            sq.clk_n++;
            sq.ext_seen = plat_ms();
            if (sq.ext && sq.playing) {
                sq.clk_cnt++;
                sq.ext_pending += 2;      /* two ticks a clock (12 a step, 6 clocks a step) */
            }
        } else if (st == 0xFAu) {
            start_req = 1;
            sq.ext = 1;
            sq.clk_cnt = 0;
        } else if (st == 0xFBu) {
            sq.ext = 1;
            sq.playing = 1;
        } else if (st == 0xFCu) {
            stop_req = 1;
        }
    }
}

static void sequence(uint32_t n)
{
    nev = 0;
    if (start_req) {
        start_req = 0;
        seq_reset();
        sq.playing = 1;
        if (sq.ext)
            sq.ext_pending = 0;
    }
    if (stop_req) {
        stop_req = 0;
        sq.playing = 0;
        sq.ext = 0;
    }
    if (sq.ext && plat_ms() - sq.ext_seen > 500u)
        sq.ext = 0;                       /* the clock went away: our own again */
    if (!sq.playing)
        return;
    if (build_req) {
        build_req = 0;
        sq.build_pending = 1;
    }
    if (horn_req) {
        horn_req = 0;
        ev_add(0, EV_HORN, 110, 0, 0, (uint32_t)(0.38f * SR));
    }
    if (sq.ext) {
        float half = sq.clk_period ? (float)sq.clk_period * 0.5f : 64.0f;
        if (sq.ext_due > 0.0f) {          /* the second tick of the last clock */
            if (sq.ext_due < (float)n) {
                seq_tick((uint32_t)sq.ext_due);
                sq.ext_due = 0.0f;
            } else
                sq.ext_due -= (float)n;
        }
        while (sq.ext_pending >= 2) {
            sq.ext_pending -= 2;
            seq_tick(0);
            if (half < (float)n)
                seq_tick((uint32_t)half);
            else
                sq.ext_due = half - (float)n;
        }
        return;
    }
    {
        float tl = step_samples() / (float)TPS, t = 0.0f;
        for (;;) {
            float left = tl - sq.tphase;
            if (sq.tphase == 0.0f) {
                seq_tick((uint32_t)t);
            }
            if (t + left < (float)n) {
                t += left;
                sq.tphase = 0.0f;
                continue;
            }
            sq.tphase += (float)n - t;
            break;
        }
    }
}

static float dL[APP_BLOCK], dR[APP_BLOCK], ddel[APP_BLOCK], dverb[APP_BLOCK];
static void drum_event(const ev_t *e)
{
    float dsc;
    switch (e->part) {
    case P_KICK: kick_trig(e->vel, e->note); break;
    case P_SNARE: snare_trig(e->vel, e->note); break;
    case P_CLAP: clap_trig(e->vel); break;
    case P_HAT:
        dsc = 0.4f + 1.2f * (float)set.part[P_HAT].decay / 100.0f;
        hat_trig(&hv[0], &HATM[set.part[P_HAT].model], P_HAT, e->vel, dsc);
        if (hv[1].on)
            hv[1].ak = 0.995f;            /* the closed hat chokes the open one */
        break;
    case P_OPEN:
        dsc = 0.4f + 1.2f * (float)set.part[P_OPEN].decay / 100.0f;
        hat_trig(&hv[1], &OPENM[set.part[P_OPEN].model], P_OPEN, e->vel, dsc);
        break;
    case P_PERC: perc_trig(&PERCM[set.part[P_PERC].model], e->vel, e->note); break;
    case EV_TOM: perc_trig(&PERCM[3], e->vel, e->note); sq.flash[P_PERC] = sq.blocks; break;
    case EV_CRASH: hat_trig(&hv[2], &OPENM[3], P_OPEN, e->vel, 1.0f); break;
    default: break;
    }
    if (e->part < NP)
        sq.flash[e->part] = sq.blocks;
}
static void drums(uint32_t n, const ev_t *ev, int ne)
{
    uint32_t i;
    int ei = 0, p;
    static const float MIXG[6] = {0.78f, 1.05f, 1.05f, 1.8f, 1.8f, 1.0f};   /* balanced against the records: the kick sits in it */
    float gl[NP], gr[NP], ec[NP], vs[NP], pm[NP];
    for (p = 0; p < P_HOOVER; p++) {
        pan_of(p, lvl_of(p) * mute_of(p) * MIXG[p], &gl[p], &gr[p]);
        ec[p] = set.part[p].echo / 100.0f;
        vs[p] = vsend_of(p);
        pm[p] = p == P_KICK ? 0.0f : pump_of(p);
    }
    for (i = 0; i < n; i++) {
        float x[P_HOOVER] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}, cr = 0.0f, metal = 0.0f, metal2 = 0.0f, l, r, d, v, dk1 = duck[i];
        while (ei < ne && ev[ei].off <= i)
            drum_event(&ev[ei++]);
        if (kv[0].on)
            x[P_KICK] += kick_tick(&kv[0]);
        if (kv[1].on)
            x[P_KICK] += kick_tick(&kv[1]);
        if (sv.on)
            x[P_SNARE] = snare_tick();
        if (cv.on)
            x[P_CLAP] = clap_tick();
        if (hv[0].on || hv[1].on || hv[2].on) {
            int j;
            for (j = 0; j < 6; j++) {
                mph[j] += MF[j] * ISR;
                if (mph[j] >= 1.0f)
                    mph[j] -= 1.0f;
                metal += mph[j] < 0.5f ? 0.17f : -0.17f;
                metal2 += frac(mph[j] * 1.35f) < 0.5f ? 0.17f : -0.17f;
            }
        }
        if (hv[0].on)
            x[P_HAT] = hat_tick(&hv[0], metal, metal2);
        if (hv[1].on)
            x[P_OPEN] = hat_tick(&hv[1], metal, metal2);
        if (hv[2].on)
            cr = hat_tick(&hv[2], metal, metal2) * 0.16f * 1.8f;
        if (pv.on)
            x[P_PERC] = perc_tick();
        l = r = cr;
        d = 0.0f;
        v = cr * 0.3f;
        for (p = 0; p < P_HOOVER; p++) {
            float y = x[p], m;
            if (y == 0.0f)
                continue;
            y *= 1.0f - pm[p] * dk1;
            l += y * gl[p];
            r += y * gr[p];
            m = y * 0.5f * (gl[p] + gr[p]);
            d += m * ec[p];
            v += m * vs[p];
        }
        dL[i] = l;
        dR[i] = r;
        ddel[i] = d;
        dverb[i] = v;
    }
}

static void tonal_core2(uint32_t n) { tonal_job(n); }

static float gain_now;
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t i;
    int on2;
    float gain = (float)master_q12 / 4096.0f * 8300000.0f;
    float space = (float)set.space / 100.0f, drive = (float)set.drive / 100.0f;
    float sl = step_samples();
    int dly_len = (int)(sl * DT_STEPS[set.dtime < NDT ? set.dtime : DT_D8]);
    float fc, g, fsw_target, dfb = (float)set.dfb / 100.0f, cfb = 0.70f + 0.23f * (float)set.vsize / 100.0f;
    float dry = 1.0f, dpr;
    int dpos;
    uint32_t held = perf_held;
    midi_in();
    /* the rolls start on the grid: a roll held starts at the next tick */
    {
        static const int RK[3] = {FX_KROLL, FX_SROLL, FX_CROLL};
        int r;
        for (r = 0; r < 3; r++) {
            int h = held >> RK[r] & 1u;
            if (h && !sq.roll_on[r]) {
                sq.roll_on[r] = 1;
                sq.roll_t0[r] = sq.abs_tick + (uint32_t)((TPS - sq.tick) % TPS);
            } else if (!h)
                sq.roll_on[r] = 0;
        }
    }
    sequence(n);
    if (dly_len > DLY_N - 1)
        dly_len = DLY_N - 1;
    /* the pump: the kicks of this block, each ducking what asks for it */
    {
        float rk = dk(sl * 1.3f * ISR);
        int e2 = 0;
        for (i = 0; i < n; i++) {
            for (e2 = 0; e2 < nev; e2++)
                if (evs[e2].off == i && evs[e2].part == P_KICK)
                    duck_tgt = (float)evs[e2].vel / 127.0f;
            duck_env += (duck_tgt - duck_env) * 0.03f;
            duck_tgt *= rk;
            duck[i] = duck_env;
        }
    }
    /* the drop playing: where it is, for the filter, the gap, the stutter and the tape */
    dpos = drop_pos();
    dpr = dpos < 0 ? 0.0f : ((float)dpos + (float)sq.tick / TPS) / 32.0f;
    /* DIVE: the tonal parts bend down an octave while held */
    sq.dive += ((held >> FX_DIVE & 1u) ? -12.0f - sq.dive : -sq.dive) * ((held >> FX_DIVE & 1u) ? 0.012f : 0.08f);
    bend_now = sq.dive;
    job_ev = evs;
    job_nev = nev;
    job_cho = HOOVM[set.part[P_HOOVER].model].chorus;
    if (STABM[set.part[P_STAB].model].chorus > job_cho)
        job_cho = STABM[set.part[P_STAB].model].chorus;
    on2 = plat_cpu2_on() && plat_cpu2_run(tonal_core2, n);
    drums(n, evs, nev);
    if (!on2 || plat_cpu2_wait() != 0)
        tonal_job(n);
    /* FILTER: the low-pass closes over a bar while held, and opens fast */
    fsw_target = (held >> FX_FILTER & 1u) ? 0.0f : 1.0f;
    sq.filt_sweep += (fsw_target - sq.filt_sweep) * (fsw_target < sq.filt_sweep ? (float)n / (sl * 16.0f) : 0.08f);
    if (sq.filt_sweep < 0.0f)
        sq.filt_sweep = 0.0f;
    fc = 150.0f * fm_exp2f(7.0f * fm_minf((float)set.filt / 100.0f, sq.filt_sweep * (float)set.filt / 100.0f + 0.0f));
    if (dpos >= 0 && sq.drop_kind == D_FILTER)           /* the filter down: to 150 Hz over the two bars */
        fc = fm_minf(fc, 150.0f * fm_exp2f(7.0f * (1.0f - dpr) * (1.0f - dpr)));
    else if (dpos >= 0 && sq.drop_kind == D_BREAKDOWN)   /* the breakdown: closed to 400 Hz in a bar, open again in the next */
        fc = fm_minf(fc, 400.0f * fm_exp2f(5.4f * (dpr < 0.5f ? 1.0f - dpr * 2.0f : (dpr - 0.5f) * 2.0f)));
    if (dpos >= 24 && sq.drop_kind == D_GAP)             /* the gap: the dry sound out, the echoes and the room left */
        dry = 0.0f;
    g = fm_tanf(FM_PI * fm_minf(fc, 18000.0f) * ISR);
    sq.drive_now += ((held >> FX_CRUSH & 1u ? 1.0f : drive) - sq.drive_now) * 0.05f;
    /* TAPE STOP and STUTTER */
    if ((held >> FX_TAPE & 1u) || (dpos >= 24 && sq.drop_kind == D_TAPE)) {
        if (!sq.tape_on) {
            sq.tape_on = 1;
            sq.tape_rate = 1.0f;
            sq.tape_pos = (float)tape_w;
        }
    } else
        sq.tape_on = 0;
    if (dpos >= 16 && sq.drop_kind == D_STUTTER) {     /* the stutter build: a beat, half, a 16th, a 32nd, again */
        int ph = dpos < 24 ? 0 : dpos < 28 ? 1 : dpos < 30 ? 2 : 3;
        if (!sq.stut_on || sq.stut_phase != ph) {
            sq.stut_on = 1;
            sq.stut_phase = ph;
            sq.stut_start = tape_w;
            sq.stut_t0 = 0;
        }
        sq.stut_len = (int)(sl * (ph == 0 ? 4.0f : ph == 1 ? 2.0f : ph == 2 ? 1.0f : 0.5f));
    } else {
        if (held >> FX_STUTTER & 1u) {
            if (!sq.stut_on) {
                sq.stut_on = 1;
                sq.stut_start = tape_w;
                sq.stut_t0 = 0;
            }
        } else
            sq.stut_on = 0;
        sq.stut_phase = -1;
        sq.stut_len = (int)(sl * (sq.stut_t0 < (uint32_t)(sl * 4.0f) ? 1.0f : 0.5f));
    }
    if (sq.stut_len < 64)
        sq.stut_len = 64;
    if (sq.stut_len > TAPE_N - 1)
        sq.stut_len = TAPE_N - 1;
    for (i = 0; i < n; i++) {
        float l = (dL[i] + tL[i]) * dry, r = (dR[i] + tR[i]) * dry, dl, dr, din, vin, vout = 0.0f;
        int j, rd;
        gain_now += (gain - gain_now) * 0.004f;
        /* the echo: dotted 8ths, ping-pong */
        rd = (dly_w - dly_len + DLY_N) & (DLY_N - 1);
        dl = (float)dlyL[rd] * (1.0f / 12000.0f);
        dr = (float)dlyR[rd] * (1.0f / 12000.0f);
        din = ddel[i] + tdel[i];
        dly_lp += 0.35f * (dr - dly_lp);
        dlyL[dly_w] = (int16_t)(clip1((din + dly_lp * dfb) * 0.5f) * 24000.0f);
        dlyR[dly_w] = (int16_t)(clip1(dl * dfb * 0.5f) * 24000.0f);
        dly_w = (dly_w + 1) & (DLY_N - 1);
        /* the room: four combs and two allpasses */
        vin = (dverb[i] + tverb[i]) * 0.12f;
        for (j = 0; j < 4; j++) {
            float *b = COMB[j], y = b[comb_i[j]];
            comb_f[j] += 0.3f * (y - comb_f[j]);
            b[comb_i[j]] = vin + comb_f[j] * cfb;
            if (++comb_i[j] >= COMB_N[j])
                comb_i[j] = 0;
            vout += y;
        }
        for (j = 0; j < 2; j++) {
            float *b = AP[j], y = b[ap_i[j]], v = vout + y * 0.5f;
            b[ap_i[j]] = v;
            vout = y - v * 0.5f;
            if (++ap_i[j] >= AP_N[j])
                ap_i[j] = 0;
        }
        l += (dl * 0.9f + vout) * space * 1.4f;
        r += (dr * 0.9f + vout) * space * 1.4f;
        /* the master low-pass (TPT state variable, both sides) */
        if (fc < 17000.0f) {
            float *s1 = sq.flt_s1, *s2 = sq.flt_s2, k2 = 1.414f, h, bp, lp;
            h = (l - (k2 + g) * s1[0] - s2[0]) / (1.0f + g * (g + k2));
            bp = g * h + s1[0];
            s1[0] = g * h + bp;
            lp = g * bp + s2[0];
            s2[0] = g * bp + lp;
            l = lp;
            h = (r - (k2 + g) * s1[1] - s2[1]) / (1.0f + g * (g + k2));
            bp = g * h + s1[1];
            s1[1] = g * h + bp;
            lp = g * bp + s2[1];
            s2[1] = g * bp + lp;
            r = lp;
        }
        /* everything through the same distortion, as the records were */
        {
            float d = 0.6f + 2.6f * sq.drive_now;
            l = fm_tanhf(l * d) * (1.0f / (0.55f + 0.45f * d));
            r = fm_tanhf(r * d) * (1.0f / (0.55f + 0.45f * d));
        }
        if (held >> FX_CRUSH & 1u) {      /* CRUSH: 6 bits at a quarter of the rate */
            sq.sh_c += 0.25f;
            if (sq.sh_c >= 1.0f) {
                sq.sh_c -= 1.0f;
                sq.sh_l = fm_floorf(l * 32.0f) / 32.0f;
                sq.sh_r = fm_floorf(r * 32.0f) / 32.0f;
            }
            l = sq.sh_l;
            r = sq.sh_r;
        }
        tapeL[tape_w] = (int16_t)(clip1(l * 0.5f) * 32000.0f);
        tapeR[tape_w] = (int16_t)(clip1(r * 0.5f) * 32000.0f);
        if (sq.tape_on) {                 /* the tape slows to a stop over 0.7 s */
            int a, b;
            float fr;
            sq.tape_pos += sq.tape_rate;
            sq.tape_rate -= 1.0f / (dpos >= 0 ? sl * 8.0f : 0.7f * SR);
            if (sq.tape_rate < 0.0f)
                sq.tape_rate = 0.0f;
            a = (int)sq.tape_pos;
            fr = sq.tape_pos - (float)a;
            b = (a + 1) & (TAPE_N - 1);
            a &= TAPE_N - 1;
            l = ((float)tapeL[a] * (1.0f - fr) + (float)tapeL[b] * fr) * (2.0f / 32000.0f) * fm_minf(sq.tape_rate * 3.0f, 1.0f);
            r = ((float)tapeR[a] * (1.0f - fr) + (float)tapeR[b] * fr) * (2.0f / 32000.0f) * fm_minf(sq.tape_rate * 3.0f, 1.0f);
        } else if (sq.stut_on) {          /* the 16th it was pressed on, again and again (32nds after a beat) */
            int ph = (int)(sq.stut_t0 % (uint32_t)sq.stut_len), at = (sq.stut_start + ph) & (TAPE_N - 1);
            float w = ph < 64 ? (float)ph / 64.0f : ph > sq.stut_len - 64 ? (float)(sq.stut_len - ph) / 64.0f : 1.0f;
            if (sq.stut_t0 >= (uint32_t)sq.stut_len) {
                l = (float)tapeL[at] * (2.0f / 32000.0f) * w;
                r = (float)tapeR[at] * (2.0f / 32000.0f) * w;
            }
            sq.stut_t0++;
        }
        tape_w = (tape_w + 1) & (TAPE_N - 1);
        l = fm_tanhf(l * 0.9f) * 0.95f;
        r = fm_tanhf(r * 0.9f) * 0.95f;
        lr[2 * i] = (int32_t)(l * gain_now);
        lr[2 * i + 1] = (int32_t)(r * gain_now);
    }
    sq.blocks++;
}

void app_panic(void)
{
    sq.playing = 0;
    kv[0].on = kv[1].on = 0;
    sv.on = cv.on = pv.on = 0;
    hv[0].on = hv[1].on = hv[2].on = 0;
    hov.on = stv.on = ldv.on = 0;
    fxv[0].on = fxv[1].on = fxv[2].on = 0;
}

void app_init(void)
{
    memset((void *)&sq, 0, sizeof sq);
    settings_load();
#ifdef PLAT_HOST
    if (getenv("HAKKE_STYLE") && !song_used[set.song])   /* the demo and the measurements: a 0.2 style in an empty song */
        style_load(atoi(getenv("HAKKE_STYLE"))), set_dirty = 1;
    if (getenv("HAKKE_SOLO"))                 /* the measurements: one part alone (a bitmask of those kept) */
        set.mutes = (uint16_t)(~(unsigned)atoi(getenv("HAKKE_SOLO")) & 0x3FFu);
#endif
    seq_reset();
    sq.filt_sweep = 1.0f;
    sq.drive_now = (float)set.drive / 100.0f;
    plat_cpu2_set(1);
}

/* --------------------------------------------------------------------- UI --- */
enum { PG_MAIN, PG_STEP, PG_SOUND, NPG };
static const char *const PG_NAME[NPG] = {"MAIN", "STEPS", "SOUND"}, *const PG_NAME2[NPG] = {"MAIN 2", "STEPS", "SOUND FX"};
static struct {
    char msg[2][28];
    uint32_t msg_until;
    uint32_t keys, btn;
    int page, part, last_step, browse, browsing, bank;   /* bank: the second knobs of MAIN and SOUND */
    uint32_t browse_t;
    int redraw;
    int last_step_drawn;
} ui;

static void text_cat(char *d, const char *s)
{
    while (*d)
        d++;
    while (*s)
        *d++ = *s++;
    *d = 0;
}
static void int_text(int32_t v, char *b)
{
    char t[12];
    int n = 0;
    uint32_t u = (uint32_t)(v < 0 ? -v : v);
    do
        t[n++] = (char)('0' + u % 10u);
    while ((u /= 10u) && n < 11);
    if (v < 0)
        *b++ = '-';
    while (n)
        *b++ = t[--n];
    *b = 0;
}
static const char *const NOTE_N[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

void app_say(const char *a, const char *b)
{
    uint32_t i;
    char t[64];
    for (i = 0; i < 27u && a && a[i]; i++)
        ui.msg[0][i] = a[i];
    ui.msg[0][i] = 0;
    for (i = 0; i < 27u && b && b[i]; i++)
        ui.msg[1][i] = b[i];
    ui.msg[1][i] = 0;
    ui.msg_until = plat_ms() + 1400u;
    ui.redraw = 1;
    if (ann_on()) {
        t[0] = 0;
        text_cat(t, ui.msg[0]);
        if (ui.msg[1][0]) {
            text_cat(t, " ");
            text_cat(t, ui.msg[1]);
        }
        ann_say(t, 0, ANN_NOW);
    }
}
static void say_int(const char *a, int v, const char *unit)
{
    char t[20];
    int_text(v, t);
    if (unit)
        text_cat(t, unit);
    app_say(a, t);
}
static void dirty(void)
{
    set_dirty = 1;
    ui.redraw = 1;
}
static int knob_val(int v, int d, int lo, int hi) { return clamp(v + d, lo, hi); }

static void page_knob(int k, int d)          /* k 0..3: K1..K4 */
{
    part_t *pp = &set.part[ui.part];
    int fx = ui.btn >> B_FX & 1u;
    if (ui.page == PG_MAIN && ui.bank) {
        if (k == 0) {
            set.drop = (uint8_t)knob_val(set.drop, d, 0, NDROP);
            app_say("DROP", DROP_NAME[set.drop]);
        } else if (k == 1) {
            set.dtime = (uint8_t)knob_val(set.dtime, d, 0, NDT - 1);
            app_say("DELAY TIME", DT_NAME[set.dtime]);
        } else if (k == 2) {
            set.dfb = (uint8_t)knob_val(set.dfb, d * 2, 0, 90);
            say_int("FEEDBACK", set.dfb, "");
        } else {
            set.vsize = (uint8_t)knob_val(set.vsize, d * 2, 0, 100);
            say_int("REVERB SIZE", set.vsize, "");
        }
    } else if (ui.page == PG_SOUND && ui.bank) {
        if (k == 0) {
            pp->echo = (uint8_t)knob_val(pp->echo, d * 2, 0, 100);
            say_int("DELAY", pp->echo, "");
        } else if (k == 1) {
            pp->verb = (uint8_t)knob_val(pp->verb, d * 2, 0, 100);
            say_int("REVERB", pp->verb, "");
        } else if (k == 2) {
            pp->pan = (int8_t)knob_val(pp->pan, d * 2, -50, 50);
            if (pp->pan == 0)
                app_say("PAN", "CENTER");
            else
                say_int(pp->pan < 0 ? "PAN LEFT" : "PAN RIGHT", pp->pan < 0 ? -pp->pan : pp->pan, "");
        } else if (ui.part == P_KICK) {
            app_say("PUMP", "THE KICK DUCKS THE OTHERS");
            return;
        } else {
            pp->pump = (uint8_t)knob_val(pp->pump, d * 2, 0, 100);
            say_int("KICK PUMP", pp->pump, "");
        }
    } else if (ui.page == PG_MAIN) {
        if (k == 0) {
            set.bpm = (uint8_t)knob_val(set.bpm, d, 100, 250);
            say_int("TEMPO", set.bpm, " BPM");
        } else if (k == 1) {
            set.drive = (uint8_t)knob_val(set.drive, d * 2, 0, 100);
            say_int("DRIVE", set.drive, "");
        } else if (k == 2) {
            set.filt = (uint8_t)knob_val(set.filt, d * 2, 0, 100);
            say_int("FILTER", set.filt, "");
        } else {
            set.space = (uint8_t)knob_val(set.space, d * 2, 0, 100);
            say_int("SPACE", set.space, "");
        }
    } else if (ui.page == PG_STEP) {
        int s = ui.last_step, pat = sq.pat;
        if (k == 0) {
            if (s >= 0 && (set.vel[pat][ui.part][s] & 127)) {
                int v = knob_val(set.vel[pat][ui.part][s] & 127, d * 4, 1, 127);
                set.vel[pat][ui.part][s] = (uint8_t)((set.vel[pat][ui.part][s] & 0x80) | v);
                set.vel_new = (uint8_t)v;
                say_int("VELOCITY", v, "");
            } else {
                set.vel_new = (uint8_t)knob_val(set.vel_new, d * 4, 1, 127);
                say_int("NEW STEPS", set.vel_new, "");
            }
        } else if (k == 1) {
            if (s >= 0) {
                int nt = knob_val(set.note[pat][ui.part][s], d, -12, 24);
                set.note[pat][ui.part][s] = (int8_t)nt;
                say_int("NOTE", nt, "");
            } else
                app_say("NOTE", "TAP A STEP");
        } else if (k == 2) {
            pp->model = (uint8_t)knob_val(pp->model, d, 0, NMOD[ui.part] - 1);
            app_say(PART_NAME[ui.part], model_name(ui.part, pp->model));
        } else {
            pp->level = (uint8_t)knob_val(pp->level, d * 2, 0, 100);
            say_int("LEVEL", pp->level, "");
        }
    } else {
        if (k == 0 && !fx) {
            pp->model = (uint8_t)knob_val(pp->model, d, 0, NMOD[ui.part] - 1);
            app_say(PART_NAME[ui.part], model_name(ui.part, pp->model));
        } else if (k == 0) {
            pp->tune = (int8_t)knob_val(pp->tune, d, -12, 12);
            say_int("TUNE", pp->tune, "");
        } else if (k == 1) {
            pp->decay = (uint8_t)knob_val(pp->decay, d * 2, 0, 100);
            say_int(is_tonal(ui.part) ? "LENGTH" : "DECAY", pp->decay, "");
        } else if (k == 2) {
            pp->drive = (uint8_t)knob_val(pp->drive, d * 2, 0, 100);
            say_int("DRIVE", pp->drive, "");
        } else {
            pp->level = (uint8_t)knob_val(pp->level, d * 2, 0, 100);
            say_int("LEVEL", pp->level, "");
        }
    }
    dirty();
}

/* SEQ again on a tonal part: a new pattern for it, in natural minor, from the root up. Chord tones on the strong
 * steps, passing tones between; a different one each press. */
static uint32_t seq_rng = 0x3C6EF372u;
static int rr(int n) { return (int)(rnd_next(&seq_rng) % (uint32_t)n); }
static const int8_t MINOR[7] = {0, 2, 3, 5, 7, 8, 10};
static int deg(int d)                     /* scale degree (any integer) to semitones */
{
    int o = 0;
    while (d < 0) { d += 7; o -= 12; }
    while (d >= 7) { d -= 7; o += 12; }
    return MINOR[d] + o;
}
static void seq_random(void)
{
    int pat = sq.pat, p = ui.part, s, kind = 0;
    uint8_t *v = set.vel[pat][p];
    int8_t *nt = set.note[pat][p];
    static const int8_t CHORD[3] = {0, 2, 4};          /* degrees of i: root, minor third, fifth */
    static const char *const KN[] = {"ACID", "ARP", "RIFF", "LONG", "CHORDS", "HITS"};
    seq_rng ^= plat_ms() * 2654435761u + ++sq.rnd_count * 0x9E3779B9u;
    rnd_next(&seq_rng);
    for (s = 0; s < NSTEP; s++) { v[s] = 0; nt[s] = 0; }
    if (p == P_LEAD) {
        kind = rr(3);
        if (kind == 0) {                              /* acid: busy 16ths, accents, slides, octave jumps */
            for (s = 0; s < NSTEP; s++) {
                int strong = (s & 3) == 0;
                if (!strong && rr(100) < 28)
                    continue;
                v[s] = (uint8_t)(rr(100) < (strong ? 45 : 22) ? 127 : 96);
                nt[s] = (int8_t)(strong && rr(100) < 60 ? deg(CHORD[rr(3)]) : deg(rr(7)));
                if (rr(100) < 25) nt[s] = (int8_t)(nt[s] + 12);
                if (s < 15 && rr(100) < 20) v[s] |= 0x80;    /* a slide into the next */
            }
            v[0] = 127; nt[0] = 0;
        } else if (kind == 1) {                       /* arp: chord tones up or up-down, the chord moving each bar half */
            static const int8_t PR[3][2] = {{0, 5}, {0, -2}, {0, 3}};
            int pr = rr(3), shape = rr(2), rate = rr(2) ? 1 : 2;
            for (s = 0; s < NSTEP; s += rate) {
                int idx = (s / rate) % (shape ? 4 : 3), c = shape && idx == 3 ? 1 : idx;
                int base = PR[pr][s >= 8];
                v[s] = (uint8_t)((s & 3) == 0 ? 120 : 92);
                nt[s] = (int8_t)(deg(base + CHORD[c]) + (idx == 2 && rr(100) < 30 ? 12 : 0));
            }
        } else {                                      /* riff: 3-3-2 hits, the last bar half answering, home at the end */
            static const uint8_t R[2][8] = {{1,0,0,1,0,0,1,0}, {1,0,1,1,0,1,0,1}};
            int r = rr(2), a = deg(CHORD[rr(3)]), b = deg(rr(7) - 1);
            for (s = 0; s < NSTEP; s++)
                if (R[r][s & 7]) {
                    v[s] = (uint8_t)((s & 7) == 0 ? 127 : 100);
                    nt[s] = (int8_t)(s < 8 ? ((s & 7) == 0 ? 0 : a) : ((s & 7) == 0 ? b : deg(rr(5))));
                }
            v[14] = 110; nt[14] = (int8_t)deg(-1);    /* the flat seventh, then the root again on the one */
        }
    } else if (p == P_HOOVER) {                   /* two to four long held notes from a falling minor motif */
        static const int8_t MOT[4][4] = {{0, 8, 7, 5}, {0, 3, 2, -2}, {0, -2, -4, -5}, {0, 7, 8, 7}};
        int m = rr(4), nn = 2 + rr(3), j;
        static const uint8_t AT[3][4] = {{0, 8, 0, 0}, {0, 6, 12, 0}, {0, 4, 8, 12}};
        kind = 3;
        for (j = 0; j < nn; j++) {
            s = AT[nn - 2][j];
            v[s] = 0x80 | 110;
            nt[s] = MOT[m][j];
        }
        v[AT[nn - 2][nn - 1]] = 110 | (rr(2) ? 0x80 : 0);
    } else if (p == P_STAB) {                     /* a rhythm over a progression: i-VI-VII, i-iv, i-VII */
        static const uint16_t RH[4] = {0x4444, 0x9292, 0x8209, 0x2222};
        static const int8_t PRG[3][4] = {{0, -4, -2, -2}, {0, 0, 5, 5}, {0, 0, -2, -2}};
        int r = rr(4), g = rr(3);
        kind = 4;
        for (s = 0; s < NSTEP; s++)
            if (RH[r] >> (15 - s) & 1u) {
                v[s] = (uint8_t)(100 + rr(28));
                nt[s] = PRG[g][s / 4];
            }
    } else {                                      /* FX: one to three hits, the first on the one */
        int nn = 1 + rr(3), j;
        kind = 5;
        v[0] = 110;
        for (j = 1; j < nn; j++) {
            s = 4 * (1 + rr(3)) + (rr(2) ? 2 : 0);
            v[s] = 100;
            nt[s] = (int8_t)deg(rr(5));
        }
    }
    ui.last_step = -1;
    {
        static char m[24];
        m[0] = 0;
        text_cat(m, PART_NAME[p]);
        text_cat(m, " ");
        text_cat(m, KN[kind]);
        app_say("RANDOM", m);
    }
    dirty();
}

static int pat_base(void) { return sq.playing && sq.queued >= 0 ? sq.queued : sq.pat; }  /* where a scroll goes on from */
static void pattern_ask(int p)
{
    static const char *const PN[NPAT] = {"A INTRO", "B MAIN", "C BREAK", "D DROP"};
    p = clamp(p, 0, NPAT - 1);
    if (set.autom) {
        set.autom = 0;
        app_say("AUTO OFF", PN[p]);
    } else
        app_say("PATTERN", PN[p]);
    if (sq.playing)
        sq.queued = p == sq.pat ? -1 : p;
    else {
        sq.pat = p;
        set.pat = (uint8_t)p;
    }
    dirty();
}

static void white_key(int w)               /* w 0..15 */
{
    int glo = ui.btn >> B_GLO & 1u, sel = ui.btn >> B_SEL & 1u;
    if (sel && w < NP) {
        set.mutes ^= (uint16_t)(1u << w);
        app_say(PART_NAME[w], (set.mutes >> w & 1u) ? "MUTED" : "ON");
        dirty();
        return;
    }
    (void)glo;
    if (ui.page == PG_STEP) {
        int pat = sq.pat, p = ui.part;
        uint8_t *v = &set.vel[pat][p][w];
        if (ui.btn >> B_FX & 1u) {        /* FX + a step: hold it to the next note */
            if (*v & 127) {
                *v ^= 0x80;
                app_say("HOLD", (*v & 0x80) ? "ON" : "OFF");
            }
        } else if (*v & 127) {
            *v = 0;
        } else {
            *v = set.vel_new;
        }
        ui.last_step = w;
        dirty();
        return;
    }
    if (w < NP) {
        set.mutes ^= (uint16_t)(1u << w);
        app_say(PART_NAME[w], (set.mutes >> w & 1u) ? "MUTED" : "ON");
        dirty();
    } else if (w >= 12) {
        pattern_ask(w - 12);
    } else if (w == 10 || w == 11) {
        ui.part = clamp(ui.part + (w == 10 ? -1 : 1), 0, NP - 1);
        app_say("PART", PART_NAME[ui.part]);
    }
}

static void black_key(int b, int down)
{
    if (down) {
        perf_held |= (uint16_t)(1u << b);
        if (b == FX_KSTOP) {
            kick_stop ^= 1u;
            app_say("KICK", kick_stop ? "STOPPED" : "BACK IN");
        } else if (b == FX_BUILD) {
            build_req = 1;
            app_say(set.drop ? DROP_NAME[set.drop] : "DROP", sq.playing ? "NEXT BAR" : "PRESS PLAY");
        } else if (b == FX_HORN) {
            horn_req = 1;
        }
        ui.redraw = 1;
    } else {
        perf_held &= (uint16_t)~(1u << b);
        ui.redraw = 1;
    }
}

static void input(void)
{
    static const uint8_t WK[16] = PLAT_WHITE_KEYS, BK[11] = PLAT_BLACK_KEYS;
    uint32_t keys = plat_keys(), btn = plat_buttons(), k, pressed = btn & ~ui.btn;
    int i, e;
    ui.btn = btn;
    for (i = 0; i < 16; i++) {
        uint32_t bit = 1u << WK[i];
        if ((keys & bit) && !(ui.keys & bit)) {
            if (btn >> B_GLO & 1u) {
                set.root = (uint8_t)((5 + WK[i]) % 12);
                app_say("KEY", NOTE_N[set.root]);
                dirty();
            } else
                white_key(i);
        }
    }
    for (i = 0; i < 11; i++) {
        uint32_t bit = 1u << BK[i];
        if ((keys & bit) && !(ui.keys & bit)) {
            if (btn >> B_GLO & 1u) {
                set.root = (uint8_t)((5 + BK[i]) % 12);
                app_say("KEY", NOTE_N[set.root]);
                dirty();
            } else
                black_key(i, 1);
        } else if (!(keys & bit) && (ui.keys & bit))
            black_key(i, 0);
    }
    ui.keys = keys;
    for (k = 0; k < NB; k++) {
        if (!(pressed >> k & 1u))
            continue;
        switch (k) {
        case B_PLAY:
            if (sq.playing) {
                stop_req = 1;
                app_say("STOP", "");
            } else {
                start_req = 1;
                app_say("PLAY", set.autom ? "AUTO" : "");
            }
            break;
        case B_HOME:
            ui.bank = ui.page == PG_MAIN ? !ui.bank : 0;
            ui.page = PG_MAIN;
            app_say("PAGE", ui.bank ? "MAIN 2: DROP, DELAY, REVERB" : "MAIN");
            break;
        case B_SEQ:
            if (ui.page == PG_STEP && is_tonal(ui.part))
                seq_random();
            else {
                ui.page = PG_STEP;
                ui.last_step = -1;
                app_say("PAGE", is_tonal(ui.part) ? "STEPS  SEQ AGAIN: RANDOM" : "STEPS");
            }
            break;
        case B_EDIT:
            ui.bank = ui.page == PG_SOUND ? !ui.bank : 0;
            ui.page = PG_SOUND;
            app_say("PAGE", ui.bank ? "SOUND FX: DELAY, REVERB, PAN" : "SOUND");
            break;
        case B_ARP:
            set.autom ^= 1u;
            if (set.autom && sq.playing) {
                sq.sect = 0;
                sq.sbar = -1;
                sq.bar = 0;
            }
            app_say("AUTO", set.autom ? "ON" : "OFF");
            dirty();
            break;
        case B_REC:
            if (ui.browsing) {
                int was = song_load(ui.browse);
                boot_rec_save();
                ui.browsing = 0;
                sq.queued = -1;
                sq.pat = set.pat;               /* the new song from its own section, in time (the step goes on) */
                set_dirty = 0;
                sq.drive_now = (float)set.drive / 100.0f;
                app_say(SONG_NAME[ui.browse], was ? "LOADED" : "EMPTY: WRITE IT");
                ui.redraw = 1;
            } else
                app_say("TURN PRESET", "THEN REC");
            break;
        case B_SAVE:
            if (song_save() == 0) {
                set_dirty = 0;
                app_say("SAVED", SONG_NAME[set.song]);
            } else
                app_say("SAVE FAILED", "TRY AGAIN");
            break;
        case B_OCTDN: pattern_ask(pat_base() - 1); break;
        case B_OCTUP: pattern_ask(pat_base() + 1); break;
        case B_LFO:
            if (btn >> B_SEL & 1u) {
                for (i = 0; i < NSTEP; i++) {
                    set.vel[sq.pat][ui.part][i] = 0;
                    set.note[sq.pat][ui.part][i] = 0;
                }
                app_say("CLEARED", PART_NAME[ui.part]);
                dirty();
            } else
                app_say("SEL + LFO", "CLEARS THE PART");
            break;
        case B_ENV:
            if (btn >> B_SEL & 1u) {
                int to = (sq.pat + 1) % NPAT, p2;
                for (p2 = 0; p2 < NP; p2++)
                    for (i = 0; i < NSTEP; i++) {
                        set.vel[to][p2][i] = set.vel[sq.pat][p2][i];
                        set.note[to][p2][i] = set.note[sq.pat][p2][i];
                    }
                app_say("COPIED TO", to == 0 ? "A" : to == 1 ? "B" : to == 2 ? "C" : "D");
                dirty();
            } else
                app_say("SEL + ENV", "COPIES THE PATTERN");
            break;
        default: break;
        }
        ui.redraw = 1;
    }
    if ((e = plat_enc(EN_SELECT)) != 0) {
        ui.part = clamp(ui.part + e, 0, NP - 1);
        ui.last_step = -1;
        app_say("PART", PART_NAME[ui.part]);
    }
    if ((e = plat_enc(EN_ALGO)) != 0)
        pattern_ask(pat_base() + e);
    if ((e = plat_enc(EN_PRESET)) != 0) {
        ui.browse = ui.browsing ? clamp(ui.browse + e, 0, NSONG - 1) : clamp(set.song + e, 0, NSONG - 1);
        ui.browsing = 1;
        ui.browse_t = plat_ms();
        app_say(SONG_NAME[ui.browse], song_used[ui.browse] ? "REC OPENS IT" : "EMPTY  REC OPENS IT");
    }
    if (ui.browsing && plat_ms() - ui.browse_t > 8000u) {
        ui.browsing = 0;
        ui.redraw = 1;
    }
    for (i = 0; i < 4; i++)
        if ((e = plat_enc(EN_K1 + i)) != 0)
            page_knob(i, e);
    {
        uint32_t lb = 0, lk = 0;
        if (sq.playing)
            lb |= 1u << B_PLAY | LED_PLAY_GREEN;
        if (set.autom)
            lb |= 1u << B_ARP;
        if (set_dirty)
            lb |= 1u << B_SAVE;
        if (ui.browsing)
            lb |= 1u << B_REC;
        lb |= 1u << (ui.page == PG_MAIN ? B_HOME : ui.page == PG_STEP ? B_SEQ : B_EDIT);
        if (ui.page == PG_STEP) {
            for (i = 0; i < 16; i++)
                if ((set.vel[sq.pat][ui.part][i] & 127) || (sq.playing && sq.step == i))
                    lk |= 1u << WK[i];
        } else {
            for (i = 0; i < NP; i++)
                if (!(set.mutes >> i & 1u))
                    lk |= 1u << WK[i];
            lk |= 1u << WK[12 + sq.pat];
        }
        for (i = 0; i < 11; i++)
            if ((perf_held >> i & 1u) || (i == FX_KSTOP && kick_stop))
                lk |= 1u << BK[i];
        plat_glow(1);
        plat_leds(lb | btn, lk | keys);
    }
}
void app_input_only(void) { input(); }

/* the screen */
static void box(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    cv_rect(x, y, w, 1, c);
    cv_rect(x, y + h - 1, w, 1, c);
    cv_rect(x, y, 1, h, c);
    cv_rect(x + w - 1, y, 1, h, c);
}
static void ctext(int32_t x, int32_t y, int32_t w, const felucca_font_t *f, const char *s, uint16_t c)
{
    cv_text(x + (w - text_w(f, s)) / 2, y, f, s, c);
}
static void knob_labels(char lab[4][12], char val[4][16])
{
    int i;
    for (i = 0; i < 4; i++) {
        int x = 2 + i * 60;
        cv_text(x + 2, 2, &FONT_T, lab[i], C_GRAY);
        cv_text(x + 2, 14, &FONT_XS, val[i], C_HI);
    }
}
static void fit_text(int32_t x, int32_t y, int32_t w, const char *s, uint16_t c)   /* as much as fits in w */
{
    char b[24];
    int n = 0;
    while (n < 23 && s[n]) {
        b[n] = s[n];
        n++;
    }
    b[n] = 0;
    while (n > 1 && text_w(&FONT_XS, b) > w)
        b[--n] = 0;
    cv_text(x, y, &FONT_XS, b, c);
}
static void draw(void)
{
    char t[40], lab[4][12], val[4][16];
    int i, pat = sq.pat, p = ui.part, now = (int)plat_ms();
    static const char PL[NPAT] = {'A', 'B', 'C', 'D'};
    const part_t *pp = &set.part[p];
    /* band 1: the header, the patterns, the parts */
    cv_begin(240, 120, C_BLACK);
    if ((uint32_t)now < ui.msg_until) {
        int32_t x = cv_text(8, 4, &FONT_B, ui.msg[0], C_WHITE);
        cv_text(x + 8, 4, &FONT_B, ui.msg[1], C_HI);
    } else {
        int sg = ui.browsing ? ui.browse : set.song;
        int32_t x = cv_text(8, 4, &FONT_B, SONG_NAME[sg], ui.browsing ? C_HI : C_WHITE);
        if (!song_used[sg] && !(sg == set.song && set_dirty))
            cv_text(x + 8, 4, &FONT_B, "EMPTY", C_GRAY);
        else if (sg == set.song && set_dirty)
            cv_text(x + 4, 4, &FONT_B, "*", C_AMB);
        t[0] = 0;
        int_text(sq.ext && sq.clk_period ? (int)(SR * 60.0f / ((float)sq.clk_period * 24.0f) + 0.5f) : set.bpm, t);
        text_cat(t, sq.ext ? " EXT" : " BPM");
        cv_text(232 - text_w(&FONT_B, t), 4, &FONT_B, t, C_HI);
    }
    cv_rect(0, 23, 240, 1, C_LINE);
    /* play state, AUTO and its section, the four patterns */
    cv_text(8, 28, &FONT_XS, sq.playing ? "PLAY" : "STOP", sq.playing ? C_HI : C_GRAY);
    t[0] = 0;
    text_cat(t, "KEY ");
    text_cat(t, NOTE_N[set.root]);
    cv_text(44, 28, &FONT_XS, t, C_AMB);
    if (set.autom) {
        t[0] = 0;
        text_cat(t, "AUTO ");
        text_cat(t, SECT[sq.sect].name);
        cv_text(84, 28, &FONT_XS, t, C_WHITE);
    }
    if (sq.build_bar >= 0 && set.autom && sq.drop_user) {
        cv_rect(84, 28, 64, 14, C_BLACK);
        fit_text(84, 28, 62, DROP_NAME[1 + sq.drop_kind], C_WHITE);
    } else if (!set.autom && (sq.build_bar >= 0 || sq.build_pending)) {
        fit_text(84, 28, 62, sq.build_bar >= 0 ? DROP_NAME[1 + sq.drop_kind] : "DROP", C_WHITE);
    }
    for (i = 0; i < NPAT; i++) {
        int32_t x = 150 + i * 22;
        char s[2] = {PL[i], 0};
        if (i == pat)
            cv_rect(x, 27, 20, 17, C_HI);
        else
            box(x, 27, 20, 17, sq.queued == i ? C_WHITE : C_LINE);
        ctext(x, 28, 20, &FONT_XS, s, i == pat ? C_BLACK : C_GRAY);
    }
    /* the ten parts */
    for (i = 0; i < NP; i++) {
        int32_t x = 2 + (i % 5) * 48, y = 50 + (i / 5) * 34;
        int hit = sq.playing && sq.blocks - sq.flash[i] < 14u, muted = set.mutes >> i & 1u;
        if (hit && !muted)
            cv_rect(x, y, 46, 30, C_HI);
        box(x, y, 46, 30, i == p ? C_WHITE : C_LINE);
        ctext(x, y + 2, 46, &FONT_T, PART_NAME[i], hit && !muted ? C_BLACK : muted ? C_DIM : C_GRAY);
        {
            const char *mn = muted ? "MUTE" : model_name(i, set.part[i].model);
            char sh[8];
            int j;
            for (j = 0; j < 7 && mn[j]; j++)
                sh[j] = mn[j];
            sh[j] = 0;
            ctext(x, y + 15, 46, &FONT_T, sh, hit && !muted ? C_BLACK : muted ? C_DIM : C_AMB);
        }
    }
    cv_blit(0, 0);
    /* band 2: the selected part's 16 steps, the knobs, the effects held */
    cv_begin(240, 120, C_BLACK);
    t[0] = 0;
    text_cat(t, PART_NAME[p]);
    text_cat(t, "  ");
    text_cat(t, model_name(p, pp->model));
    cv_text(8, 0, &FONT_XS, t, C_WHITE);
    {
        const char *pn = ui.bank ? PG_NAME2[ui.page] : PG_NAME[ui.page];
        cv_text(232 - text_w(&FONT_XS, pn), 0, &FONT_XS, pn, ui.bank ? C_AMB : C_GRAY);
    }
    for (i = 0; i < NSTEP; i++) {
        int32_t x = 4 + i * 14 + (i / 4) * 1, y = 18, h = 26;
        int v = set.vel[pat][p][i] & 127, cur = sq.playing && sq.step == i;
        box(x, y, 13, h, cur ? C_WHITE : (i % 4 == 0 ? C_GRAY : C_LINE));
        if (v) {
            int hh = 2 + v * (h - 4) / 127;
            cv_rect(x + 2, y + h - 2 - hh, 9, hh, (set.vel[pat][p][i] & 0x80) ? C_AMB : C_HI);
        }
        if (ui.page == PG_STEP && ui.last_step == i)
            cv_rect(x, y + h + 1, 13, 2, C_WHITE);
        if (v && (is_tonal(p) || p == P_KICK || p == P_PERC) && set.note[pat][p][i]) {
            char nt[6];
            int_text(set.note[pat][p][i], nt);
            ctext(x - 2, y + h + 3, 17, &FONT_T, nt, C_GRAY);
        }
    }
    /* the knobs of this page */
    if (ui.page == PG_MAIN && ui.bank) {
        (lab[0][0] = 0, text_cat(lab[0], "DROP"));
        {
            const char *dn = DROP_NAME[set.drop];
            int j;
            for (j = 0; j < 15 && dn[j]; j++)
                val[0][j] = dn[j];
            val[0][j] = 0;
        }
        (lab[1][0] = 0, text_cat(lab[1], "DELAY"));
        (val[1][0] = 0, text_cat(val[1], DT_NAME[set.dtime]));
        (lab[2][0] = 0, text_cat(lab[2], "FEEDBACK"));
        int_text(set.dfb, val[2]);
        (lab[3][0] = 0, text_cat(lab[3], "VERB SIZE"));
        int_text(set.vsize, val[3]);
    } else if (ui.page == PG_SOUND && ui.bank) {
        (lab[0][0] = 0, text_cat(lab[0], "DELAY"));
        int_text(pp->echo, val[0]);
        (lab[1][0] = 0, text_cat(lab[1], "REVERB"));
        int_text(pp->verb, val[1]);
        (lab[2][0] = 0, text_cat(lab[2], "PAN"));
        if (pp->pan == 0)
            (val[2][0] = 0, text_cat(val[2], "C"));
        else {
            val[2][0] = 0;
            text_cat(val[2], pp->pan < 0 ? "L" : "R");
            int_text(pp->pan < 0 ? -pp->pan : pp->pan, val[2] + 1);
        }
        (lab[3][0] = 0, text_cat(lab[3], "PUMP"));
        if (p == P_KICK)
            (val[3][0] = 0, text_cat(val[3], "-"));
        else
            int_text(pp->pump, val[3]);
    } else if (ui.page == PG_MAIN) {
        static const char *const L[4] = {"TEMPO", "DRIVE", "FILTER", "SPACE"};
        int v[4] = {set.bpm, set.drive, set.filt, set.space};
        for (i = 0; i < 4; i++) {
            lab[i][0] = 0;
            text_cat(lab[i], L[i]);
            int_text(v[i], val[i]);
        }
    } else if (ui.page == PG_STEP) {
        int s = ui.last_step;
        (lab[0][0] = 0, text_cat(lab[0], "VELOCITY"));
        int_text(s >= 0 && (set.vel[pat][p][s] & 127) ? (set.vel[pat][p][s] & 127) : set.vel_new, val[0]);
        (lab[1][0] = 0, text_cat(lab[1], "NOTE"));
        if (s >= 0)
            int_text(set.note[pat][p][s], val[1]);
        else
            (val[1][0] = 0, text_cat(val[1], "-"));
        (lab[2][0] = 0, text_cat(lab[2], "SOUND"));
        {
            const char *mn = model_name(p, pp->model);
            int j;
            for (j = 0; j < 9 && mn[j]; j++)
                val[2][j] = mn[j];
            val[2][j] = 0;
        }
        (lab[3][0] = 0, text_cat(lab[3], "LEVEL"));
        int_text(pp->level, val[3]);
    } else {
        int fx = ui.btn >> B_FX & 1u;
        lab[0][0] = 0;
        text_cat(lab[0], fx ? "TUNE" : "SOUND");
        if (fx)
            int_text(pp->tune, val[0]);
        else {
            const char *mn = model_name(p, pp->model);
            int j;
            for (j = 0; j < 9 && mn[j]; j++)
                val[0][j] = mn[j];
            val[0][j] = 0;
        }
        lab[1][0] = 0;
        text_cat(lab[1], is_tonal(p) ? "LENGTH" : "DECAY");
        int_text(pp->decay, val[1]);
        (lab[2][0] = 0, text_cat(lab[2], "DRIVE"));
        int_text(pp->drive, val[2]);
        (lab[3][0] = 0, text_cat(lab[3], "LEVEL"));
        int_text(pp->level, val[3]);
    }
    cv_rect(0, 60, 240, 1, C_LINE);
    {
        int32_t y0 = 64, i2;
        for (i2 = 0; i2 < 4; i2++) {
            int x = 2 + i2 * 60;
            cv_text(x + 4, y0, &FONT_T, lab[i2], C_GRAY);
            while (text_w(&FONT_XS, val[i2]) > 56 && val[i2][1])
                {
                    int z = 0;
                    while (val[i2][z])
                        z++;
                    val[i2][z - 1] = 0;
                }   /* a long sound name: as much as fits */
            cv_text(x + 4, y0 + 12, &FONT_XS, val[i2], C_HI);
        }
    }
    /* the effects held, or what the black keys do */
    cv_rect(0, 94, 240, 1, C_LINE);
    {
        int32_t x = 6;
        int any = 0;
        for (i = 0; i < NFX; i++)
            if ((perf_held >> i & 1u) || (i == FX_KSTOP && kick_stop)) {
                if (x > 200)
                    break;
                x = cv_text(x, 100, &FONT_XS, FX_NAME[i], C_WHITE) + 8;
                any = 1;
            }
        if (!any)
            cv_text(6, 100, &FONT_T, set_dirty ? "BLACK KEYS PERFORM   SAVE TO KEEP" : "BLACK KEYS PERFORM", C_DIM);
    }
    cv_blit(0, 120);
    (void)knob_labels;
}

/* the boot: the name. HAKKE in big block letters flickers on, then shakes and flashes to a 175 BPM kick. About 2.6 s,
 * then the main screen. The scene is drawn whole, twice: once a band. */
#define BOOT_MS 2600u
static uint32_t boot_t0;
static int boot_on;
static const uint8_t LOGO[5][7] = {            /* 5 x 7, a row a byte, bit 4 the left */
    {0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11},   /* H */
    {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11},   /* A */
    {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11},   /* K */
    {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11},   /* K */
    {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F},   /* E */
};
static int32_t band_lo, band_hi;               /* the rows of the scene in the band being drawn */
static void boot_scene(uint32_t t)
{
    enum { CELL = 7, W = 29 * CELL, H = 7 * CELL };
    uint32_t beat = 343u, bt = t % beat;           /* 175 BPM */
    float pulse = fm_expf(-(float)bt / 60.0f), lift;
    int32_t dx = 0, dy = 0, x0, y0, k, r, c;
    int v;
    uint16_t col, sh;
    if (t < 420u) {
        if (((t / 35u) * 2654435761u >> 28) < 7u)
            return;                                /* off, the way a bad tube comes on */
        lift = 0.0f;
    } else {
        lift = pulse;
        if (bt < 60u)
            dx = (int32_t)((t / 30u) & 1u ? 3 : -3), dy = 2;
    }
    v = 140 + (int)(115.0f * lift);                /* orange, to white-hot on the kick */
    col = RGB(255, v, (int)(200.0f * lift * lift));
    sh = RGB(70, 30, 0);
    x0 = (240 - W) / 2 + dx;
    y0 = 120 - H / 2 - 10 + dy;
    for (k = 0; k < 5; k++)
        for (r = 0; r < 7; r++)
            for (c = 0; c < 5; c++)
                if (LOGO[k][r] & (0x10 >> c)) {
                    int32_t x = x0 + (k * 6 + c) * CELL, y = y0 + r * CELL;
                    cv_rect(x + 3, y + 3, CELL, CELL, sh);   /* the drop shadow */
                    cv_rect(x, y, CELL, CELL, col);
                }
    if (t > 900u) {                                /* the line under it */
        const char *sub = "GABBER GROOVEBOX";
        cv_text((240 - text_w(&FONT_T, sub)) / 2, y0 + H + 16, &FONT_T, sub, C_GRAY);
    }
}
static void boot_draw(uint32_t t)
{
    int b;
    for (b = 0; b < 2; b++) {
        cv_begin(240, 120, C_BLACK);
        cv_oy = -120 * b;
        band_lo = 120 * b;
        band_hi = band_lo + 120;
        boot_scene(t);
        cv_oy = -120 * b;
        if (b == 0) {
            cv_text(234 - text_w(&FONT_T, "V1.0"), 4, &FONT_T, "V1.0", C_GRAY);
        } else {
            int32_t w = (int32_t)(t * 236u / BOOT_MS);
            cv_rect(2, 120 + 116, 236, 3, RGB(40, 20, 10));
            cv_rect(2, 120 + 116, w > 236 ? 236 : w, 3, RGB(255, 140, 0));
        }
        cv_oy = 0;
        cv_blit(0, (uint32_t)(120 * b));
    }
}

void app_ui_init(void)
{
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui.last_step = -1;
    ui.redraw = 1;
    boot_t0 = plat_ms();
    boot_on = 1;
}

void app_frame(void)
{
    static int last_step = -1, last_play = -1;
    static uint32_t last_draw;
    uint32_t now = plat_ms();
    input();
    ann_tick(now);
    if (boot_on) {
        if (now - boot_t0 < BOOT_MS && !sq.playing) {
            if (now - last_draw >= 30u) {
                last_draw = now;
                boot_draw(now - boot_t0);
            }
            return;
        }
        boot_on = 0;
        ui.redraw = 1;
    }
    if (sq.playing != last_play || (sq.playing && sq.step != last_step)) {
        last_play = sq.playing;
        last_step = sq.step;
        ui.redraw = 1;
    }
    if (ui.msg_until && now >= ui.msg_until) {
        ui.msg_until = 0;
        ui.redraw = 1;
    }
    if (ui.redraw && now - last_draw >= 30u) {
        ui.redraw = 0;
        last_draw = now;
        draw();
    }
}

/* ------------------------------------------------------------ companion --- */
int app_file_busy(void) { return sq.playing; }
void app_file_changed(uint32_t obj)
{
    if (obj >= OBJ_SONG0 && obj < OBJ_SONG0 + NSONG) {   /* a song restored from a computer */
        song_used[obj - OBJ_SONG0] = plat_store_size(obj) == (int)sizeof set;
        if ((int)(obj - OBJ_SONG0) != set.song)
            return;
        song_load(set.song);
    } else if (obj == OBJ_SETTINGS)
        settings_load();
    else
        return;
    set_dirty = 0;
    ui.redraw = 1;
}

#ifdef PLAT_HOST
int app_expect(const char *what, int *got)
{
    if (!strcmp(what, "playing"))
        *got = sq.playing;
    else if (!strcmp(what, "step"))
        *got = sq.step;
    else if (!strcmp(what, "bar"))
        *got = sq.bar;
    else if (!strcmp(what, "bpm"))
        *got = set.bpm;
    else if (!strcmp(what, "steps")) {
        int q, r, t2;
        *got = 0;
        for (q = 0; q < NPAT; q++)
            for (r = 0; r < NP; r++)
                for (t2 = 0; t2 < NSTEP; t2++)
                    *got += (set.vel[q][r][t2] & 127) != 0;
    } else if (!strcmp(what, "song"))
        *got = set.song;
    else if (!strcmp(what, "dropkind"))
        *got = sq.build_bar >= 0 ? sq.drop_kind : -1;
    else if (!strcmp(what, "used"))
        *got = song_used[set.song];
    else if (!strcmp(what, "queued"))
        *got = sq.queued;
    else if (!strcmp(what, "pattern"))
        *got = sq.pat;
    else if (!strcmp(what, "auto"))
        *got = set.autom;
    else if (!strcmp(what, "sect"))
        *got = sq.sect;
    else if (!strcmp(what, "part"))
        *got = ui.part;
    else if (!strcmp(what, "page"))
        *got = ui.page;
    else if (!strcmp(what, "mutes"))
        *got = set.mutes;
    else if (!strcmp(what, "dirty"))
        *got = set_dirty;
    else if (!strcmp(what, "root"))
        *got = set.root;
    else if (!strcmp(what, "kickstop"))
        *got = kick_stop;
    else if (!strcmp(what, "perf"))
        *got = perf_held;
    else if (!strcmp(what, "build"))
        *got = sq.build_bar;
    else if (!strcmp(what, "model"))
        *got = set.part[ui.part].model;
    else if (!strcmp(what, "ext"))
        *got = sq.ext;
    else if (!strncmp(what, "s", 1) && what[1] >= '0' && what[1] <= '9')
        *got = set.vel[sq.pat][ui.part][atoi(what + 1) % NSTEP] & 127;
    else
        return 0;
    return 1;
}
#endif

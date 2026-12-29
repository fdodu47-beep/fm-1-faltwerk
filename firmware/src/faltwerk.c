/* SPDX-License-Identifier: GPL-3.0-only */
/* Faltwerk: West Coast synthesis for the M-VAVE FM-1, in the manner of a portable "easel" instrument: a complex
 * oscillator with a wavefolder, a low pass gate with a vactrol's soul, a pulser, a five-step sequential voltage source
 * and a source of uncertainty, patched together. Unofficial: not affiliated with, endorsed by or connected to Buchla,
 * Buchla USA or M-VAVE.
 *
 *   COMPLEX OSC    the principal oscillator morphs SINE > TRIANGLE > SQUARE into a WAVEFOLDER (TIMBRE: the folds,
 *                  SYMMETRY: their offset); the MODULATION oscillator (sine, saw, square; in a ratio to the principal
 *                  or free) modulates its frequency through zero (FM), its amplitude (AM) and its timbre
 *   LOW PASS GATE  a 2-pole low pass and a VCA in one, opened by a vactrol: quick to open, slow and lazy to close.
 *                  Struck by the pulser or a key it rings like a bongo. LP, COMBO or VCA; STRIKE, OFFSET, RESPONSE,
 *                  RESONANCE
 *   ENVELOPE       attack, decay; TRANSIENT, SUSTAIN (holds while a key is down) or CYCLE (a slow oscillator)
 *   PULSER         pulses at a division of the tempo (or a MIDI clock): each strikes the gate, starts the envelope,
 *                  steps the sequencer and draws a new random value
 *   SEQUENCER      five steps (a sequential voltage source), length 1..5
 *   RANDOM         a stepped random value (new on each pulse) and a smooth one gliding after it
 *   PATCHBAY       8 cables from 9 OUT jacks to 20 IN jacks (10 the voice's, 10 the effects'), each through an attenuverter
 *   EFFECTS        drive, chorus, a delay in the tempo, reverb (kit_fx.h); a part of the kit, off in every factory kit
 *
 * The panel:
 *   EDIT LFO ENV ARP SEQ HOME GLO  pages OSC, MOD, LPG, ENVELOPE, SEQUENCER, PATCHBAY, GLOBAL (ALGORITHM steps too)
 *   FX                             DELAY, again: CHORUS, REVERB, DRIVE
 *   KNOB 1..4                      the page's four controls; SEL its switch (pitch quantize, mod mode, gate mode,
 *                                  envelope mode; DELAY: ping pong; PATCHBAY: pulls the cable)
 *   PLAY                           runs the pulser (our tempo or a MIDI clock's)       REC  one pulse by hand
 *   SELECT                         the step (SEQUENCER) or the cable (PATCHBAY)        PRESETS  the kit 1..64
 *   SAVE                           the kit into its slot                               OCT- OCT+  the keys' octave
 *   keys                           play: pitch, a strike and the envelope (held: SUSTAIN holds)
 *   GLO                            MIDI channel, SYNC, tempo, SPEAKER (off: USB audio plays on); REC there = tap tempo
 *   MIDI                           notes with velocity, pitch bend, CC 7; a MIDI clock runs the pulser; a CC for every
 *                                  control (faltwerk_edit.h)
 *   the editor                     web/editor.html, over USB: everything above on one page (faltwerk_edit.h, kit_edit.h)
 *
 * Built on Dinghy (zvenson), Felucca's platform (Leo Kuroshita, Hugelton Instruments) as SLOOP (isod89) carries it,
 * as Pochwerk and Unterwerk are. The chip's rules: integers only (docs/RULES.md). */
#define APP_NAME "FALTWERK"
/* the name the computer shows, and a product id of its own (pid.codes' test range, 1209:0001..0010; Pochwerk has 000A):
 * Windows keeps the name it first saw for an id, and other FM-1 firmwares share 0001 */
#if BOARD_SMK37
#define FELUCCA_USB_NAME u"Faltwerk SMK-37"
#else
#define FELUCCA_USB_NAME u"Faltwerk FM-1"
#endif
#define FELUCCA_USB_PID 0x000C                 /* (000F was "WESTCOAST FM-1", its name until Faltwerk) */
#include <stdint.h>
static void app_idle(void);
static void clock_rt(uint32_t st);
#define LCD_IDLE app_idle
#define MIDI_RT_HOOK(st) clock_rt(st)
#define LCD_MIRROR 1
#include "platform.c"
#include "faltwerk_tables.h"
#include "faltwerk_font.h"                          /* FONT_M (24 px), FONT_B (32 px), bold */

/* ================================================================ the parameters */
enum {
    P_PITCH, P_WAVE, P_TIMBRE, P_SYMM,                  /* page OSC */
    P_MODFREQ, P_FM, P_AM, P_MODTIMB,                   /* page MOD */
    P_STRIKE, P_OFFSET, P_RESP, P_RESO,                 /* page LPG */
    P_ATK, P_DEC, P_ENVLPG, P_ENVTIMB,                  /* page ENVELOPE */
    P_MODMODE, P_LPGMODE, P_ENVMODE, P_PDIV, P_SEQLEN, P_QUANT,
    NP
};
enum { K_NUM, K_BIP, K_NOTE, K_TIME, K_SW, K_WAVE, K_RATIO, K_RESP };
static const char *const L_MODMODE[6] = {"RATIO SINE", "RATIO SAW", "RATIO SQR", "FREE SINE", "FREE SAW", "FREE SQR"};
static const char *const L_LPG[3] = {"LP", "COMBO", "VCA"};
static const char *const L_ENV[3] = {"TRANSIENT", "SUSTAIN", "CYCLE"};
static const char *const L_PDIV[8] = {"1/32", "1/16T", "1/16", "1/8T", "1/8", "1/4", "1/2", "1/1"};
static const char *const L_QUANT[2] = {"FREE", "SEMITONES"};
static const uint8_t PDIV_TICKS[8] = {3, 4, 6, 8, 12, 24, 48, 96};
static const char *const L_RATIO[16] = {"1/4", "1/3", "1/2", "2/3", "1/1", "5/4", "4/3", "3/2",
                                        "2/1", "5/2", "3/1", "7/2", "4/1", "5/1", "6/1", "8/1"};
static const uint16_t RATIO_Q12[16] = {1024, 1365, 2048, 2731, 4096, 5120, 5461, 6144,
                                       8192, 10240, 12288, 14336, 16384, 20480, 24576, 32768};
static const struct { const char *name; uint8_t lo, hi, kind; const char *const *lab; } PM[NP] = {
    {"PITCH", 0, 127, K_NOTE, 0}, {"WAVE", 0, 127, K_WAVE, 0}, {"TIMBRE", 0, 127, K_NUM, 0},
    {"SYMMETRY", 0, 127, K_BIP, 0},
    {"MOD FREQ", 0, 127, K_RATIO, 0}, {"FM INDEX", 0, 127, K_NUM, 0}, {"AM DEPTH", 0, 127, K_NUM, 0},
    {"MOD>TIMBRE", 0, 127, K_NUM, 0},
    {"STRIKE", 0, 127, K_NUM, 0}, {"OFFSET", 0, 127, K_NUM, 0}, {"RESPONSE", 0, 127, K_RESP, 0},
    {"RESONANCE", 0, 127, K_NUM, 0},
    {"ATTACK", 0, 127, K_TIME, 0}, {"DECAY", 0, 127, K_TIME, 0}, {"ENV>LPG", 0, 127, K_NUM, 0},
    {"ENV>TIMBRE", 0, 127, K_BIP, 0},
    {"MOD", 0, 5, K_SW, L_MODMODE}, {"GATE", 0, 2, K_SW, L_LPG}, {"ENVELOPE", 0, 2, K_SW, L_ENV},
    {"PULSE", 0, 7, K_SW, L_PDIV}, {"LENGTH", 1, 5, K_NUM, 0}, {"PITCH QUANT", 0, 1, K_SW, L_QUANT},
};

/* the patchbay: up to 8 cables from an OUT jack to an IN jack through an attenuverter (-64..63); cables to one IN add */
enum { S_ENV, S_PULSE, S_SEQ, S_RAND, S_SMOOTH, S_MOD, S_KEYS, S_VELO, S_LPG, NSRC };
enum { D_PITCH, D_WAVE, D_TIMBRE, D_SYMM, D_MODFREQ, D_FM, D_AM, D_LPG, D_DECAY, D_RESP,
       D_XFB, D_XTONE, D_XDMIX, D_XRATE, D_XDEPTH, D_XCMIX, D_XSIZE, D_XDAMP, D_XRMIX, D_XDRIVE, NDST };   /* D_XFB..: the effects' knobs */
#define D_VOICE ((uint32_t)D_XFB)               /* the IN jacks before it are the voice's */
static const char *const SRC_NAME[NSRC] = {"ENVELOPE", "PULSE", "SEQUENCE", "RANDOM", "SMOOTH", "MOD OSC", "KEYS",
                                           "VELOCITY", "LPG"};
static const char *const DST_NAME[NDST] = {"PITCH", "WAVE", "TIMBRE", "SYMMETRY", "MOD FREQ", "FM INDEX", "AM DEPTH",
                                           "LPG", "DECAY", "RESPONSE", "DLY FB", "DLY TONE", "DLY MIX", "CHO RATE",
                                           "CHO DEPTH", "CHO MIX", "REV SIZE", "REV DAMP", "REV MIX", "DRIVE"};
#define NCAB 8u
typedef struct { uint8_t src, dst; int8_t amt; uint8_t fx; } cable_t;   /* src, dst: 1 + the jack, 0 = not plugged; fx: below */
#define CAB(a, b, n) {1 + (a), 1 + (b), (n), 0}

#define NKIT 64u
#define KIT_VER 1u
/* the effects' settings (kit_fx.h) live in what were spare bytes: 0..7 with the cables, 8..10 (the reverb) in fx2, 11 (DRIVE)
 * in fx3, each XOR its default: every kit saved before, and every factory kit, has 0 there = no effect. 0.3 still reads a kit saved now (it plays it dry) */
typedef struct { uint8_t ver, fx3; uint8_t p[NP]; int8_t step[5]; uint8_t fx2[3]; cable_t cab[NCAB]; } kit_t;
#define B(x) (64 + (x))
#define ST(n) (2 * (n))                          /* a step n semitones up, through TUNED */
#define TUNED CAB(S_SEQ, D_PITCH, 43)
#define RT(i) ((i) * 8 + 4)                     /* MOD FREQ at ratio i (RATIO modes) */
static const char *const KIT_NAME[NKIT] = {"BONGO", "WEST LEAD", "FOLDED BASS", "GAMELAN",
                                           "UNCERTAINTY", "CYCLE DRONE", "BELL FM", "AM SWARM",
                                           "DEEP KICK", "WOOD KICK", "CONGA", "WOODBLOCK",
                                           "CLAVE", "TOM RUN", "LOG DRUM", "TIN DRUM",
                                           "COWBELL", "METAL HAT", "FM SNARE", "TABLA",
                                           "BONGO TRIPLET", "RANDOM BONGOS", "RATTLE", "SLIT DRUM",
                                           "SUB PLUCK", "FOLD ACID", "RUBBER BASS", "FM BASS",
                                           "GROWL", "OCTAVE BASS", "SQUARE BASS", "DUB BASS",
                                           "KALIMBA", "MARIMBA", "MUSIC BOX", "PENTA PLUCK",
                                           "MINOR ARP", "HARP", "GLASS", "KOTO",
                                           "TEMPLE BELL", "TUBULAR", "GONG", "TOY PIANO",
                                           "CHIMES", "BROKEN BELL", "SINE LEAD", "FOLD LEAD",
                                           "VIBRATO LEAD", "REED", "BRASS FOLD", "ORGAN",
                                           "FOLD DRONE", "BREATHING", "THROAT", "DEEP SEA",
                                           "SELF PLAYING", "RANDOM WALK", "WATER DROPS", "BIRDS",
                                           "LASER", "RADIO", "ROBOT TALK", "CHAOS"};
static const kit_t KIT0[NKIT] = {
    /* OSC pitch wave timbre symm | MOD freq fm am >timb | LPG strike offset resp reso | ENV atk dec >lpg >timb |
     * modmode gate env pulse length quant */
    {KIT_VER, 0, {50, 10, 20, B(0),   RT(4), 0, 0, 0,     110, 0, 40, 60,    0, 50, 0, B(0),     0, 1, 0, 4, 5, 1},
     {0, 24, 40, -16, 56}, {0}, {CAB(S_SEQ, D_PITCH, 20), CAB(S_RAND, D_TIMBRE, 20)}},
    {KIT_VER, 0, {60, 0, 40, B(0),    RT(8), 20, 0, 20,   40, 0, 70, 30,     10, 70, 90, B(30),  0, 1, 1, 4, 5, 1},
     {0, 0, 0, 0, 0}, {0}, {CAB(S_ENV, D_FM, 20), CAB(S_VELO, D_TIMBRE, 16)}},
    {KIT_VER, 0, {36, 20, 70, B(10),  RT(2), 0, 0, 50,    100, 10, 55, 40,   0, 45, 0, B(40),    0, 1, 0, 2, 4, 1},
     {0, 32, -21, 11}, {0}, {CAB(S_SEQ, D_PITCH, 30), CAB(S_RAND, D_SYMM, 20)}},
    {KIT_VER, 0, {62, 0, 10, B(0),    RT(11), 50, 0, 0,   120, 0, 95, 20,    0, 80, 0, B(0),     0, 1, 0, 4, 5, 1},
     {0, 16, 40, 24, -24}, {0}, {CAB(S_SEQ, D_PITCH, 22), CAB(S_ENV, D_FM, 30)}},
    {KIT_VER, 0, {55, 40, 50, B(0),   RT(7), 15, 0, 20,   100, 0, 45, 50,    0, 40, 0, B(20),    0, 1, 0, 2, 5, 1},
     {0, 0, 0, 0, 0}, {0}, {CAB(S_RAND, D_PITCH, 20), CAB(S_SMOOTH, D_TIMBRE, 40), CAB(S_RAND, D_DECAY, 30)}},
    {KIT_VER, 0, {43, 30, 40, B(0),   20, 10, 30, 30,     0, 60, 100, 30,    70, 90, 40, B(30),  3, 0, 2, 6, 3, 1},
     {0, 21, -11}, {0}, {CAB(S_SMOOTH, D_TIMBRE, 40), CAB(S_SMOOTH, D_MODFREQ, 10), CAB(S_SEQ, D_PITCH, 12)}},
    {KIT_VER, 0, {67, 0, 0, B(0),     RT(9), 70, 0, 0,    120, 0, 110, 10,   0, 100, 0, B(0),    0, 1, 0, 5, 5, 1},
     {0, 21, 37, 8, 53}, {0}, {CAB(S_ENV, D_FM, 40), CAB(S_SEQ, D_PITCH, 22)}},
    {KIT_VER, 0, {48, 60, 30, B(-20), 70, 0, 100, 10,     60, 30, 80, 40,    20, 60, 40, B(0),   4, 1, 0, 3, 5, 1},
     {0, 16, 32, 8, -24}, {0}, {CAB(S_SMOOTH, D_MODFREQ, 30), CAB(S_SEQ, D_PITCH, 15)}},
    /* 9 DEEP KICK */
    {KIT_VER, 0, {31, 0, 6, B(0),   RT(4), 0, 0, 0,   127, 0, 56, 20,   0, 44, 0, B(0),   0, 1, 0, 5, 4, 0},
     {0, 0, 0, 0, 0}, {0}, {CAB(S_ENV, D_PITCH, 34)}},
    /* 10 WOOD KICK */
    {KIT_VER, 0, {33, 40, 24, B(0),   RT(9), 20, 0, 0,   120, 0, 44, 40,   0, 34, 0, B(20),   0, 1, 0, 4, 5, 0},
     {0, 0, ST(5), 0, ST(-2)}, {0}, {CAB(S_ENV, D_PITCH, 44), TUNED}},
    /* 11 CONGA */
    {KIT_VER, 0, {53, 0, 12, B(0),   RT(7), 12, 0, 0,   115, 0, 44, 66,   0, 36, 0, B(10),   0, 1, 0, 2, 5, 0},
     {0, 0, ST(5), ST(-3), 0}, {0}, {TUNED, CAB(S_ENV, D_PITCH, 6), CAB(S_RAND, D_RESP, 14)}},
    /* 12 WOODBLOCK */
    {KIT_VER, 0, {77, 30, 30, B(0),   RT(9), 34, 0, 0,   110, 0, 16, 70,   0, 24, 0, B(0),   0, 1, 0, 2, 5, 1},
     {0, ST(-5), 0, 0, ST(-9)}, {0}, {TUNED, CAB(S_RAND, D_RESP, 24)}},
    /* 13 CLAVE */
    {KIT_VER, 0, {84, 0, 0, B(0),   RT(5), 16, 0, 0,   127, 0, 22, 80,   0, 20, 0, B(0),   0, 1, 0, 3, 3, 1},
     {0, 0, ST(-7)}, {0}, {TUNED}},
    /* 14 TOM RUN */
    {KIT_VER, 0, {45, 10, 16, B(0),   RT(4), 0, 0, 0,   120, 0, 62, 40,   0, 52, 0, B(16),   0, 1, 0, 2, 5, 0},
     {ST(12), ST(7), ST(3), 0, ST(-5)}, {0}, {TUNED, CAB(S_ENV, D_PITCH, 12)}},
    /* 15 LOG DRUM */
    {KIT_VER, 0, {48, 64, 14, B(0),   RT(8), 18, 0, 0,   118, 0, 50, 72,   0, 40, 0, B(0),   0, 1, 0, 4, 5, 1},
     {0, ST(7), ST(3), ST(10), ST(-2)}, {0}, {TUNED, CAB(S_LPG, D_FM, 16)}},
    /* 16 TIN DRUM */
    {KIT_VER, 0, {57, 20, 50, B(18),   RT(11), 60, 0, 20,   110, 0, 36, 50,   0, 42, 0, B(-10),   0, 1, 0, 2, 4, 1},
     {0, ST(3), ST(-4), ST(7)}, {0}, {TUNED, CAB(S_ENV, D_FM, 30)}},
    /* 17 COWBELL */
    {KIT_VER, 0, {73, 127, 0, B(0),   RT(7), 40, 0, 0,   105, 0, 46, 50,   0, 40, 0, B(0),   0, 1, 0, 4, 4, 1},
     {0, 0, 0, ST(2)}, {0}, {TUNED, CAB(S_RAND, D_RESP, 12)}},
    /* 18 METAL HAT */
    {KIT_VER, 0, {100, 127, 60, B(20),   118, 127, 40, 60,   90, 0, 14, 0,   0, 30, 0, B(0),   4, 2, 0, 2, 4, 0},
     {-30, -30, 50, -30}, {0}, {CAB(S_SEQ, D_RESP, 40), CAB(S_RAND, D_RESP, 16)}},
    /* 19 FM SNARE */
    {KIT_VER, 0, {55, 60, 50, B(0),   110, 110, 0, 50,   118, 0, 40, 10,   0, 46, 0, B(0),   4, 1, 0, 5, 2, 0},
     {0, ST(5)}, {0}, {CAB(S_ENV, D_PITCH, 14), CAB(S_RAND, D_MODFREQ, 4)}},
    /* 20 TABLA */
    {KIT_VER, 0, {52, 0, 20, B(0),   RT(7), 10, 0, 0,   118, 0, 58, 84,   0, 44, 0, B(24),   0, 1, 0, 2, 5, 0},
     {0, ST(7), 0, ST(12), ST(-5)}, {0}, {TUNED, CAB(S_ENV, D_PITCH, -7), CAB(S_SEQ, D_RESP, -30)}},
    /* 21 BONGO TRIPLET */
    {KIT_VER, 0, {60, 6, 18, B(0),   RT(4), 0, 0, 0,   116, 0, 34, 64,   0, 40, 0, B(12),   0, 1, 0, 3, 3, 1},
     {0, ST(5), ST(-4)}, {0}, {TUNED, CAB(S_RAND, D_TIMBRE, 14)}},
    /* 22 RANDOM BONGOS */
    {KIT_VER, 0, {57, 10, 16, B(0),   RT(8), 10, 0, 0,   118, 0, 38, 62,   0, 40, 0, B(10),   0, 1, 0, 2, 5, 1},
     {0, 0, 0, 0, 0}, {0}, {CAB(S_RAND, D_PITCH, 16), CAB(S_RAND, D_RESP, 24), CAB(S_SMOOTH, D_TIMBRE, 20)}},
    /* 23 RATTLE */
    {KIT_VER, 0, {90, 100, 90, B(-20),   100, 100, 60, 80,   80, 0, 8, 0,   0, 20, 0, B(0),   5, 2, 0, 0, 5, 0},
     {-40, 0, 40, -20, 60}, {0}, {CAB(S_SEQ, D_RESP, 20), CAB(S_RAND, D_PITCH, 10)}},
    /* 24 SLIT DRUM */
    {KIT_VER, 0, {50, 50, 28, B(8),   RT(6), 24, 0, 0,   118, 0, 66, 70,   0, 50, 0, B(0),   0, 1, 0, 4, 5, 1},
     {0, ST(5), ST(9), ST(2), ST(-3)}, {0}, {TUNED, CAB(S_LPG, D_TIMBRE, 14)}},
    /* 25 SUB PLUCK */
    {KIT_VER, 0, {31, 0, 8, B(0),   RT(4), 0, 0, 0,   118, 0, 70, 20,   0, 56, 0, B(14),   0, 1, 0, 4, 5, 1},
     {0, 0, ST(3), 0, ST(-2)}, {0}, {TUNED}},
    /* 26 FOLD ACID */
    {KIT_VER, 0, {33, 70, 30, B(0),   RT(4), 0, 0, 0,   110, 0, 48, 110,   0, 52, 0, B(44),   0, 1, 0, 2, 5, 1},
     {0, ST(12), 0, ST(3), ST(10)}, {0}, {TUNED, CAB(S_SMOOTH, D_TIMBRE, 24)}},
    /* 27 RUBBER BASS */
    {KIT_VER, 0, {36, 30, 20, B(12),   RT(2), 0, 0, 30,   114, 0, 58, 80,   0, 50, 0, B(24),   0, 1, 0, 4, 5, 1},
     {0, ST(7), ST(10), ST(5), ST(3)}, {0}, {TUNED, CAB(S_ENV, D_SYMM, 20)}},
    /* 28 FM BASS */
    {KIT_VER, 0, {36, 0, 0, B(0),   RT(4), 30, 0, 0,   118, 0, 62, 20,   0, 48, 0, B(0),   0, 1, 0, 2, 5, 1},
     {0, 0, ST(12), ST(-2), ST(7)}, {0}, {TUNED, CAB(S_ENV, D_FM, 44)}},
    /* 29 GROWL */
    {KIT_VER, 0, {33, 80, 50, B(0),   34, 0, 0, 80,   60, 0, 70, 50,   10, 80, 100, B(10),   3, 1, 1, 5, 4, 1},
     {0, ST(3), ST(-2), ST(5)}, {0}, {TUNED, CAB(S_SMOOTH, D_MODFREQ, 10)}},
    /* 30 OCTAVE BASS */
    {KIT_VER, 0, {33, 90, 16, B(0),   RT(4), 0, 0, 0,   115, 0, 50, 40,   0, 44, 0, B(24),   0, 1, 0, 2, 4, 1},
     {0, ST(12), 0, ST(12)}, {0}, {TUNED, CAB(S_RAND, D_TIMBRE, 10)}},
    /* 31 SQUARE BASS */
    {KIT_VER, 0, {36, 127, 0, B(0),   RT(4), 0, 0, 0,   108, 0, 60, 60,   0, 50, 0, B(0),   0, 1, 0, 4, 5, 1},
     {0, 0, ST(-5), ST(-2), ST(3)}, {0}, {TUNED}},
    /* 32 DUB BASS */
    {KIT_VER, 0, {31, 14, 10, B(0),   RT(2), 0, 0, 14,   100, 0, 92, 16,   0, 70, 0, B(12),   0, 1, 0, 5, 5, 1},
     {0, ST(3), 0, ST(-5), ST(5)}, {0}, {TUNED, CAB(S_SMOOTH, D_TIMBRE, 10)}},
    /* 33 KALIMBA */
    {KIT_VER, 0, {69, 0, 6, B(0),   RT(13), 14, 0, 0,   112, 0, 72, 40,   0, 34, 0, B(0),   0, 1, 0, 2, 5, 1},
     {0, ST(7), ST(3), ST(12), ST(10)}, {0}, {TUNED, CAB(S_ENV, D_FM, 20)}},
    /* 34 MARIMBA */
    {KIT_VER, 0, {60, 0, 0, B(0),   RT(12), 10, 0, 0,   118, 0, 64, 30,   0, 28, 0, B(0),   0, 1, 0, 4, 5, 1},
     {0, ST(4), ST(7), ST(9), ST(12)}, {0}, {TUNED, CAB(S_ENV, D_FM, 26)}},
    /* 35 MUSIC BOX */
    {KIT_VER, 0, {81, 0, 0, B(0),   RT(15), 12, 0, 0,   104, 0, 92, 10,   0, 50, 0, B(0),   0, 1, 0, 4, 5, 1},
     {ST(7), ST(4), ST(0), ST(2), ST(-5)}, {0}, {TUNED, CAB(S_ENV, D_FM, 12)}},
    /* 36 PENTA PLUCK */
    {KIT_VER, 0, {57, 60, 24, B(0),   RT(4), 0, 0, 0,   112, 0, 62, 50,   0, 50, 0, B(24),   0, 1, 0, 2, 5, 1},
     {0, ST(3), ST(7), ST(10), ST(12)}, {0}, {TUNED, CAB(S_RAND, D_TIMBRE, 14)}},
    /* 37 MINOR ARP */
    {KIT_VER, 0, {57, 110, 20, B(0),   RT(4), 0, 0, 0,   110, 0, 56, 60,   0, 46, 0, B(20),   0, 1, 0, 1, 4, 1},
     {0, ST(3), ST(7), ST(12)}, {0}, {TUNED, CAB(S_SMOOTH, D_WAVE, 30)}},
    /* 38 HARP */
    {KIT_VER, 0, {64, 40, 10, B(0),   RT(8), 0, 0, 12,   108, 0, 96, 24,   0, 60, 0, B(14),   0, 1, 0, 3, 5, 1},
     {ST(-7), 0, ST(5), ST(9), ST(12)}, {0}, {TUNED}},
    /* 39 GLASS */
    {KIT_VER, 0, {76, 0, 0, B(0),   RT(11), 24, 0, 0,   98, 0, 104, 0,   0, 88, 0, B(0),   0, 1, 0, 4, 5, 1},
     {0, ST(7), ST(2), ST(11), ST(4)}, {0}, {TUNED, CAB(S_ENV, D_FM, 16)}},
    /* 40 KOTO */
    {KIT_VER, 0, {62, 64, 40, B(14),   RT(8), 0, 0, 0,   118, 0, 70, 30,   0, 38, 0, B(30),   0, 1, 0, 4, 5, 0},
     {0, ST(1), ST(5), ST(7), ST(8)}, {0}, {TUNED, CAB(S_ENV, D_PITCH, 2)}},
    /* 41 TEMPLE BELL */
    {KIT_VER, 0, {50, 0, 0, B(0),   RT(11), 60, 0, 0,   118, 0, 122, 10,   0, 110, 0, B(0),   0, 1, 0, 7, 3, 1},
     {0, ST(-5), ST(3)}, {0}, {TUNED, CAB(S_ENV, D_FM, 34)}},
    /* 42 TUBULAR */
    {KIT_VER, 0, {60, 0, 0, B(0),   RT(9), 44, 0, 0,   116, 0, 112, 10,   0, 100, 0, B(0),   0, 1, 0, 5, 5, 1},
     {0, ST(-3), ST(-5), ST(-8), ST(4)}, {0}, {TUNED, CAB(S_ENV, D_FM, 24)}},
    /* 43 GONG */
    {KIT_VER, 0, {38, 20, 30, B(0),   RT(5), 80, 0, 20,   110, 0, 127, 10,   0, 116, 0, B(10),   0, 1, 0, 7, 2, 1},
     {0, ST(-2)}, {0}, {TUNED, CAB(S_LPG, D_FM, 30), CAB(S_SMOOTH, D_TIMBRE, 14)}},
    /* 44 TOY PIANO */
    {KIT_VER, 0, {72, 0, 8, B(0),   RT(11), 34, 0, 0,   118, 0, 60, 30,   0, 48, 0, B(0),   0, 1, 0, 4, 5, 1},
     {0, ST(4), ST(5), ST(7), ST(-1)}, {0}, {TUNED, CAB(S_ENV, D_FM, 24)}},
    /* 45 CHIMES */
    {KIT_VER, 0, {84, 0, 0, B(0),   RT(9), 30, 0, 0,   100, 0, 100, 0,   0, 84, 0, B(0),   0, 1, 0, 2, 5, 1},
     {0, ST(3), ST(7), ST(10), ST(14)}, {0}, {CAB(S_RAND, D_PITCH, 14), CAB(S_RAND, D_RESP, 18), CAB(S_ENV, D_FM, 14)}},
    /* 46 BROKEN BELL */
    {KIT_VER, 0, {58, 0, 20, B(0),   92, 60, 20, 10,   114, 0, 100, 20,   0, 90, 0, B(0),   3, 1, 0, 4, 5, 1},
     {0, ST(6), ST(-1), ST(8), ST(3)}, {0}, {TUNED, CAB(S_RAND, D_MODFREQ, 14), CAB(S_ENV, D_FM, 30)}},
    /* 47 SINE LEAD */
    {KIT_VER, 0, {60, 0, 8, B(0),   30, 0, 0, 0,   30, 0, 60, 10,   30, 76, 110, B(8),   3, 2, 1, 4, 5, 1},
     {0, ST(5), ST(7), ST(3), ST(10)}, {0}, {TUNED}},
    /* 48 FOLD LEAD */
    {KIT_VER, 0, {57, 0, 50, B(0),   RT(8), 0, 0, 14,   60, 0, 64, 40,   14, 74, 110, B(40),   0, 1, 1, 4, 5, 1},
     {0, ST(7), ST(10), ST(12), ST(5)}, {0}, {TUNED, CAB(S_VELO, D_TIMBRE, 10)}},
    /* 49 VIBRATO LEAD */
    {KIT_VER, 0, {60, 50, 24, B(0),   30, 2, 0, 10,   50, 0, 66, 40,   24, 80, 110, B(16),   3, 1, 1, 5, 5, 1},
     {0, ST(3), ST(5), ST(-2), ST(7)}, {0}, {TUNED, CAB(S_SMOOTH, D_TIMBRE, 12)}},
    /* 50 REED */
    {KIT_VER, 0, {57, 90, 34, B(26),   RT(4), 0, 0, 30,   30, 0, 56, 50,   36, 70, 104, B(12),   0, 1, 1, 4, 5, 1},
     {0, ST(2), ST(3), ST(7), ST(5)}, {0}, {TUNED, CAB(S_ENV, D_SYMM, -14)}},
    /* 51 BRASS FOLD */
    {KIT_VER, 0, {48, 64, 10, B(0),   RT(4), 20, 0, 0,   20, 0, 60, 30,   52, 78, 112, B(44),   1, 1, 1, 5, 4, 1},
     {0, ST(5), ST(3), ST(-2)}, {0}, {TUNED, CAB(S_ENV, D_FM, 12)}},
    /* 52 ORGAN */
    {KIT_VER, 0, {60, 0, 34, B(0),   RT(8), 0, 0, 0,   30, 0, 40, 0,   6, 60, 110, B(0),   0, 2, 1, 4, 5, 1},
     {0, ST(4), ST(7), ST(4), ST(12)}, {0}, {TUNED}},
    /* 53 FOLD DRONE */
    {KIT_VER, 0, {36, 30, 60, B(0),   6, 0, 0, 40,   0, 80, 90, 40,   90, 100, 20, B(20),   3, 1, 2, 6, 3, 1},
     {0, ST(7), ST(-5)}, {0}, {TUNED, CAB(S_SMOOTH, D_SYMM, 40), CAB(S_MOD, D_SYMM, 20)}},
    /* 54 BREATHING */
    {KIT_VER, 0, {45, 20, 20, B(0),   RT(7), 10, 0, 20,   0, 14, 100, 30,   100, 104, 100, B(40),   0, 1, 2, 7, 5, 1},
     {0, ST(3), ST(7), ST(-2), ST(5)}, {0}, {TUNED, CAB(S_ENV, D_FM, 12)}},
    /* 55 THROAT */
    {KIT_VER, 0, {38, 70, 70, B(20),   24, 0, 0, 60,   0, 76, 80, 100,   60, 90, 20, B(0),   3, 1, 2, 6, 4, 1},
     {0, 0, ST(-2), ST(3)}, {0}, {TUNED, CAB(S_SMOOTH, D_SYMM, 50), CAB(S_ENV, D_LPG, -20)}},
    /* 56 DEEP SEA */
    {KIT_VER, 0, {29, 0, 20, B(0),   14, 20, 60, 20,   0, 50, 110, 60,   96, 108, 40, B(30),   3, 1, 2, 7, 5, 1},
     {0, ST(5), ST(-2), ST(3), ST(7)}, {0}, {TUNED, CAB(S_SMOOTH, D_MODFREQ, 8), CAB(S_SMOOTH, D_LPG, 20)}},
    /* 57 SELF PLAYING */
    {KIT_VER, 0, {57, 10, 20, B(0),   RT(9), 16, 0, 10,   104, 0, 84, 36,   0, 70, 0, B(0),   0, 1, 0, 4, 5, 1},
     {0, 20, -16, 40, 8}, {0}, {CAB(S_RAND, D_PITCH, 18), CAB(S_SMOOTH, D_FM, 40), CAB(S_RAND, D_RESP, 40), CAB(S_SMOOTH, D_TIMBRE, 40), CAB(S_SEQ, D_SYMM, 24)}},
    /* 58 RANDOM WALK */
    {KIT_VER, 0, {48, 80, 20, B(0),   RT(4), 0, 0, 20,   108, 0, 54, 60,   0, 46, 0, B(20),   0, 1, 0, 2, 5, 1},
     {0, 0, 0, 0, 0}, {0}, {CAB(S_SMOOTH, D_PITCH, 24), CAB(S_RAND, D_TIMBRE, 30), CAB(S_RAND, D_RESP, 20)}},
    /* 59 WATER DROPS */
    {KIT_VER, 0, {79, 0, 0, B(0),   RT(4), 0, 0, 0,   112, 0, 40, 60,   0, 36, 0, B(0),   0, 1, 0, 2, 5, 0},
     {0, 30, -20, 44, 10}, {0}, {CAB(S_RAND, D_PITCH, 16), CAB(S_ENV, D_PITCH, -16), CAB(S_RAND, D_RESP, 40)}},
    /* 60 BIRDS */
    {KIT_VER, 0, {91, 0, 6, B(0),   32, 0, 0, 0,   90, 0, 50, 10,   20, 56, 60, B(0),   3, 1, 0, 3, 5, 0},
     {0, 40, -30, 20, 60}, {0}, {CAB(S_RAND, D_PITCH, 12), CAB(S_MOD, D_PITCH, 5), CAB(S_ENV, D_PITCH, 10), CAB(S_RAND, D_MODFREQ, 14), CAB(S_RAND, D_DECAY, 30)}},
    /* 61 LASER */
    {KIT_VER, 0, {50, 90, 30, B(0),   RT(8), 20, 0, 0,   118, 0, 60, 50,   0, 58, 0, B(20),   0, 1, 0, 4, 4, 0},
     {0, ST(12), ST(-7), ST(5)}, {0}, {TUNED, CAB(S_ENV, D_PITCH, 63)}},
    /* 62 RADIO */
    {KIT_VER, 0, {70, 60, 60, B(0),   80, 90, 50, 40,   60, 40, 40, 30,   0, 50, 40, B(0),   4, 1, 0, 1, 5, 0},
     {-50, 30, 10, 60, -20}, {0}, {CAB(S_SMOOTH, D_PITCH, 30), CAB(S_RAND, D_MODFREQ, 40), CAB(S_SEQ, D_AM, 40)}},
    /* 63 ROBOT TALK */
    {KIT_VER, 0, {45, 100, 60, B(0),   70, 40, 0, 60,   90, 10, 60, 90,   4, 56, 60, B(-30),   4, 1, 0, 2, 5, 1},
     {-40, 20, 50, -10, 60}, {0}, {CAB(S_SEQ, D_TIMBRE, 40), CAB(S_RAND, D_SYMM, 50), CAB(S_RAND, D_MODFREQ, 16)}},
    /* 64 CHAOS */
    {KIT_VER, 0, {55, 70, 70, B(20),   86, 80, 30, 80,   110, 0, 50, 60,   0, 56, 30, B(-30),   5, 1, 0, 1, 5, 0},
     {-64, 40, 10, 63, -30}, {0}, {CAB(S_RAND, D_PITCH, 34), CAB(S_SEQ, D_MODFREQ, 40), CAB(S_RAND, D_RESP, 50), CAB(S_MOD, D_SYMM, 40), CAB(S_LPG, D_FM, 40), CAB(S_SMOOTH, D_WAVE, 50)}},
};

#define SET_VER 1u
#define F_SPK_OFF 2u                            /* set.flags: the speaker and the phones silent */
static struct { uint8_t ver, oct, ch, sync_int, tempo, slot, edited, flags; kit_t kit; } set;

/* ================================================================ the voice (the audio ISR) */
#define ONE (1 << 30)
static volatile uint8_t vp[NP];
static volatile int8_t vstep[5];
static volatile uint8_t vcab_s[NCAB], vcab_d[NCAB];
static volatile int8_t vcab_a[NCAB];
static volatile int32_t kbd_tr;                 /* the key's transpose, semitones */
static volatile uint32_t key_gate, key_vel = 100, seq_pos, snd_on, vac_ui;   /* vac_ui: the vactrol, for the screen */
enum { T_NOTE, T_PULSE, T_RESET, T_STEP };
static volatile uint8_t rq_kind[8], rq_v[8];
static volatile int8_t rq_t[8];
static volatile uint32_t rq_w;
static uint32_t rq_r;
static uint32_t php, pm, rnd = 0x2545F491u, env_stage = 3, first = 1, strike_n, pulse_n;
static int32_t env, vac, ly1, ly2, rand_v, smooth_v, hit_tr, hit_vel = 32767, last_mod;
static volatile uint32_t mute;                  /* the main loop: 1 = fade out, a flash write is coming */
static int32_t mute_g = 32767;
static uint32_t quiet;                          /* frames since something was heard */
#define QUIET_N 11025u
static uint32_t ev_ofs[4], ev_n;
static uint8_t ev_top[4];

static int32_t clampi(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }
static int32_t clampi64(int64_t v) { return v > 0x7FFFFFFF ? 0x7FFFFFFF : v < -0x7FFFFFFF ? -0x7FFFFFFF : (int32_t)v; }

static void push(uint32_t kind, uint32_t v, int32_t t)
{
    uint32_t i = rq_w % 8u;
    if (rq_w - rq_r >= 8u) return;
    rq_kind[i] = (uint8_t)kind; rq_v[i] = (uint8_t)v; rq_t[i] = (int8_t)t;
    rq_w = rq_w + 1u;
}

static void strike(void)                        /* the gate is struck, the envelope starts */
{
    strike_n = 132;                             /* 3 ms of STRIKE into the vactrol */
    env_stage = 0;
    quiet = 0; snd_on = 1;
}
static void pulse_at(uint32_t pos)              /* strike, envelope, this step, a new random value */
{
    seq_pos = pos;
    first = 0;
    rnd ^= rnd << 13; rnd ^= rnd >> 17; rnd ^= rnd << 5;
    rand_v = (int32_t)rnd >> 16;
    hit_tr = kbd_tr;
    hit_vel = 32767;
    pulse_n = 3;
    strike();
}
static void pulse(uint32_t top)                 /* the pulser: one step on */
{
    uint32_t len = vp[P_SEQLEN];
    if (len < 1u || len > 5u) len = 5;
    pulse_at((top || first) ? 0u : (seq_pos + 1u) % len);
}

static void app_tick(uint32_t tick, uint32_t ofs)
{
    uint32_t d = PDIV_TICKS[vp[P_PDIV] % 8u];
    if (tick % d || ev_n >= 4u) return;
    ev_ofs[ev_n] = ofs;
    ev_top[ev_n] = tick == 0u;
    ev_n++;
}
#define CLOCK_TICK(tick, ofs) app_tick(tick, ofs)
#include "kit_clock.h"
#include "kit_fx.h"
static uint32_t fx_get(const kit_t *k, uint32_t i)
{
    uint32_t v = i < NCAB ? k->cab[i].fx : i < X_DRIVE ? k->fx2[i - NCAB] : k->fx3;
    return (v & FX_HI[i]) ^ FX_DEF[i];          /* (FX_HI: all ones) */
}
static void fx_put(kit_t *k, uint32_t i, int32_t v)
{
    uint8_t x = (uint8_t)((uint32_t)(v < 0 ? 0 : v > FX_HI[i] ? FX_HI[i] : v) ^ FX_DEF[i]);
    if (i < NCAB) k->cab[i].fx = x; else if (i < X_DRIVE) k->fx2[i - NCAB] = x; else k->fx3 = x;
}
_Static_assert(NCAB == X_SIZE && X_DRIVE == X_SIZE + 3 && NFX == X_DRIVE + 1, "where the settings are");

static void note_in(uint32_t on, uint32_t note, uint32_t vel);
static void all_off(void) { key_gate = 0; }
#define MIDI_NOTE(on, note, vel) note_in(on, note, vel)
#define MIDI_PANIC() all_off()
static void cc_in(uint32_t n, uint32_t v);
#define MIDI_CC(n, v) cc_in(n, v)
#include "kit_midi.h"

static uint32_t note_inc(int32_t p)
{
    uint32_t n, f, a, b;
    if (p < 0) p = 0;
    if (p > 135 * 256) p = 135 * 256;
    n = (uint32_t)p >> 8; f = (uint32_t)p & 255u;
    a = NOTE_INC[n]; b = NOTE_INC[n + 1u];
    return a + ((b - a) >> 8) * f;
}
static int32_t cut_g(int32_t p)
{
    uint32_t n, f;
    int32_t a, b;
    if (p < 0) p = 0;
    if (p > 142 * 256) p = 142 * 256;
    n = (uint32_t)p >> 8; f = (uint32_t)p & 255u;
    a = CUT_G[n]; b = CUT_G[n + 1u];
    a += ((b - a) * (int32_t)f) >> 8;
    return a > 51000 ? 51000 : a;
}
static int32_t sat(int32_t x)
{
    int32_t x2, x3;
    if (x > 49152) x = 49152;
    else if (x < -49152) x = -49152;
    x2 = ((x >> 1) * (x >> 1)) >> 13;
    x3 = (x2 * (x >> 1)) >> 14;
    return x - ((x3 * 4855) >> 15);
}
static int32_t sine(uint32_t ph)                /* a full cycle over 2^32 -> -32767..32767 (Dinghy's parabola, ~0.1 %) */
{
    int32_t x = (int32_t)ph >> 16, ax = x < 0 ? -x : x, y, ay;
    y = (x * (32768 - ax)) >> 13;
    ay = y < 0 ? -y : y;
    y += ((((y * ay) >> 15) - y) * 7373) >> 15;
    return y > 32767 ? 32767 : y < -32767 ? -32767 : y;
}
static int32_t blep(uint32_t t, uint32_t dt)
{
    int32_t x;
    if (t < dt) { x = (int32_t)((t << 15) / dt); return 2 * x - ((x * x) >> 15) - 32768; }
    if (t > 65536u - dt) { x = -(int32_t)(((65536u - t) << 15) / dt); return ((x * x) >> 15) + 2 * x + 32768; }
    return 0;
}
static int32_t tri(uint32_t ph)                 /* a triangle in phase with the sine: rises through 0, peaks at a quarter */
{
    uint32_t u = (ph + 0x40000000u) >> 16;
    return u < 32768u ? (int32_t)(u * 2u) - 32768 : 98303 - (int32_t)(u * 2u);
}
static int32_t fold(int32_t v)                  /* the wavefolder: reflect into -1..1, as often as it takes */
{
    int32_t m = (v + 32768) % 131072;
    if (m < 0) m += 131072;
    return m < 65536 ? m - 32768 : 98303 - m;
}
/* the principal oscillator's wave at phase ph: SINE (0) > TRIANGLE (64) > SQUARE (127), into the folder */
static int32_t principal(uint32_t ph, uint32_t dt16, int32_t wa, int32_t wb, uint32_t wsq, int32_t gain_q12, int32_t sym)
{
    int32_t a, b;
    if (!wsq) { a = sine(ph); b = tri(ph); }
    else {
        uint32_t u = ph >> 16;                   /* the square in phase with the others: high while the sine is */
        a = tri(ph);
        b = u < 32768u ? 32767 : -32767;
        if (dt16) b += blep(u, dt16) - blep((u + 32768u) & 65535u, dt16);
    }
    a = (a * wa + b * wb) >> 15;
    return fold((int32_t)(((int64_t)a * gain_q12) >> 12) + sym);
}
static int32_t modwave(uint32_t ph, uint32_t w) /* 0 sine, 1 saw, 2 square */
{
    if (w == 0u) return sine(ph);
    if (w == 1u) return (int32_t)(ph >> 16) - 32768;
    return ph < 0x80000000u ? 32767 : -32767;
}

/* the cables to the effects: once a control step the OUT jacks add up here, the effects get the mean over a block. (A cable
 * plugged keeps the voice running, so the jacks go on in silence) */
static const uint8_t D_FX[NDST - D_XFB] = {X_FB, X_TONE, X_DMIX, X_RATE, X_DEPTH, X_CMIX, X_SIZE, X_DAMP, X_RMIX, X_DRIVE};
static int32_t fx_acc[NDST - D_XFB];
static uint32_t fx_acn, fx_pls, voice_on;
static uint32_t cab_fx(uint32_t ci) { return vcab_s[ci] - 1u < NSRC && vcab_d[ci] - 1u - D_VOICE < NDST - D_VOICE && vcab_a[ci]; }
static void fx_cables(const int32_t *src)
{
    uint32_t ci;
    for (ci = 0; ci < NCAB; ci++) {
        uint32_t cs = vcab_s[ci] - 1u, cd = vcab_d[ci] - 1u - D_VOICE;
        int32_t v;
        if (cs >= NSRC || cd >= NDST - D_VOICE) continue;
        v = cs == S_PULSE ? (fx_pls ? 32767 : 0) : src[cs];   /* (PULSE: held for 50 ms, 0.5 would be lost on them) */
        fx_acc[cd] += (v * (int32_t)vcab_a[ci]) >> 10;   /* 4 bits less: up to 16 full cables and steps fit */
    }
    if (fx_pls) fx_pls--;
    fx_acn++;
}
static void fx_mod(void)                        /* the block's mean -> fx_in, knob steps in Q8 (a full cable: all of the knob's way) */
{
    uint32_t i, on = 0;
    for (i = 0; i < NCAB; i++) if (cab_fx(i)) on |= 1u << D_FX[vcab_d[i] - 1u - D_VOICE];
    for (i = 0; i < NDST - D_VOICE; i++) {
        fx_in[D_FX[i]] = fx_acn ? clampi(fx_acc[i] / (int32_t)fx_acn, -2048, 2048) * FX_HI[D_FX[i]] / 8 : 0;
        fx_acc[i] = 0;
    }
    fx_acn = 0;
    fx_on = on;
}

#include "kit_scope.h"
#define SUB 8u
static void app_audio(int32_t *out, uint32_t n)
{
    uint32_t i, j, e, fxc = 0;
    int32_t bend, mvol, peak = 0;
    ev_n = 0;
    clock_audio(n);
    while (rq_r != rq_w) {
        uint32_t q = rq_r % 8u;
        switch (rq_kind[q]) {
        case T_NOTE: hit_tr = rq_t[q]; hit_vel = (int32_t)rq_v[q] * 258; strike(); break;
        case T_PULSE: pulse(0); break;
        case T_RESET: first = 1; break;
        case T_STEP: pulse_at(rq_v[q] % 5u); break;
        }
        rq_r++;
    }
    for (i = 0; i < NCAB; i++) fxc |= cab_fx(i);
    bend = bend_q12() >> 4;
    mvol = midi_vol_q15();
    for (i = 0, e = 0; i < n; i += SUB) {
        int32_t src[NSRC], acc[D_VOICE] = {0}, p, ctl, g, k, wv, wa, wb, gain, sym, fm, am, mt, mfp, amt;
        uint32_t ci, pinc, minc, mw, lpgm, wsq, mode, used = 0, dec, resp;
        while (e < ev_n && ev_ofs[e] < i + SUB) { pulse(ev_top[e]); e++; }
        mode = vp[P_ENVMODE];
        for (ci = 0; ci < NCAB; ci++) if (vcab_s[ci] && vcab_d[ci]) used = 1;
        if (env_stage == 3u && mode == 2u) env_stage = 0;   /* CYCLE runs by itself */
        if (env_stage == 3u && !vac && !strike_n && !vp[P_OFFSET] && !used && vp[P_LPGMODE] != 0u) {   /* silent */
            continue;
        }
        /* the patchbay */
        smooth_v += (int32_t)(((int64_t)(rand_v - smooth_v) * 60) >> 16);   /* (~200 ms after the random value) */
        src[S_ENV] = env >> 15; src[S_PULSE] = pulse_n ? 32767 : 0; src[S_SEQ] = vstep[seq_pos % 5u] * 512;
        src[S_RAND] = rand_v; src[S_SMOOTH] = smooth_v; src[S_MOD] = last_mod; src[S_KEYS] = clampi(hit_tr * 683, -32767, 32767);
        src[S_VELO] = hit_vel; src[S_LPG] = vac;
        if (pulse_n == 3u) fx_pls = 276;
        if (pulse_n) pulse_n--;
        if (fxc) fx_cables(src);
        for (ci = 0; ci < NCAB; ci++) {
            uint32_t cs = vcab_s[ci], cd = vcab_d[ci];
            if (cs - 1u < NSRC && cd - 1u < D_VOICE) acc[cd - 1u] += (src[cs - 1u] * (int32_t)vcab_a[ci]) >> 6;
        }
        for (ci = 0; ci < D_VOICE; ci++) acc[ci] = clampi(acc[ci], -65535, 65535);
        /* the envelope (every 8 frames) */
        dec = (uint32_t)clampi((int32_t)vp[P_DEC] + (acc[D_DECAY] >> 9), 0, 127);
        if (env_stage == 0u) {
            env += (int32_t)(ATTACK1[vp[P_ATK] & 127u] * SUB);
            if (env >= ONE || env < 0) { env = ONE; env_stage = mode == 1u && key_gate ? 1u : 2u; }
        } else if (env_stage == 1u) {
            if (!key_gate) env_stage = 2;
        } else if (env_stage == 2u) {
            env = (int32_t)(((uint64_t)(uint32_t)env * DECAY8[dec]) >> 32);
            if (env < 4096) { env = 0; env_stage = mode == 2u ? 0u : 3u; }
        }
        /* the low pass gate: what opens it, through the vactrol */
        ctl = (int32_t)vp[P_OFFSET] * 258 + (((env >> 15) * (int32_t)vp[P_ENVLPG]) >> 7) + acc[D_LPG];
        if (strike_n) { ctl += ((int32_t)vp[P_STRIKE] * 258 * (hit_vel >> 7)) >> 8; strike_n = strike_n > SUB ? strike_n - SUB : 0; }
        ctl = clampi(ctl, 0, 32767);
        resp = (uint32_t)clampi((int32_t)vp[P_RESP] + (acc[D_RESP] >> 9), 0, 127);
        if (ctl > vac) vac += (int32_t)(((int64_t)(ctl - vac) * 10900) >> 16);          /* opens in ~1 ms */
        else vac += (int32_t)(((int64_t)(ctl - vac) * LPG_FALL[resp] * (6554 + vac)) >> 31);   /* closes lazily, slower when low */
        if (vac < 8) vac = 0;
        vac_ui = (uint32_t)vac;
        lpgm = vp[P_LPGMODE];
        g = lpgm == 2u ? 51000 : cut_g(24 * 256 + ((vac * 28672) >> 15));
        k = (int32_t)vp[P_RESO] * 58;           /* 2-pole: up to ~1.8 */
        amt = lpgm == 0u ? 32767 : vac;
        /* the complex oscillator */
        p = (int32_t)vp[P_PITCH] * 256 + hit_tr * 256 + bend;
        {
            int32_t pm8 = (acc[D_PITCH] * 3) >> 3;   /* (+-48 semitones) */
            if (vp[P_QUANT]) pm8 = (pm8 + (pm8 < 0 ? -128 : 128)) / 256 * 256;
            p += pm8;
        }
        pinc = note_inc(p);
        mw = vp[P_MODMODE] % 3u;
        mfp = (int32_t)vp[P_MODFREQ];
        if (vp[P_MODMODE] < 3u) {               /* RATIO: a step through the ratios per 8 */
            int32_t ri = clampi(mfp / 8 + (acc[D_MODFREQ] * 8 >> 15), 0, 15);
            minc = (uint32_t)(((uint64_t)pinc * RATIO_Q12[ri]) >> 12);
        } else {                                /* FREE: 1 Hz .. ~2.5 kHz */
            int32_t fp = (mfp - 36) * 256 + ((acc[D_MODFREQ] * 3) >> 3);
            minc = fp >= 0 ? note_inc(fp) : note_inc(fp + 48 * 256) >> 4;
        }
        wv = clampi((int32_t)vp[P_WAVE] + ((acc[D_WAVE] * 127) >> 15), 0, 127);
        wsq = wv >= 64;
        wb = wsq ? (wv - 64) * 520 : wv * 512;  /* (the second wave's weight, Q15) */
        if (wb > 32767) wb = 32767;
        wa = 32767 - wb;
        gain = 4096 + ((clampi((int32_t)vp[P_TIMBRE] + ((acc[D_TIMBRE] * 127) >> 15)
                               + ((((env >> 15) * ((int32_t)vp[P_ENVTIMB] - 64)) >> 15) * 2), 0, 127) * 28672) >> 7);   /* 1x .. 8x */
        sym = (clampi((int32_t)vp[P_SYMM] - 64 + ((acc[D_SYMM] * 64) >> 15), -64, 63)) * 512;
        fm = clampi((int32_t)vp[P_FM] + ((acc[D_FM] * 127) >> 15), 0, 127);
        am = clampi((int32_t)vp[P_AM] + ((acc[D_AM] * 127) >> 15), 0, 127);
        mt = vp[P_MODTIMB];
        for (j = i; j < i + SUB && j < n; j++) {
            int32_t x = 0, u, y, smp, m = 0, h;
            for (h = 0; h < 2; h++) {           /* twice per frame: the folder is kinder to the ear oversampled */
                int64_t inc;
                int32_t o, gn;
                pm += minc >> 1;
                m = modwave(pm, mw);
                inc = (int64_t)(pinc >> 1) + (((int64_t)(pinc >> 1) * ((m * fm) >> 5)) >> 15);   /* through zero: +-4x */
                php += (uint32_t)(int32_t)clampi64(inc);
                gn = gain + ((m * mt) >> 5);    /* MOD>TIMBRE: the folds breathe with the modulator */
                if (gn < 2048) gn = 2048;
                o = principal(php, (uint32_t)((inc < 0 ? -inc : inc) >> 16), wa, wb, wsq, gn, sym);
                if (am) o = (o * (32767 - ((am * (32767 - m)) >> 8))) >> 15;
                x += o;
            }
            last_mod = m;
            x >>= 1;
            /* the gate: 2 poles with resonance, then its VCA */
            u = sat(x - (int32_t)(((int64_t)k * ly2) >> 12));
            ly1 += (int32_t)(((int64_t)g * (u - ly1)) >> 16);
            ly2 += (int32_t)(((int64_t)g * (ly1 - ly2)) >> 16);
            y = lpgm == 2u ? x : ly2;
            smp = (clampi(y, -65535, 65535) * amt) >> 15;
            smp = (smp * mvol) >> 15;
            smp = (sat((smp * 5) >> 2) * 30000) >> 15;
            if (smp > peak) peak = smp; else if (-smp > peak) peak = -smp;
            out[2u * j] += smp;
            out[2u * j + 1u] += smp;
        }
        ly1 = clampi(ly1, -98304, 98304); ly2 = clampi(ly2, -98304, 98304);
    }
    /* heard or not: by the sound itself (a cable plugged keeps the voice running, silent or not) */
    quiet = peak > 8 ? 0u : quiet < QUIET_N ? quiet + n : quiet;
    voice_on = quiet < QUIET_N;
    if (mute || mute_g < 32767) {               /* SAVE under a drone: out and in again in 256 frames (5.8 ms) */
        int32_t d = mute ? -128 : 128;
        for (i = 0; i < n; i++) {
            mute_g = clampi(mute_g + d, 0, 32767);
            out[2u * i] = (out[2u * i] * mute_g) >> 15;
            out[2u * i + 1u] = (out[2u * i + 1u] * mute_g) >> 15;
        }
    }
    while (e < ev_n) { pulse(ev_top[e]); e++; voice_on = 1; }
    fx_mod();
    fx_hush = mute;                             /* SAVE: once the voice is out, the echoes in the next 6 ms */
    snd_on = fx_audio(out, n, voice_on && !(mute && !mute_g));   /* (echoes count as sound: no flash write under them) */
    if (sc_st == 1u || sc_st == 2u) scope(out, n);
}

/* ================================================================ notes in (main loop) */
static uint32_t kbd_note = 255;
static void note_in(uint32_t on, uint32_t note, uint32_t vel)
{
    if (on) {
        kbd_note = note;
        kbd_tr = clampi((int32_t)note - 60, -48, 48);
        key_vel = vel;
        key_gate = 1;
        push(T_NOTE, vel, kbd_tr);
    } else if (note == kbd_note) {
        kbd_note = 255;
        key_gate = 0;
    }
}

#include "kit_mirror.h"
#define BACKUP_STOP() (all_off(), clock_stop())
#define BACKUP_TAG0 'W'                        /* the backup page tells firmwares apart by this: WC */
#define BACKUP_TAG1 'C'
#include "kit_backup.h"

/* ================================================================ settings and kits */
static void kit_check(kit_t *k)
{
    uint32_t i;
    k->ver = KIT_VER;
    for (i = 0; i < NP; i++) k->p[i] = (uint8_t)clampi(k->p[i], PM[i].lo, PM[i].hi);
    for (i = 0; i < 5u; i++) k->step[i] = (int8_t)clampi(k->step[i], -64, 63);
    for (i = 0; i < NCAB; i++) {
        cable_t *c = &k->cab[i];
        if (c->src > NSRC || c->dst > NDST) c->src = c->dst = 0;
        c->amt = (int8_t)clampi(c->amt, -64, 63);
    }
    for (i = 0; i < NFX; i++) fx_put(k, i, (int32_t)fx_get(k, i));
}
/* the saved kits: 64 in the 8 blobs, blob i keeps i, i + 8, i + 16 .. (ver 0: not saved, the factory kit). A blob of one
 * kit alone is version 0.1's (kit i): still read, and rewritten in the new form by the next save */
static kit_t bank[NKIT / NBLOB];
_Static_assert(NKIT % NBLOB == 0u, "whole banks");
static void bank_load(uint32_t b)
{
    memset(bank, 0, sizeof bank);
    if (!blob_load(b, bank, sizeof bank)) return;
    memset(bank, 0, sizeof bank);
    if (blob_load(b, bank, sizeof bank[0])) memset(bank, 0, sizeof bank);
}
static int kit_save(uint32_t slot)
{
    bank_load(slot % NBLOB);
    bank[slot / NBLOB] = set.kit;
    return blob_save(slot % NBLOB, bank, sizeof bank);
}
static void kit_read(uint32_t slot, kit_t *k)   /* a saved kit, else the factory one */
{
    bank_load(slot % NBLOB);
    *k = bank[slot / NBLOB].ver == KIT_VER ? bank[slot / NBLOB] : KIT0[slot];
    kit_check(k);
}
static void kit_load(uint32_t slot)
{
    slot %= NKIT;
    kit_read(slot, &set.kit);
    set.slot = (uint8_t)slot;
    set.edited = 0;
}
static void set_load(void)
{
    if (settings_load(&set, sizeof set) || set.ver != SET_VER) {
        set.ver = SET_VER; set.oct = 0; set.ch = 0; set.sync_int = 0; set.tempo = 110; set.flags = 0;
        kit_load(0);
    }
    if ((int8_t)set.oct < -2 || (int8_t)set.oct > 2) set.oct = 0;
    if (set.ch > 16u) set.ch = 0;
    if (set.tempo < 40u || set.tempo > 240u) set.tempo = 110;
    set.sync_int &= 1u; set.slot %= NKIT; set.edited &= 1u; set.flags &= F_SPK_OFF;
    kit_check(&set.kit);
}
static void publish(void)
{
    uint32_t i;
    for (i = 0; i < NP; i++) vp[i] = set.kit.p[i];
    for (i = 0; i < 5u; i++) vstep[i] = set.kit.step[i];
    for (i = 0; i < NFX; i++) vfx[i] = (uint8_t)fx_get(&set.kit, i);
    for (i = 0; i < NCAB; i++) {
        const cable_t *c = &set.kit.cab[i];
        uint8_t cs = c->dst ? c->src : 0u;
        if (vcab_s[i] == cs && vcab_d[i] == c->dst && vcab_a[i] == c->amt) continue;
        vcab_s[i] = 0;
        vcab_a[i] = c->amt;
        vcab_d[i] = c->dst;
        vcab_s[i] = cs;
    }
}

/* ================================================================ the screen */
#define C_ACC RGB(255, 79, 160)                 /* magenta */
#define C_DARK RGB(130, 30, 80)
#define C_TXT RGB(255, 255, 255)
#define C_OFF RGB(170, 170, 170)
#define C_BG RGB(44, 44, 44)
#define C_YEL RGB(255, 210, 40)                 /* the second colour: the sequence, the gate */
enum { PG_OSC, PG_MOD, PG_LPG, PG_ENV, PG_SEQ, PG_PATCH, PG_GLOBAL, PG_DELAY, PG_CHORUS, PG_REVERB, PG_DRIVE, PG_MORPH, NPAGE };
static const char *const PAGE_NAME[NPAGE] = {"OSC", "MOD", "LPG", "ENVELOPE", "SEQUENCER", "PATCHBAY", "GLOBAL", "DELAY", "CHORUS", "REVERB", "DRIVE", "MORPH"};
static const uint8_t PAGE_SEL[4] = {P_QUANT, P_MODMODE, P_LPGMODE, P_ENVMODE};
static const uint8_t PAGE_BTN[NPAGE] = {BTN_EDIT, BTN_LFO, BTN_ENV, BTN_ARP, BTN_SEQ, BTN_HOME, BTN_GLO, BTN_FX, BTN_FX, BTN_FX, BTN_FX, BTN_HOME};
/* the effect pages' knobs: DELAY 1..4, CHORUS 1..3, REVERB 1..3, DRIVE 1 */
static const char *const FX_NAME[NFX] = {"TIME", "FEEDBACK", "TONE", "MIX", "RATE", "DEPTH", "MIX", 0, "SIZE", "DAMPING", "MIX", "DRIVE"};
static uint32_t fx_knob(uint32_t pg, uint32_t k)   /* the setting under knob k, NFX: none */
{
    if (pg == PG_DELAY) return k;
    if (pg == PG_DRIVE) return k ? (uint32_t)NFX : (uint32_t)X_DRIVE;
    return k > 2u ? (uint32_t)NFX : (pg == PG_CHORUS ? X_RATE : X_SIZE) + k;
}
static const char *const L_TIME[8] = {"1/32", "1/16T", "1/16", "1/8T", "1/16.", "1/8", "1/8.", "1/4"};
static const char *const NOTE_NAME[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

static char *put(char *p, const char *a) { while (*a) *p++ = *a++; *p = 0; return p; }
static char *put_u(char *p, uint32_t v)
{
    char b[10];
    uint32_t n = 0;
    do { b[n++] = (char)('0' + v % 10u); v /= 10u; } while (v);
    while (n) *p++ = b[--n];
    *p = 0;
    return p;
}
static char *put_i(char *p, int32_t v)
{
    if (v > 0) *p++ = '+';
    else if (v < 0) { *p++ = '-'; v = -v; }
    return put_u(p, (uint32_t)v);
}
static char *put_ms(char *p, uint32_t ms)
{
    if (ms < 1000u) return put(put_u(p, ms), " MS");
    p = put_u(p, ms / 1000u); *p++ = '.'; *p++ = (char)('0' + ms / 100u % 10u);
    return put(p, " S");
}
static uint32_t knob_ms(const uint16_t *t, uint32_t k)   /* a 17-point curve over 0..127 */
{
    uint32_t a = t[k >> 3], b = t[(k >> 3) + 1u > 16u ? 16u : (k >> 3) + 1u];
    return a + (b - a) * (k & 7u) / 8u;
}
static const uint16_t MS_TIME[17] = {3, 5, 8, 13, 20, 32, 50, 80, 125, 200, 315, 500, 790, 1250, 1980, 3150, 6000};
static const uint16_t MS_RESP[17] = {40, 52, 68, 89, 117, 152, 199, 260, 340, 444, 580, 758, 990, 1293, 1690, 2208, 3000};
static void value_text(char *s, uint32_t pi, uint32_t v)
{
    switch (PM[pi].kind) {
    case K_BIP: put_i(s, (int32_t)v - 64); break;
    case K_NOTE: s = put(s, NOTE_NAME[v % 12u]); if (v < 12u) put(s, "-1"); else put_u(s, v / 12u - 1u); break;
    case K_TIME: put_ms(s, knob_ms(MS_TIME, v)); break;
    case K_RESP: put_ms(s, knob_ms(MS_RESP, v)); break;
    case K_SW: put(s, PM[pi].lab[v]); break;
    case K_WAVE: put(s, v < 12u ? "SINE" : v < 54u ? "SIN>TRI" : v < 75u ? "TRIANGLE" : v < 116u ? "TRI>SQR" : "SQUARE"); break;
    case K_RATIO:
        if (set.kit.p[P_MODMODE] < 3u) { s = put(s, "X "); put(s, L_RATIO[v / 8u]); }
        else {                                  /* FREE: as a frequency (1 Hz .. 2.5 kHz), roughly */
            static const uint16_t HZ[17] = {1, 2, 3, 5, 8, 13, 21, 33, 52, 82, 131, 208, 330, 523, 831, 1319, 2093};
            put(put_u(s, HZ[v >> 3] + (HZ[(v >> 3) + 1u > 16u ? 16u : (v >> 3) + 1u] - HZ[v >> 3]) * (v & 7u) / 8u), " HZ");
        }
        break;
    default: put_u(s, v);
    }
}

/* the screen, 240 x 240 on 1.54 inches: big letters, one thing a line. The page and the kit (24 px), the four knobs top to
 * bottom (32 px), a line for the switch, the messages and the kit's name (24 px), a strip. OSC and SEQUENCER have a
 * drawing instead of the knobs' bars: the folded wave, the five steps */
#define ROW_Y 28u
#define DRAW_Y 157u
#define FOOT_Y 206u
#define HAS_DRAW(pg) ((pg) == PG_OSC || (pg) == PG_SEQ)
static const char *const ROW_NAME[16] = {       /* PM's names as they fit in front of a value: the page says the rest */
    "PITCH", "WAVE", "TIMBRE", "SYMMETRY",   "FREQ", "FM INDEX", "AM DEPTH", "TIMBRE",
    "STRIKE", "OFFSET", "RESPONSE", "RESONANCE",   "ATTACK", "DECAY", "ENV>LPG", "ENV>TIMB"};
typedef struct { const char *label; char value[24]; int32_t bar, lo, hi; uint32_t bip; } row_t;
static void draw_row(uint32_t y, uint32_t h, const row_t *w)   /* one knob: its name, the value, a bar if there is room */
{
    int32_t x0 = 2, span = 236, mid, xv;
    cv_begin(240, h, C_BLACK);
    cv_text(2, 0, &FONT_B, w->label, C_TXT);
    cv_text(238 - text_w(&FONT_B, w->value), 0, &FONT_B, w->value, C_ACC);
    if (h >= 40u && w->hi > w->lo) {
        cv_rect(x0, 33, span, 6, C_BG);
        xv = x0 + (w->bar - w->lo) * span / (w->hi - w->lo);
        if (w->bip) {
            mid = x0 + span / 2;
            if (xv >= mid) cv_rect(mid, 33, xv - mid + 1, 6, C_ACC);
            else cv_rect(xv, 33, mid - xv, 6, C_ACC);
            cv_rect(mid - 1, 32, 3, 8, C_TXT);
        } else cv_rect(x0, 33, xv - x0 + 1, 6, C_ACC);
    }
    cv_blit(0, y);
}

static void draw_foot(const char *t, uint16_t col)   /* the line under the knobs */
{
    draw_text_box(0, FOOT_Y, 240, &FONT_M, t, col, 1);
}

static void draw_wave(void)                     /* OSC: one cycle as the folder shapes it (wave, timbre, symmetry) */
{
    int32_t x, py = 24, wv = set.kit.p[P_WAVE], wb, wa, gain, sym;
    cv_begin(240, 48, C_BLACK);
    wb = wv >= 64 ? (wv - 64) * 520 : wv * 512;
    if (wb > 32767) wb = 32767;
    wa = 32767 - wb;
    gain = 4096 + (((int32_t)set.kit.p[P_TIMBRE] * 28672) >> 7);
    sym = ((int32_t)set.kit.p[P_SYMM] - 64) * 512;
    cv_rect(0, 23, 240, 2, C_BG);
    for (x = 0; x < 240; x++) {
        int32_t y = 23 - (principal((uint32_t)x * 17895697u, 0, wa, wb, wv >= 64, gain, sym) * 21) / 32768;
        if (x) { cv_line(x - 1, py, x, y, C_ACC); cv_line(x - 1, py + 1, x, y + 1, C_ACC); }
        py = y;
    }
    cv_blit(0, DRAW_Y);
}
static void draw_steps(uint32_t pos, uint32_t ed)   /* SEQUENCER: the five steps */
{
    uint32_t s, len = set.kit.p[P_SEQLEN];
    cv_begin(240, 48, C_BLACK);
    for (s = 0; s < 5u; s++) {
        int32_t x = 1 + (int32_t)s * 48, v = set.kit.step[s], h = v * 21 / 64;
        uint16_t col = s >= len ? RGB(110, 110, 110) : C_YEL;
        cv_rect(x, 0, 46, 48, s >= len ? C_BLACK : s == pos ? RGB(100, 85, 0) : C_BG);
        cv_rect(x + 4, 23, 38, 2, s >= len ? RGB(70, 70, 70) : C_OFF);
        if (h > 0) cv_rect(x + 11, 23 - h, 24, h, col);
        else if (h < 0) cv_rect(x + 11, 25, 24, -h, col);
        if (s == ed) { cv_rect(x, 0, 46, 2, C_ACC); cv_rect(x, 46, 46, 2, C_ACC); cv_rect(x, 0, 2, 48, C_ACC); cv_rect(x + 44, 0, 2, 48, C_ACC); }
    }
    cv_blit(0, DRAW_Y);
}
static void draw_strip(uint32_t pos, uint32_t vacl)   /* every page: where the sequence is, and how far the vactrol is open */
{
    uint32_t s, len = set.kit.p[P_SEQLEN];
    int32_t w = (int32_t)(vacl * 88u / 32768u);
    cv_begin(240, 7, C_BLACK);
    for (s = 0; s < len; s++) cv_rect(1 + (int32_t)s * 29, 0, 27, 7, s == pos ? C_YEL : RGB(100, 100, 100));
    cv_rect(151, 0, 88, 7, C_BG);
    if (w) cv_rect(151, 0, w, 7, C_ACC);
    cv_blit(0, 233);
}

/* the patchbay, as in Pochwerk */
static int32_t jack_x(uint32_t in, uint32_t j) { return in ? 7 + (int32_t)j * 119 / 10 : 14 + (int32_t)j * 26; }
static void draw_jack(int32_t x, int32_t y, uint16_t ring, uint16_t hole)
{
    int32_t dx, dy;
    for (dy = -5; dy <= 5; dy++)
        for (dx = -5; dx <= 5; dx++) {
            int32_t d = dx * dx + dy * dy;
            if (d <= 26) cv_pset(x + dx, y + dy, d >= 10 ? ring : hole);
        }
}
static void draw_cable(int32_t x0, int32_t x1, uint16_t col)
{
    int32_t t, px = x0, py = 10, xm = (x0 + x1) / 2;
    for (t = 1; t <= 16; t++) {
        int32_t a = 16 - t, b = t;
        int32_t x = (a * a * x0 + 2 * a * b * xm + b * b * x1) / 256;
        int32_t y = (a * a * 10 + 2 * a * b * 66 + b * b * 54) / 256;
        cv_line(px, py, x, y, col);
        cv_line(px + 1, py, x + 1, y, col);
        px = x; py = y;
    }
}
static void draw_patch(uint32_t sel)
{
    uint32_t i, j, used_in = 0, used_out = 0;
    cv_begin(240, 64, C_BLACK);
    for (i = 0; i < NCAB; i++) {
        const cable_t *c = &set.kit.cab[i];
        if (c->src && c->dst) { used_out |= 1u << (c->src - 1u); used_in |= 1u << (c->dst - 1u); }
    }
    for (j = 0; j < NSRC; j++)
        draw_jack(jack_x(0, j), 10, set.kit.cab[sel].src == j + 1u ? C_WHITE : C_ACC, used_out >> j & 1u ? C_DARK : RGB(10, 10, 10));
    for (j = 0; j < NDST; j++)
        draw_jack(jack_x(1, j), 54, set.kit.cab[sel].dst == j + 1u ? C_WHITE : C_OFF, used_in >> j & 1u ? C_DARK : RGB(10, 10, 10));
    for (i = 0; i <= NCAB; i++) {
        uint32_t ci = i < NCAB ? i : sel;
        const cable_t *c = &set.kit.cab[ci];
        if ((i < NCAB && ci == sel) || !c->src || !c->dst) continue;
        draw_cable(jack_x(0, c->src - 1u), jack_x(1, c->dst - 1u), i == NCAB ? C_ACC : RGB(130, 130, 130));
    }
    cv_blit(0, ROW_Y);
    {                                           /* the cable being edited, big; the others are in the drawing */
        const cable_t *c = &set.kit.cab[sel];
        row_t w = {"AMOUNT", "", c->amt, -64, 63, 1};
        char t[8];
        cv_begin(240, 32, C_BLACK);
        put_u(t, sel + 1u);
        cv_text(2, 0, &FONT_B, t, C_OFF);
        cv_text(238 - 12 * 16, 0, &FONT_B, c->src ? SRC_NAME[c->src - 1u] : "K1 = OUT", c->src ? C_ACC : C_OFF);
        cv_blit(0, 98);
        cv_begin(240, 32, C_BLACK);
        cv_text(2, 0, &FONT_B, ">", C_OFF);
        cv_text(238 - 12 * 16, 0, &FONT_B, c->dst ? DST_NAME[c->dst - 1u] : "K2 = IN", c->dst ? C_TXT : C_OFF);
        cv_blit(0, 132);
        put_i(w.value, c->amt);
        draw_row(164, 40, &w);
    }
}

/* ================================================================ the main loop */
static uint32_t idle_ok;
static void app_idle(void) { if (idle_ok) midi_poll(1); }
static int32_t accel(int32_t e) { int32_t a = e < 0 ? -e : e; return a >= 4 ? e * 4 : a >= 2 ? e * 2 : e; }

static uint32_t prev, page = PG_OSC, edit, cab_sel, dirty, t_change, save_req, mute_t, msg_t, page_drawn = ~0u;
static uint32_t sig_row[4] = {~0u, ~0u, ~0u, ~0u}, sig_draw = ~0u, sig_strip = ~0u, sig_stat = ~0u, sig_head = ~0u, sig_patch = ~0u, strip_t;
static const char *msg;
static const char *const OCT_MSG[5] = {"OCTAVE -2", "OCTAVE -1", "OCTAVE 0", "OCTAVE +1", "OCTAVE +2"};
static uint8_t held[27];
/* GLOBAL, SEL: the line below shows how the audio does instead of the transport, twice a second: the longest render in % of
 * the time there is, then the gaps since SEL: USB (the computer got too little), DAC (the speaker) */
static uint32_t meter, meter_t, meter_pc, meter_usb0, meter_dac0;
static void meter_toggle(void)
{
    meter ^= 1u;
    meter_usb0 = audio_usb_gaps(); meter_dac0 = audio_dac_gaps();
    audio_load(0);
    meter_pc = 0; meter_t = fm1_ms;
}
static uint32_t meter_n(uint32_t v) { return v > 99u ? 99u : v; }
static char *put_meter(char *p)
{
    p = put_u(p, meter_pc); p = put(p, "% USB "); p = put_u(p, meter_n(audio_usb_gaps() - meter_usb0));
    p = put(p, " DAC "); return put_u(p, meter_n(audio_dac_gaps() - meter_dac0));
}
#define MORPH_FLIP(i) (PM[i].kind == K_SW || (i) == P_SEQLEN)
#define MORPH_TOUCHED() (set.edited = 1, dirty = 1, t_change = fm1_ms)
#include "kit_morph.h"
#include "faltwerk_splash.h"
#include "kit_splash.h"                            /* the logo at power-on */
#include "faltwerk_edit.h"                          /* the editor page over USB, the MIDI CCs */

static void app_init(void)
{
    set_load();
    publish();
    midi_ch = set.ch;
    clk_tempo = set.tempo;
    clock_set_sync(set.sync_int);
    out_off = set.flags & F_SPK_OFF;
    splash_start();
}

static void app_pass(void)
{
    uint32_t keys, down, up, b, rel, chg = 0, s, sig, k;
    int32_t e, oct = (int8_t)set.oct;
    edit_poll();
    if (mirror_poll()) { lcd_fill(0, 0, 240, 240, C_BLACK); page_drawn = ~0u; sig_head = ~0u; }
    if (backup_poll()) { platform_poll(); return; }
    platform_poll();
    clock_poll();

    /* ---- the keys: all of them play */
    keys = fm1_in.notes;
    down = keys & ~prev; up = prev & ~keys; prev = keys;
    for (k = 0; k < 27u; k++) {
        if (down >> k & 1u) { held[k] = (uint8_t)clampi(53 + (int32_t)k + 12 * oct, 0, 127); key_note(1, held[k], 100); }
        if (up >> k & 1u) key_note(0, held[k], 0);
    }

    /* ---- the buttons */
    b = fm1_input_edges(&rel);
    for (k = 0; k < NPAGE; k++)
        if (b & (1u << PAGE_BTN[k])) {          /* (FX again: the next effect; HOME again: MORPH) */
            page = page == PG_GLOBAL && k == PG_GLOBAL ? PG_OSC : k == PG_PATCH && page == PG_PATCH ? PG_MORPH : k == PG_DELAY && page >= PG_DELAY && page < PG_DRIVE ? page + 1u : k;
            break;
        }
    if (b & (1u << BTN_PLAY)) clock_toggle();
    if (b & (1u << BTN_REC)) {
        if (page == PG_GLOBAL) { clock_tap(); set.tempo = (uint8_t)clk_tempo; dirty = 1; t_change = fm1_ms; }
        else push(T_PULSE, 0, 0);
    }
    if (b & (1u << BTN_OCT_DOWN) && oct > -2) { set.oct = (uint8_t)(oct - 1); msg = OCT_MSG[oct + 1]; msg_t = fm1_ms; dirty = 1; t_change = fm1_ms; }
    if (b & (1u << BTN_OCT_UP) && oct < 2) { set.oct = (uint8_t)(oct + 1); msg = OCT_MSG[oct + 3]; msg_t = fm1_ms; dirty = 1; t_change = fm1_ms; }
    if (b & (1u << BTN_SEL)) {
        if (page < 4u) {
            uint32_t pi = PAGE_SEL[page];
            set.kit.p[pi] = (uint8_t)(set.kit.p[pi] >= PM[pi].hi ? PM[pi].lo : set.kit.p[pi] + 1u);
            chg = 1;
        } else if (page == PG_PATCH) { set.kit.cab[cab_sel].src = set.kit.cab[cab_sel].dst = 0; chg = 1; }
        else if (page == PG_GLOBAL) meter_toggle();
        else if (page == PG_DELAY) { fx_put(&set.kit, X_PING, !fx_get(&set.kit, X_PING)); chg = 1; }
    }
    if (b & (1u << BTN_SAVE)) { save_req = 1; save_fail = 0; msg = clk_run ? "SAVES WHEN STOPPED" : 0; msg_t = fm1_ms; }

    /* ---- the encoders */
    if ((e = fm1_enc_take(ENC_ALGORITHM)) != 0) page = (uint32_t)clampi((int32_t)page + e, 0, NPAGE - 1);
    if ((e = fm1_enc_take(ENC_SELECT)) != 0) {
        if (page == PG_PATCH) cab_sel = (uint32_t)clampi((int32_t)cab_sel + e, 0, NCAB - 1);
        else edit = (uint32_t)clampi((int32_t)edit + e, 0, 4);
    }
    if ((e = fm1_enc_take(ENC_PRESETS)) != 0) {
        int32_t sl = clampi((int32_t)set.slot + accel(e), 0, NKIT - 1);
        if ((uint32_t)sl != set.slot) { kit_load((uint32_t)sl); publish(); dirty = 1; t_change = fm1_ms; msg = KIT_NAME[sl]; msg_t = fm1_ms; }
    }
    for (k = 0; k < 4u; k++) {
        if ((e = fm1_enc_take(ENC_KNOB1 + k)) == 0) continue;
        if (page < 4u) {
            uint32_t pi = page * 4u + k;
            set.kit.p[pi] = (uint8_t)clampi((int32_t)set.kit.p[pi] + accel(e), PM[pi].lo, PM[pi].hi);
            chg = 1;
        } else if (page == PG_SEQ) {
            if (k == 0u) { clk_tempo = set.tempo = (uint8_t)clampi((int32_t)set.tempo + accel(e), 40, 240); dirty = 1; t_change = fm1_ms; }
            if (k == 1u) set.kit.p[P_PDIV] = (uint8_t)clampi(set.kit.p[P_PDIV] + (e > 0 ? 1 : -1), 0, 7);
            if (k == 2u) set.kit.step[edit] = (int8_t)clampi(set.kit.step[edit] + accel(e), -64, 63);
            if (k == 3u) set.kit.p[P_SEQLEN] = (uint8_t)clampi(set.kit.p[P_SEQLEN] + (e > 0 ? 1 : -1), 1, 5);
            if (k) chg = 1;
        } else if (page == PG_PATCH) {
            cable_t *c = &set.kit.cab[cab_sel];
            uint32_t was = c->src && c->dst;
            if (k == 0u) c->src = (uint8_t)clampi((int32_t)c->src + e, 0, NSRC);
            if (k == 1u) c->dst = (uint8_t)clampi((int32_t)c->dst + e, 0, NDST);
            if (k == 2u) c->amt = (int8_t)clampi(c->amt + accel(e), -64, 63);
            if (k == 3u) { cab_sel = (uint32_t)clampi((int32_t)cab_sel + e, 0, NCAB - 1); continue; }
            if (!was && c->src && c->dst && !c->amt) c->amt = 32;
            chg = 1;
        } else if (page == PG_MORPH) {
            if (k == 0u) morph((uint32_t)clampi((int32_t)mo_to + accel(e), 0, NKIT - 1), mo_pos);
            if (k == 1u) morph(mo_to, (uint32_t)clampi((int32_t)mo_pos + accel(e), 0, 127));
        } else if (page >= PG_DELAY) {
            uint32_t fi = fx_knob(page, k);
            if (fi >= NFX) continue;
            fx_put(&set.kit, fi, (int32_t)fx_get(&set.kit, fi) + (fi == X_TIME || fi == X_DRIVE ? (e > 0 ? 1 : -1) : accel(e)));
            chg = 1;
        } else {
            if (k == 0u) set.ch = (uint8_t)clampi((int32_t)set.ch + e, 0, 16);
            if (k == 1u) { set.sync_int = e > 0; clock_set_sync(set.sync_int); }
            if (k == 2u) clk_tempo = set.tempo = (uint8_t)clampi((int32_t)set.tempo + accel(e), 40, 240);
            if (k == 3u) set.flags = (uint8_t)(e > 0 ? set.flags & ~F_SPK_OFF : set.flags | F_SPK_OFF);
            dirty = 1; t_change = fm1_ms;
        }
    }
    if (chg) { set.edited = 1; dirty = 1; t_change = fm1_ms; }
    morph_check();
    publish();
    midi_ch = set.ch;
    out_off = set.flags & F_SPK_OFF;
    midi_poll(0);

    /* ---- save, when stopped (an erase halts the sound for a moment): the kit on SAVE, under a drone too, which is faded
     * out for it; the working state 2 s after a change, once nothing is heard */
    if (clk_run || !save_req) mute = 0;
    else if (snd_on && !mute) { mute = 1; mute_t = fm1_ms; }
    if (!clk_run && (!snd_on || (mute && fm1_ms - mute_t > 40u))) {   /* (40 ms: the voice's fade, then the echoes', are through both audio buffers) */
        if (save_req) {
            kit_check(&set.kit);
            save_fail = kit_save(set.slot) != 0;
            msg = save_fail ? "NOT SAVED" : "SAVED";
            msg_t = fm1_ms;
            set.edited = 0; save_req = 0; dirty = 1; t_change = fm1_ms - 2001u;
        }
        if (dirty && fm1_ms - t_change > 2000u) { settings_save(&set, sizeof set); dirty = 0; }
        mute = 0;
    }

    /* ---- the LEDs: the held key, the page, PLAY on the beat */
    {
        static uint32_t beat_seen, beat_t;
        for (k = 0; k < 27u; k++) fm1_led_key(KEY_LED(k), keys >> k & 1u);
        for (k = 0; k <= PG_DELAY; k++) fm1_led_key(PAGE_BTN[k], PAGE_BTN[k] == PAGE_BTN[page]);
        fm1_led_key(BTN_OCT_DOWN, oct < 0);
        fm1_led_key(BTN_OCT_UP, oct > 0);
        if (clk_ui_beat != beat_seen) { beat_seen = clk_ui_beat; beat_t = fm1_ms; }
        fm1_led_key(BTN_PLAY, clk_run && fm1_ms - beat_t > 90u);
    }

    /* ---- the screen */
    if (splash_poll(keys || b || chg || msg)) return;
    idle_ok = 1;
    if (page != page_drawn) {                   /* another page: every line anew (a knob's line may be another height) */
        if (page_drawn == ~0u || page == PG_PATCH || page_drawn == PG_PATCH || HAS_DRAW(page) != HAS_DRAW(page_drawn))
            lcd_fill(0, ROW_Y, 240, 240u - ROW_Y, C_BLACK);
        sig_row[0] = sig_row[1] = sig_row[2] = sig_row[3] = sig_draw = sig_strip = sig_stat = sig_patch = ~0u;
    }
    page_drawn = page;
    sig = page | (uint32_t)set.slot << 4 | (uint32_t)set.edited << 10;
    if (sig != sig_head) {
        char h[24], *p;
        sig_head = sig;
        draw_text_box(0, 1, 140, &FONT_M, PAGE_NAME[page], C_ACC, 0);
        p = put(h, "KIT "); p = put_u(p, set.slot + 1u);
        if (set.edited) put(p, "*");
        draw_text_box(140, 1, 100, &FONT_M, h, C_TXT, 2);
    }
    if (page == PG_PATCH) {
        uint32_t h = cab_sel;
        for (k = 0; k < NCAB; k++)
            h = h * 131u + set.kit.cab[k].src * 7u + set.kit.cab[k].dst * 37u + (uint8_t)set.kit.cab[k].amt * 1031u;
        if (h != sig_patch) { sig_patch = h; draw_patch(cab_sel); }
    }
    for (k = 0; k < 4u && page != PG_PATCH; k++) {
        row_t w = {"", "", 0, 0, 0, 0};
        if (page < 4u) {
            uint32_t pi = page * 4u + k, v = set.kit.p[pi];
            w.label = ROW_NAME[pi]; value_text(w.value, pi, v);
            w.bar = (int32_t)v; w.lo = PM[pi].lo; w.hi = PM[pi].hi; w.bip = PM[pi].kind == K_BIP;
            sig = page << 16 | pi << 8 | v | (pi == P_MODFREQ ? (uint32_t)set.kit.p[P_MODMODE] << 24 : 0u);
        } else if (page == PG_SEQ) {
            static const char *const SL[4] = {"TEMPO", "PULSE", "STEP", "LENGTH"};
            char *p;
            w.label = SL[k];
            if (k == 0u) { put_u(w.value, set.tempo); sig = set.tempo; }
            if (k == 1u) { put(w.value, L_PDIV[set.kit.p[P_PDIV] % 8u]); sig = set.kit.p[P_PDIV]; }
            if (k == 2u) { p = put(w.value, "S"); p = put_u(p, edit + 1u); p = put(p, " "); put_i(p, set.kit.step[edit]); sig = edit << 8 | (uint8_t)set.kit.step[edit]; }
            if (k == 3u) { put_u(w.value, set.kit.p[P_SEQLEN]); sig = set.kit.p[P_SEQLEN]; }
            sig |= (page << 20) | (k << 26);
        } else if (page == PG_MORPH) {
            if (k == 0u) { w.label = "TO"; put_u(put(w.value, "KIT "), mo_to + 1u); sig = mo_to; }
            else if (k == 1u) { w.label = "MORPH"; put_u(w.value, mo_pos); w.bar = (int32_t)mo_pos; w.hi = 127; sig = mo_pos; }
            else sig = 0;
            sig |= (page << 20) | (k << 26);
        } else if (page >= PG_DELAY) {
            uint32_t fi = fx_knob(page, k), v = fi < NFX ? fx_get(&set.kit, fi) : 0u;
            if (fi < NFX) {
                w.label = FX_NAME[fi]; w.bar = (int32_t)v; w.hi = FX_HI[fi];
                if (fi == X_TIME) put(w.value, L_TIME[v]);
                else if (fi == X_RATE) {
                    char *p = put_u(w.value, fx_chz(v) / 100u);
                    *p++ = '.'; *p++ = (char)('0' + fx_chz(v) / 10u % 10u); *p++ = (char)('0' + fx_chz(v) % 10u);
                    put(p, " HZ");
                } else if ((fi == X_DMIX || fi == X_CMIX || fi == X_RMIX || fi == X_DRIVE) && !v) put(w.value, "OFF");
                else if (fi == X_DRIVE) put(put_u(put(w.value, "+"), v), " DB");
                else put_u(w.value, v);
            }
            sig = page << 20 | k << 26 | v;
        } else {
            static const char *const GL[4] = {"MIDI CH", "SYNC", "TEMPO", "SPEAKER"};
            w.label = GL[k];
            if (k == 0u) { if (set.ch) put_u(w.value, set.ch); else put(w.value, "OMNI"); sig = set.ch; }
            if (k == 1u) { put(w.value, set.sync_int ? "INTERNAL" : "AUTO"); sig = set.sync_int; }
            if (k == 2u) { put_u(w.value, set.tempo); w.bar = set.tempo; w.lo = 40; w.hi = 240; sig = set.tempo; }
            if (k == 3u) { put(w.value, set.flags & F_SPK_OFF ? "OFF" : "ON"); sig = set.flags & F_SPK_OFF; }
            sig |= (page << 20) | (k << 26);
        }
        if (sig != sig_row[k]) {
            sig_row[k] = sig;
            if (HAS_DRAW(page)) draw_row(ROW_Y + k * 32u, 32, &w);
            else draw_row(ROW_Y + k * 44u, 40, &w);
        }
    }
    {
        uint32_t ps = clk_run ? seq_pos % 5u : 7u, h = 0;
        if (page == PG_OSC) {
            sig = set.kit.p[P_WAVE] | (uint32_t)set.kit.p[P_TIMBRE] << 8 | (uint32_t)set.kit.p[P_SYMM] << 16;
            if (sig != sig_draw) { sig_draw = sig; draw_wave(); }
        } else if (page == PG_SEQ) {
            for (s = 0; s < 5u; s++) h = h * 131u + (uint8_t)set.kit.step[s];
            sig = (h * 8u + ps) * 64u + edit * 8u + set.kit.p[P_SEQLEN];
            if (sig != sig_draw) { sig_draw = sig; draw_steps(ps, edit); }
        }
        if (fm1_ms - strip_t >= 40u) {          /* at most 25 times a second (the vactrol moves all the time) */
            sig = (vac_ui >> 9) | ps << 8 | (uint32_t)set.kit.p[P_SEQLEN] << 12;
            strip_t = fm1_ms;
            if (sig != sig_strip) { sig_strip = sig; draw_strip(ps, vac_ui); }
        }
    }
    /* the line below: a message; the page's switch (SEL); else the transport */
    if (msg && fm1_ms - msg_t > 1500u) msg = 0;
    {
        uint32_t bpm = (clock_bpm10() + 5u) / 10u;
        if (meter && fm1_ms - meter_t >= 500u) { meter_t = fm1_ms; meter_pc = audio_load(0); if (meter_pc > 999u) meter_pc = 999; }
        if (msg) sig = (uint32_t)(uintptr_t)msg | 1u << 31;
        else if (meter && page == PG_GLOBAL) sig = 3u << 28 | meter_pc << 14 | meter_n(audio_usb_gaps() - meter_usb0) << 7 | meter_n(audio_dac_gaps() - meter_dac0);
        else if (page == PG_DELAY) sig = 1u << 28 | fx_get(&set.kit, X_PING);
        else if (page == PG_MORPH) sig = 1u << 27 | mo_to;
        else if (page < 4u) sig = 1u << 29 | page << 8 | set.kit.p[PAGE_SEL[page]];
        else sig = clk_run | (uint32_t)clk_ext() << 1 | (uint32_t)(oct + 2) << 2 | bpm << 5 | 1u << 30;
        if (sig != sig_stat) {
            char t[24], *p = t;
            sig_stat = sig;
            if (msg) draw_foot(msg, C_ACC);
            else if (meter && page == PG_GLOBAL) { put_meter(p); draw_foot(t, C_TXT); }
            else if (page == PG_DELAY) draw_foot(fx_get(&set.kit, X_PING) ? "SEL: PING PONG" : "SEL: MONO", C_TXT);
            else if (page == PG_MORPH) draw_foot(KIT_NAME[mo_to], C_TXT);
            else if (page < 4u) {
                p = put(p, "SEL: "); put(p, PM[PAGE_SEL[page]].lab[set.kit.p[PAGE_SEL[page]]]);
                draw_foot(t, C_TXT);
            } else {
                p = put(p, clk_ext() ? "SYNC " : clk_run ? "RUN " : "STOP ");
                p = put_u(p, bpm); p = put(p, "  OCT "); put_i(p, oct);
                draw_foot(t, C_TXT);
            }
        }
    }
    idle_ok = 0;
}

#ifndef FM1_WEB
static void app_main(void)
{
    app_init();
    for (;;) app_pass();
}
#endif

/* SPDX-License-Identifier: GPL-3.0-only */
/* The editor's protocol (kit_edit.h, faltwerk_edit.h) and the MIDI CCs against the whole firmware, run as the browser
 * runs it (web/host_web.c): what the page asks, what it hears of the panel, what is refused, what is kept.
 *   cc -O1 -DDINGHY_HOST -DFM1_WEB -Ifirmware/hal -Ifirmware/src -Ifirmware/gen -o build/host/edit_test tests/edit_test.c */
#include "../firmware/src/faltwerk.c"
int printf(const char *, ...);

static int fails;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); fails++; } } while (0)

static uint8_t rep[WEB_SX];                     /* the last reply */
static uint32_t cell[EC_N], pushes, push_gap, push_next;
static uint32_t rep_n;

static void ms(uint32_t n) { while (n--) web_render(45); }   /* (~1 ms) */
static void drain(void)
{
    uint32_t n, i;
    while ((n = web_sx_out()) != 0u) {
        CHECK(sx_buf[0] == 0xF0 && sx_buf[n - 1u] == 0xF7);
        for (i = 1; i + 1u < n; i++) CHECK(sx_buf[i] < 0x80u);
        if (sx_buf[4] != 5u) { memcpy(rep, sx_buf, n); rep_n = n; continue; }
        pushes++;
        if (sx_buf[5] != push_next) push_gap++;
        push_next = (sx_buf[5] + 1u) & 127u;
        for (i = 6; i + 3u < n; i += 3u) cell[sx_buf[i]] = sx_buf[i + 1u] | (uint32_t)sx_buf[i + 2u] << 7;
    }
}
static uint32_t ask(uint32_t cmd, uint32_t seq, const uint8_t *d, uint32_t n)   /* -> the reply's length, 0 = none */
{
    uint8_t *b = web_sx_buf();
    b[0] = 0xF0; b[1] = 0x7D; b[2] = 'E'; b[3] = 'D'; b[4] = (uint8_t)cmd; b[5] = (uint8_t)seq;
    memcpy(b + 6, d, n);
    b[6 + n] = 0xF7;
    rep_n = 0;
    CHECK(web_sx_in(7 + n));
    ms(100);                                    /* (a whole kit comes back in several CHANGED, 10 ms apart) */
    drain();
    if (rep_n) CHECK(rep[4] == cmd && rep[5] == seq);
    return rep_n;
}
static void dump(void)
{
    uint32_t i;
    CHECK(ask(1, 9, 0, 0) == 7u + 2u * EC_N);
    for (i = 0; i < EC_N; i++) cell[i] = rep[6 + 2 * i] | (uint32_t)rep[7 + 2 * i] << 7;
    push_next = 0;
}
static uint32_t set1(uint32_t i, uint32_t v)
{
    uint8_t d[3] = {(uint8_t)i, v & 127u, (uint8_t)(v >> 7)};
    return ask(2, 3, d, 3) && rep[6] == 0u;
}
static uint32_t act(uint32_t seq, uint32_t a, uint32_t arg)   /* -> rc */
{
    uint8_t d[2] = {(uint8_t)a, (uint8_t)arg};
    return ask(3, seq, d, 2) ? rep[6] : 99u;
}

int main(void)
{
    uint32_t i, h;
    web_init();
    ms(50);

    /* HELLO, DUMP: the factory kit 1 as it is */
    CHECK(ask(0, 1, 0, 0) && rep[6] == 1 && rep[7] == 'W' && rep[8] == 'C' && rep[9] == 0 && rep[10] == EC_N);
    CHECK(!memcmp(rep + 11, "FALTWERK web", 11));
    dump();
    for (i = 0; i < NP; i++) CHECK(cell[EC_P + i] == KIT0[0].p[i]);
    CHECK(cell[EC_TEMPO] == 110 && cell[EC_BPM] == 110 && cell[EC_SLOT] == 0 && cell[EC_EDITED] == 0 && cell[EC_OCT] == 64 && cell[EC_SPK] == 1);

    /* SET: the voice hears it; it is not told back, the edited flag is; out of range is clamped and told */
    CHECK(set1(EC_P + P_TIMBRE, 99) && vp[P_TIMBRE] == 99);
    CHECK(cell[EC_P + P_TIMBRE] == KIT0[0].p[P_TIMBRE] && cell[EC_EDITED] == 1);
    CHECK(set1(EC_P + P_PDIV, 77) && vp[P_PDIV] == 7 && cell[EC_P + P_PDIV] == 7);
    CHECK(set1(EC_STEPS + 2, 64 - 7) && vstep[2] == -7 && set1(EC_STEPS + 2, 500) && vstep[2] == 63 && cell[EC_STEPS + 2] == 127 && set1(EC_P + P_PDIV, 4));
    CHECK(set1(EC_TEMPO, 200) && clk_tempo == 200 && cell[EC_BPM] == 200);
    CHECK(set1(EC_SLOT, 5) && set.slot == 0 && cell[EC_SLOT] == 0);
    {
        uint8_t d[9] = {EC_CAB + 21, 1 + S_VELO, 0, EC_CAB + 22, 1 + D_TIMBRE, 0, EC_CAB + 23, 64 - 20, 0};
        CHECK(ask(2, 4, d, 9) && !rep[6] && vcab_s[7] == 1 + S_VELO && vcab_d[7] == 1 + D_TIMBRE && vcab_a[7] == -20);
        d[3] = EC_N;                            /* a cell that is not there: nothing of it is set */
        d[1] = 1;
        CHECK(ask(2, 5, d, 9) && rep[6] == 1 && vcab_s[7] == 1 + S_VELO);
        CHECK(ask(2, 6, d, 8) && rep[6] == 1);
        CHECK(ask(2, 6, d, 0) && rep[6] == 1);
    }

    /* the panel: a knob turned on the FM-1 arrives */
    web_button(BTN_ENV, 1); web_button(BTN_ENV, 0); ms(5);
    web_enc(ENC_KNOB1 + 3, -1); ms(30); drain();
    CHECK(cell[EC_P + P_RESO] == KIT0[0].p[P_RESO] - 1u);

    /* the transport, the step playing; actions act once for a repeated seq */
    CHECK(act(10, 1, 1) == 0); ms(300); drain();
    CHECK(cell[EC_RUN] == 1);
    h = pushes; ms(1000); drain(); CHECK(pushes > h + 1u);   /* (200 BPM, eighths) */
    web_audio[0] = 38; web_audio[1] = 300; web_audio[2] = 16385;   /* ALIVE brings how the audio does: load, gaps USB, DAC */
    CHECK(ask(4, 1, 0, 0) == 13u && rep[6] == 38 && !rep[7] && rep[8] == (300 & 127) && rep[9] == 300 >> 7 && rep[10] == 1 && !rep[11]);
    web_audio[0] = web_audio[1] = web_audio[2] = 0;
    CHECK(act(11, 6, 2) == 0 && cell[EC_SAVE] == 1 && cell[EC_SLOT] == 2);   /* save as kit 3: waits for STOP */
    CHECK(act(12, 5, 4) == 1);                  /* another kit meanwhile: refused */
    CHECK(act(13, 1, 0) == 0);
    for (i = 0; i < 6; i++) { ask(4, i, 0, 0); ms(1000); drain(); }
    CHECK(cell[EC_RUN] == 0 && cell[EC_SAVE] == 0 && cell[EC_EDITED] == 0);
    h = rq_w;
    act(14, 2, 3); act(14, 2, 3);
    CHECK(rq_w == h + 1u && seq_pos == 3u && vac > 0);
    act(15, 3, 0); CHECK(rq_w == h + 2u && seq_pos == 4u);
    act(24, 4, 0); act(25, 3, 0); CHECK(seq_pos == 0u);

    /* kits: another, back to the saved one, a factory kit */
    CHECK(act(16, 5, 3) == 0 && cell[EC_SLOT] == 3 && cell[EC_P] == KIT0[3].p[0] && !cell[EC_EDITED]);
    CHECK(act(17, 5, 2) == 0 && set.kit.p[P_TIMBRE] == 99 && set.kit.cab[7].amt == -20);
    CHECK(act(18, 7, 6) == 0 && !memcmp(&set.kit, &KIT0[6], sizeof set.kit) && cell[EC_SLOT] == 2 && cell[EC_EDITED] == 1);
    CHECK(act(19, 42, 0) == 1 && act(20, 7, NKIT) == 1 && act(21, 5, NKIT) == 1);
    CHECK(act(22, 9, 19) == 0 && !memcmp(set.kit.step, KIT0[19].step, 5) && set.kit.p[P_TIMBRE] == KIT0[6].p[P_TIMBRE]);   /* its pattern */
    CHECK(act(23, 8, 8) == 0 && !memcmp(set.kit.step, KIT0[19].step, 5) && set.kit.p[P_TIMBRE] == KIT0[8].p[P_TIMBRE] &&    /* a sound */
          set.kit.p[P_SEQLEN] == KIT0[19].p[P_SEQLEN] && !memcmp(set.kit.cab, KIT0[8].cab, sizeof set.kit.cab));

    /* every factory kit is in range, and makes a sound */
    for (i = 0; i < NKIT; i++) {
        kit_t was = KIT0[i];
        uint32_t t, loud = 0;
        kit_check(&was);
        CHECK(!memcmp(&was, &KIT0[i], sizeof was) && text_w(&FONT_M, KIT_NAME[i]) <= 240);
        act(1, 5, i); act(2, 1, 1);
        for (t = 0; t < 800; t++) { web_render(45); if (web_out_buf[0] > 0.03f || web_out_buf[0] < -0.03f) loud++; }
        CHECK(loud > 5u);
        act(3, 1, 0); ms(1500);
    }

    /* the banks: a kit saved before 0.2 (alone in its blob) is still there after its neighbour 8 further on is saved */
    {
        kit_t old = KIT0[1];
        old.p[P_TIMBRE] = 42;
        blob_save(5, &old, sizeof old);
        CHECK(act(1, 5, 5) == 0 && set.kit.p[P_TIMBRE] == 42);
        CHECK(act(2, 5, 13) == 0 && set.kit.p[P_TIMBRE] == KIT0[13].p[P_TIMBRE]);
        set1(EC_P + P_TIMBRE, 43);
        CHECK(act(3, 6, 13) == 0); ms(1500); ask(4, 1, 0, 0); CHECK(cell[EC_SAVE] == 0);
        CHECK(act(4, 5, 5) == 0 && set.kit.p[P_TIMBRE] == 42);
        CHECK(act(5, 5, 21) == 0 && !memcmp(&set.kit, &KIT0[21], sizeof set.kit));
        CHECK(act(6, 5, 13) == 0 && set.kit.p[P_TIMBRE] == 43);
    }

    /* the speaker off: only the DAC's gain (platform.c), the rendered sound goes on; kept with the settings */
    CHECK(set1(EC_SPK, 0) && out_off && (set.flags & F_SPK_OFF) && set1(EC_SPK, 1) && !out_off);

    /* MIDI CCs */
    dump();
    web_midi(0xB0, 74, 11); web_midi(0xB0, 14, 127); web_midi(0xB0, 71, 5); web_midi(0xB0, 86, 64);
    web_midi(0xB0, 87, 127); web_midi(0xB0, 104, 64 + 12); web_midi(0xB0, 106, 0); web_midi(0xB0, 88, 0);
    ms(30); drain();
    CHECK(cell[P_TIMBRE] == 11 && cell[0] == 127 && cell[P_RESO] == 5 && cell[P_PDIV] == 4 && cell[P_SEQLEN] == 5 &&
          cell[EC_STEPS + 2] == 76 && cell[EC_STEPS + 4] == 0 && cell[P_QUANT] == 0);
    web_midi(0xB0, 87, 0); ms(30); drain(); CHECK(cell[P_SEQLEN] == 1);

    /* the effects: off in a factory kit, kept in the kit's spare bytes, told, saved; a kit of 0.3 has none */
    CHECK(act(39, 5, 2) == 0 && sizeof(kit_t) == 64u);   /* (0.3 reads it, and we its) */
    for (i = 0; i < NFX; i++) CHECK(fx_get(&KIT0[3], i) == FX_DEF[i]);
    web_midi(0xB0, 94, 100); web_midi(0xB0, 75, 127); web_midi(0xB0, 78, 0); web_midi(0xB0, 93, 90); ms(30); drain();
    CHECK(cell[EC_FX + X_DMIX] == 100 && cell[EC_FX + X_TIME] == 7 && cell[EC_FX + X_PING] == 0 && cell[EC_FX + X_CMIX] == 90 && vfx[X_DMIX] == 100);
    CHECK(set1(EC_FX + X_TIME, 99) && cell[EC_FX + X_TIME] == 7);
    web_midi(0xB0, 91, 50); web_midi(0xB0, 12, 9); web_midi(0xB0, 13, 8); web_midi(0xB0, 92, 127); ms(30); drain();
    CHECK(vfx[X_RMIX] == 50 && cell[EC_FX + X_SIZE] == 9 && cell[EC_FX + X_DAMP] == 8 && cell[EC_FX + X_DRIVE] == 31 && cell[EC_FX + X_TIME] == 7);
    {   /* each setting has a byte of its own, over its whole range; the rest of the kit stays */
        kit_t k = KIT0[4], c;
        uint32_t v, q;
        for (q = 0; q < NFX; q++) fx_put(&k, q, (int32_t)(FX_HI[q] - q % 2u));
        for (i = 0; i < NFX; i++) {
            for (v = 0; v <= FX_HI[i]; v++) {
                fx_put(&k, i, (int32_t)v);
                c = k; kit_check(&c); CHECK(!memcmp(&c, &k, sizeof c));
                for (q = 0; q < NFX; q++) CHECK(fx_get(&k, q) == (q == i ? v : FX_HI[q] - q % 2u));
            }
            fx_put(&k, i, (int32_t)(FX_HI[i] - i % 2u));
        }
        for (q = 0; q < NFX; q++) fx_put(&k, q, FX_DEF[q]);
        CHECK(!memcmp(&k, &KIT0[4], sizeof k));
    }
    CHECK(act(40, 5, 32) == 0 && vfx[X_DMIX] == 0 && vfx[X_CMIX] == 0 && vfx[X_DRIVE] == 0 && vfx[X_TIME] == FX_DEF[X_TIME]);
    for (i = 0; i < NCAB; i++) set1(EC_CAB + 3 * i, 0);
    set1(EC_FX + X_DMIX, 100); set1(EC_FX + X_FB, 127); set1(EC_FX + X_RMIX, 60); set1(EC_FX + X_SIZE, 127);
    act(42, 2, 0); ms(3500);                    /* one pulse: the voice is over, its echoes are not */
    CHECK(!vac && !voice_on && snd_on);
    for (i = h = 0; i < 1000; i++) { web_render(45); if (web_out_buf[0] > 0.03f || web_out_buf[1] > 0.03f) h++; }
    CHECK(h > 5u);
    CHECK(act(43, 6, 34) == 0); ms(100); ask(4, 2, 0, 0); drain();   /* SAVE hushes them, then writes */
    CHECK(cell[EC_SAVE] == 0 && !snd_on && !dl_n && !rv_n);
    CHECK(act(44, 5, 9) == 0 && vfx[X_DMIX] == 0 && act(45, 5, 34) == 0 && vfx[X_DMIX] == 100 && vfx[X_FB] == 127 && vfx[X_RMIX] == 60 && vfx[X_SIZE] == 127);
    set1(EC_FX + X_FB, 40); set1(EC_FX + X_SIZE, 60); act(46, 2, 0);
    for (i = 0; i < 14 && snd_on; i++) { ms(1000); ask(4, 3, 0, 0); drain(); }
    CHECK(i > 1u && !snd_on);                   /* and they end by themselves */
    {   /* cables to the effects: SEQUENCE opens the reverb though its MIX is 0, a step at 0 closes it; pages, knobs */
        static const uint8_t CB[3] = {1 + S_SEQ, 1 + D_XRMIX, 64 + 63};
        CHECK(act(47, 5, 10) == 0); set1(EC_STEPS, 127); set1(EC_STEPS + 1, 64);
        act(48, 2, 0); ms(300); CHECK(!rv_n && !fx_on);
        for (i = 0; i < 3u; i++) set1(EC_CAB + 21 + i, CB[i]);
        act(49, 2, 0); ms(300); CHECK(rv_n && fx_on == 1u << X_RMIX && fx_set(X_RMIX) > 115 && vfx[X_RMIX] == 0);
        act(50, 2, 1); ms(300); CHECK(fx_set(X_RMIX) == 0);
        set1(EC_CAB + 22, 1 + D_XDEPTH); set1(EC_CAB + 23, 0); set1(EC_CAB + 21, 1 + S_ENV);   /* minus: it dips, and comes back */
        act(51, 2, 0); ms(20); CHECK(fx_set(X_DEPTH) < 64); ms(8000); CHECK(fx_set(X_DEPTH) == 64 && !snd_on);
        set1(EC_CAB + 22, 1 + D_XDRIVE); set1(EC_CAB + 23, 127); set1(EC_CAB + 21, 1 + S_PULSE);   /* PULSE: 50 ms of it */
        ms(300); push(T_STEP, 0, 0); ms(45); CHECK(fx_set(X_DRIVE) > 20); ms(150); CHECK(fx_set(X_DRIVE) == 0);
        CHECK(act(53, 6, 10) == 0); ms(200); CHECK(act(54, 5, 11) == 0 && act(55, 5, 10) == 0 && set.kit.cab[7].dst == 1 + D_XDRIVE);
        CHECK(act(56, 5, 34) == 0); set1(EC_FX + X_SIZE, 60);
    }
    web_button(BTN_FX, 1); web_button(BTN_FX, 0); ms(12); CHECK(page == PG_DELAY);
    web_enc(ENC_KNOB1, 1); web_button(BTN_SEL, 1); web_button(BTN_SEL, 0); ms(12); CHECK(vfx[X_TIME] == 7 && vfx[X_PING] == 0);
    web_button(BTN_FX, 1); web_button(BTN_FX, 0); ms(12); CHECK(page == PG_CHORUS);
    web_enc(ENC_KNOB1 + 3, 5); web_enc(ENC_KNOB1 + 2, 1); ms(12); CHECK(vfx[X_CMIX] == 1 && vfx[X_PING] == 0);
    web_button(BTN_FX, 1); web_button(BTN_FX, 0); ms(12); CHECK(page == PG_REVERB);
    web_enc(ENC_KNOB1, -1); ms(12); CHECK(vfx[X_SIZE] == 59);
    web_button(BTN_FX, 1); web_button(BTN_FX, 0); ms(12); CHECK(page == PG_DRIVE);
    web_enc(ENC_KNOB1, 1); web_enc(ENC_KNOB1 + 1, 1); ms(12); CHECK(vfx[X_DRIVE] == 1 && vfx[X_CMIX] == 1 && vfx[X_RMIX] == 60);
    web_button(BTN_FX, 1); web_button(BTN_FX, 0); ms(12); CHECK(page == PG_DELAY);
    web_button(BTN_GLO, 1); web_button(BTN_GLO, 0); ms(12); CHECK(page == PG_GLOBAL);
    web_button(BTN_GLO, 1); web_button(BTN_GLO, 0); ms(12); CHECK(page == PG_OSC);
    {   /* SAVE under a drone with every effect on: down to silence without a step, written, and up again */
        float a, was = 0, step = 0, loud = 0, was_step = 0;
        uint32_t w0, q;
        act(57, 7, 5); act(58, 2, 0);
        set1(EC_FX + X_DMIX, 90); set1(EC_FX + X_CMIX, 90); set1(EC_FX + X_RMIX, 60); set1(EC_FX + X_DRIVE, 20); ms(3000); drain();
        for (i = 0; i < 44100; i++) { web_render(1); a = web_out_buf[0] - was; was = web_out_buf[0]; if (i && (a < 0 ? -a : a) > was_step) was_step = a < 0 ? -a : a; }
        w0 = web_writes; q = 0;
        save_req = 1;
        for (i = 0; i < 13230; i++) {
            web_render(1); a = web_out_buf[0] - was; was = web_out_buf[0];
            if ((a < 0 ? -a : a) > step) step = a < 0 ? -a : a;
            if (web_writes != w0 && !q) { q = 1; CHECK(was < 0.001f && was > -0.001f); }
            if (i > 8820 && (was > loud || -was > loud)) loud = was < 0 ? -was : was;
        }
        CHECK(q && !save_req && !mute && loud > 0.02f && step <= was_step * 1.2f);
        if (step > was_step * 1.2f) printf("steps %d %d (1e-6)\n", (int)(step * 1e6f), (int)(was_step * 1e6f));
        act(59, 5, 0); ms(300); drain();
    }
    dump();

    /* SAVE works for every kind of kit: cables plugged and silent, a drone that never ends (CYCLE), which is faded out
     * for it and comes back */
    for (i = 0; i < 2; i++) {
        uint32_t t, w0, loud = 0;
        act(30, 7, i ? 5 : 0); act(31, 2, 0); ms(3500);
        CHECK(set.kit.cab[0].src && snd_on == i);
        w0 = web_writes;
        act(32, 6, i ? 47 : 40); ms(200); ask(4, 1, 0, 0);
        CHECK(web_writes >= w0 + 1u && cell[EC_SAVE] == 0 && !mute);
        for (t = 0; t < 800; t++) { web_render(45); if (web_out_buf[0] > 0.01f || web_out_buf[0] < -0.01f) loud++; }
        CHECK(i ? loud > 100u : loud == 0u);
    }
    dump();

    {   /* the morph: from kit 11 to kit 17 and back, exactly; a change on the way is the new start; a saved kit is a target too */
        kit_t a, z;
        CHECK(act(60, 5, 10) == 0); kit_read(10, &a); kit_read(16, &z); CHECK(!memcmp(&a, &set.kit, sizeof a));
        CHECK(set1(EC_MTO, 16) && mo_to == 16 && !memcmp(&a, &set.kit, sizeof a) && !set.edited);
        set1(EC_MPOS, 63); CHECK(mo_pos == 63 && set.edited && memcmp(&a, &set.kit, sizeof a));
        CHECK(set.kit.p[P_PITCH] == mo_mix(a.p[P_PITCH], z.p[P_PITCH], 63) && vp[P_PITCH] == set.kit.p[P_PITCH]);
        for (i = 0; i < NP; i++) if (MORPH_FLIP(i)) CHECK(set.kit.p[i] == a.p[i]);
        set1(EC_MPOS, 64); for (i = 0; i < NP; i++) if (MORPH_FLIP(i)) CHECK(set.kit.p[i] == z.p[i]);
        for (i = 0; i < 128; i++) { kit_t c; morph(16, i); c = set.kit; kit_check(&c); CHECK(!memcmp(&c, &set.kit, sizeof c)); }
        CHECK(!memcmp(&z, &set.kit, sizeof z));
        web_midi(0xB0, 9, 0); ms(30); CHECK(mo_pos == 0 && !memcmp(&a, &set.kit, sizeof a));
        set1(EC_MPOS, 90); set1(EC_P + P_PITCH, 45); CHECK(mo_pos == 0 && set.kit.p[P_PITCH] == 45); a = set.kit;
        web_button(BTN_HOME, 1); web_button(BTN_HOME, 0); ms(12); CHECK(page == PG_PATCH);
        web_button(BTN_HOME, 1); web_button(BTN_HOME, 0); ms(12); CHECK(page == PG_MORPH);
        web_enc(ENC_KNOB1 + 1, 1); ms(12); CHECK(mo_pos == 1);
        web_enc(ENC_KNOB1 + 1, -1); ms(12); CHECK(mo_pos == 0 && !memcmp(&a, &set.kit, sizeof a));
        web_enc(ENC_KNOB1, 1); ms(12); CHECK(mo_to == 16+1);
        web_button(BTN_HOME, 1); web_button(BTN_HOME, 0); ms(12); CHECK(page == PG_PATCH);
        set1(EC_MPOS, 127); CHECK(act(61, 5, 10) == 0 && !mo_pos && !set.edited);   /* another kit: a new start */
    }
    {   /* the oscilloscope: nothing yet, then 160 points; loud after a hit */
        uint8_t dv = 4; uint32_t lo = 127, hi = 0, m;
        act(62, 2, 0);
        CHECK(ask(6, 20, &dv, 1) == 7); act(63, 2, 0);
        m = ask(6, 21, &dv, 1); CHECK(m == 7u + SC_N);
        for (i = 0; i < SC_N; i++) { if (rep[6 + i] < lo) lo = rep[6 + i]; if (rep[6 + i] > hi) hi = rep[6 + i]; }
        CHECK(hi > 64u && lo < 64u);
        CHECK(act(64, 5, 0) == 0); ms(4000); dump();
    }

    /* what the page holds is what the FM-1 has; no message was lost */
    for (i = 0; i < EC_N; i++) CHECK(i == EC_STEP || cell[i] == ed_get(i));
    CHECK(!push_gap);

    /* not asked any more: silence, also when the panel is used; a strange frame gets no answer */
    ms(3500); drain();
    h = pushes; web_enc(ENC_KNOB1, 3); ms(100); drain();
    CHECK(pushes == h);
    { uint8_t *b = web_sx_buf(); b[0] = 0xF0; b[1] = 0x7D; b[2] = 'X'; b[3] = 'D'; b[4] = 0; b[5] = 1; b[6] = 0xF7; web_sx_in(7); }
    rep_n = 0; ms(20); drain(); CHECK(!rep_n && !sx_frame_len);

    printf(fails ? "%d FAILED\n" : "editor protocol and MIDI CCs: ok\n", fails);
    return fails != 0;
}

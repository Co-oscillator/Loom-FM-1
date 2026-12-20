/* SPDX-License-Identifier: GPL-3.0-only
 * Host test of the USB sampling recorder (usb.c UAC OUT ring + usb_sample_ctrl.c): slot erase,
 * 44.1 kHz stereo -> 22.05 kHz mono IMA ADPCM, page writes, CRC/header commit, auto-stop,
 * discard/error paths and the 2 KiB ring overrun; plus the panel's control-surface button CC
 * map and ALGO/SELECT/PRESETS relative-step encoders (panel.c FELUCCA_CTL). No hardware:
 * simulated NOR flash. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

static uint8_t sim_flash[0x100000];
static uint32_t sim_erases, sim_writes;
#define SMP_USER_XIP(k) (const uint8_t *)(sim_flash + 0xA0000u + (k) * 0x14000u)
#define FELUCCA_UAC 1
#define FELUCCA_UAC_OUT 1
#define main hostsim_main
#include "hostsim.c"
#undef main

static uint8_t flash_ok = 1;
static struct { uint8_t force; uint32_t head_sig; } ui;
static char last_msg[32];
static int sim_busy;

static void ui_message(const char *s)
{
    strncpy(last_msg, s, sizeof last_msg - 1u);
    last_msg[sizeof last_msg - 1u] = 0;
}
static int transport_busy(void) { return sim_busy; }
static void fm1_wdt_feed(void) {}
static void fm1_irq_off(void) {}
static void fm1_irq_on(void) {}
static void audio_silence(void) {}

static int fl_erase4k(uint32_t off, uint32_t *took)
{
    if (off < 0xA0000u || off >= 0xDC000u || (off & 0xFFFu))
        return -1;
    memset(sim_flash + off, 0xFF, 4096u);
    sim_erases++;
    *took = 40u;
    return 0;
}
static int fl_write(uint32_t off, const uint8_t *src, uint32_t n)
{
    while (n) {
        uint32_t chunk = 256u - (off & 0xFFu);
        if (chunk > n)
            chunk = n;
        if (off < 0xA0000u || off + chunk > 0xDC000u)
            return -1;
        for (uint32_t i = 0; i < chunk; i++) {
            if (sim_flash[off + i] != 0xFFu)
                return -2;                              /* NOR overprogram */
            sim_flash[off + i] = src[i];
        }
        sim_writes++;
        off += chunk;
        src += chunk;
        n -= chunk;
    }
    return 0;
}
static void fl_inval(uint32_t off, uint32_t len) { (void)off; (void)len; }
static uint32_t st_crc32_add(uint32_t c, const void *p, uint32_t n)
{
    static const uint32_t T[16] = {
        0x00000000u, 0x1DB71064u, 0x3B6E20C8u, 0x26D930ACu, 0x76DC4190u, 0x6B6B51F4u, 0x4DB26158u, 0x5005713Cu,
        0xEDB88320u, 0xF00F9344u, 0xD6D6A3E8u, 0xCB61B38Cu, 0x9B64C2B0u, 0x86D3D2D4u, 0xA00AE278u, 0xBDBDF21Cu};
    const uint8_t *b = p;
    while (n--) {
        c ^= *b++;
        c = (c >> 4) ^ T[c & 15u];
        c = (c >> 4) ^ T[c & 15u];
    }
    return c;
}

#define FELUCCA_FLASH 1
#include "../firmware/src/usb_sample_ctrl.c"

/* Control-surface mapping (panel.c FELUCCA_CTL): buttons FX..SEQ, ALGO/SELECT/PRESETS steps. */
enum { NPALETTES = 1 };
enum { UI_GREY_INDEX = 0 };
static int32_t fm1_enc_take(uint32_t e) { (void)e; return 0; }
static uint32_t palette_from_stored(uint32_t v) { return v; }
static void palette_set(uint32_t p) { (void)p; }
#define FELUCCA_CTL 1
#include "../firmware/src/panel.c"

static int fails;
static void check(const char *what, int ok)
{
    printf("usb_sample: %-62s %s\n", what, ok ? "ok" : "FAIL");
    fails += !ok;
}

static uint16_t rd16(const uint8_t *p) { return (uint16_t)(p[0] | p[1] << 8); }
static uint32_t rd32(const uint8_t *p) { return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }

/* independent IMA ADPCM decode of the slot payload for a sanity check of the recording */
static int32_t dec_pred, dec_idx;
static int32_t dec_step(uint32_t code)
{
    int32_t step = IMA_STEP[dec_idx], vd = step >> 3;
    if (code & 4u) vd += step;
    if (code & 2u) vd += step >> 1;
    if (code & 1u) vd += step >> 2;
    dec_pred += (code & 8u) ? -vd : vd;
    if (dec_pred > 32767) dec_pred = 32767;
    if (dec_pred < -32768) dec_pred = -32768;
    dec_idx += IMA_IDX[code & 7u];
    if (dec_idx < 0) dec_idx = 0;
    if (dec_idx > 88) dec_idx = 88;
    return dec_pred;
}

static double mkframe(int frame, int16_t *l, int16_t *r)
{
    double ph = 2.0 * 3.14159265358979323846 * 1000.0 * (double)frame / 44100.0;
    *l = (int16_t)(10000.0 * sin(ph));
    *r = (int16_t)(10000.0 * sin(ph + 0.2));
    return (double)*l + (double)*r;
}

static void feed_packets(int n_pkts, int *frame)
{
    uint8_t pkt[180];
    for (int p = 0; p < n_pkts; p++) {
        for (int i = 0; i < 45; i++, (*frame)++) {
            int16_t l, r;
            mkframe(*frame, &l, &r);
            pkt[4 * i] = (uint8_t)l;
            pkt[4 * i + 1] = (uint8_t)((uint16_t)l >> 8);
            pkt[4 * i + 2] = (uint8_t)r;
            pkt[4 * i + 3] = (uint8_t)((uint16_t)r >> 8);
        }
        uac_out_take(pkt, 180);
        usb_rec_poll();
    }
}

int main(void)
{
    uint32_t base = 0xA0000u;
    int frame = 0;
    memset(sim_flash, 0xFF, sizeof sim_flash);
    fm1_ms = 1000;
    usb.up = 1;
    usb.config = 1;
    usb.suspended = 0;
    uac_out.alt = 1;

    last_msg[0] = 0;
    ctl_surface = 1;
    usb_rec_open();
    check("open refused when control-surface mode is on", !usb_rec_view());
    ctl_surface = 0;
    usb_rec_open();
    check("open enters the idle sampling overlay", usb_rec_view() && usb_rec.state == USB_REC_IDLE);

    /* erase + arm */
    usb_rec_close();
    usb_rec_open();
    usb_rec_slot_step(1);
    check("KNOB 1 selects USR2", usb_rec.slot == 1u);
    usb_rec_slot_step(-1);
    sim_busy = 1;
    check("refuse to sample while the transport is busy", !usb_rec_begin() && usb_rec.state == USB_REC_IDLE);
    sim_busy = 0;
    uint32_t erases0 = sim_erases;
    check("begin erases the target slot and arms capture", usb_rec_begin() && usb_rec.state == USB_REC_RECORDING &&
          sim_erases - erases0 == 20u && uac_out.sink == 1u && sim_flash[base] == 0xFFu);

    /* feed ~1/2 s: 245 packets = 11025 stereo frames = 5512.5 -> 5512 mono samples (odd at end) */
    feed_packets(245, &frame);
    check("records samples through the ring", usb_rec.samples >= 5400u && usb_rec.samples <= 5513u);
    check("no header or partial flash page committed during recording", sim_flash[base] == 0xFFu &&
          usb_rec.data_len >= 2700u && rec.written + rec.page_fill == usb_rec.data_len);
    uac_out.alt = 0;
    usb_rec_poll();
    check("host stream close auto-finishes the take", usb_rec.state == USB_REC_READY && uac_out.sink == 0u);
    uint32_t samples = usb_rec.samples, dlen = usb_rec.data_len;
    check("pending odd nibble padded into the data length", dlen == (samples + 1u) / 2u &&
          rec.written == dlen);

    /* save -> header commit + scan */
    usb_rec_save();
    check("save writes the slot header and marks the slot used", usb_rec.state == USB_REC_OFF && usr_nz[0] == 1u);
    const smp_user_hdr_t *h = (const smp_user_hdr_t *)(sim_flash + base);
    check("header magic/version/nz/name/data_len", h->magic == SMP_USER_MAGIC && h->version == 1u && h->nz == 1u &&
          h->data_len == dlen && h->name[0] == 'U' && h->name[3] == ' ' && h->name[7] == 'E');
    check("header CRC matches the payload (incremental pages + final partial)",
          h->crc == ~st_crc32_add(0xFFFFFFFFu, sim_flash + base + SMP_USER_DATA, dlen));
    check("zone covers the recorded material", h->zone[0].off == 0u && h->zone[0].n == samples &&
          h->zone[0].ls == 0u && h->zone[0].le == samples - 1u && h->zone[0].rate == 32768u &&
          h->zone[0].root16 == 960 && h->zone[0].lo == 0u && h->zone[0].hi == 127u && !h->zone[0].looped);
    check("smp_user_scan accepts the saved slot", usr_zone[0][0].n == samples && usr_zone[0][0].rate == 32768u);

    /* decode a stretch and correlate with the downmixed/decimated input tone */
    dec_pred = 0;
    dec_idx = 0;
    double err2 = 0.0, ref2 = 0.0;
    uint32_t ncheck = samples < 4000u ? samples : 4000u;
    for (uint32_t i = 0; i < ncheck; i++) {
        uint8_t b = sim_flash[base + SMP_USER_DATA + (i >> 1)];
        uint32_t code = (i & 1u) ? (b >> 4) : (b & 15u);
        int32_t y = dec_step(code);
        /* expected: frame pair averages of (L+R)/2 */
        double ref = 0.0;
        for (uint32_t j = 0; j < 2u; j++) {
            int16_t l, r;
            mkframe((int)(2u * i + j), &l, &r);
            ref += ((double)l + (double)r) / 2.0;
        }
        ref /= 2.0;
        double e = (double)y - ref;
        err2 += e * e;
        ref2 += ref * ref;
    }
    double snr = 10.0 * log10(ref2 / (err2 + 1e-9));
    printf("usb_sample: decoded %u samples, ADPCM check SNR %.1f dB\n", ncheck, snr);
    check("ADPCM data decodes to the input tone (byte order, decimation, encoder state)", snr > 20.0);

    /* discard a short take and leave the slot empty */
    usb_rec_open();
    usb_rec_slot_step(0);                               /* USR1 */
    check("reopen selects USR1", usb_rec.slot == 0u);
    check("begin overwrites/erases an existing slot", usb_rec_begin() && usr_nz[0] == 0u && sim_flash[base] == 0xFFu);
    feed_packets(2, &frame);
    usb_rec_stop();
    check("a take shorter than the minimum is rejected", usb_rec.state == USB_REC_ERROR && usb_rec.err == USB_REC_E_SHORT);
    usb_rec_discard();
    check("discard returns to idle and keeps the slot empty", usb_rec.state == USB_REC_IDLE && !usr_nz[0] && sim_flash[base] == 0xFFu);
    usb_rec_close();
    check("close leaves the overlay", !usb_rec_view());

    /* ring overrun while recording sets drop and fails the take */
    usb_rec_open();
    usb_rec_slot_step(-2);                              /* USR1 (wrap) */
    usb_rec.slot = 0;
    usb_rec_begin();
    uint8_t zero[180];
    memset(zero, 0, sizeof zero);
    for (uint32_t i = 0; i < 60u; i++)                  /* 60 * 45 = 2700 frames > 2048 ring */
        uac_out_take(zero, 180);
    check("ring overflow sets the drop flag", uac_out.drop == 1u);
    usb_rec_poll();
    check("drop during recording fails the take with OVERRUN", usb_rec.state == USB_REC_ERROR && usb_rec.err == USB_REC_E_OVERRUN);
    usb_rec_discard();
    usb_rec_close();
    check("slot remains empty after the failed take", !usr_nz[0] && sim_flash[base] == 0xFFu);

    /* control-surface button CCs and the ALGO / SELECT / PRESETS encoder-step mappings */
    memset(&usb, 0, sizeof usb);
    usb.config = 1;
    mo_r = mo_w = 0;
    panel_init();
    ctl_surface_set(1);
    check("control-surface mode switches the UAC OUT sink to pass-through", ctl_surface && uac_out.sink == 2u);
    {
        static const uint8_t want[NB] = {102, 0, 105, 106, 107, 108, 103, 104, 109, 112, 110, 111, 0, 0};
        int map_ok = 1;
        for (uint32_t b = 0; b < NB; b++) {
            uint32_t bit = 1u << panel.btn[b];
            if (!want[b]) {
                fm1_in.buttons = bit;
                ctl_surface_buttons(bit);
                ctl_surface_buttons(0);
                map_ok &= mo_r == mo_w;
                continue;
            }
            fm1_in.buttons = bit;
            ctl_surface_buttons(bit);
            int hit = mo_r != mo_w && midi_out_q[mo_r % MQ] == (0x0Bu | 0xB0u << 8 | (uint32_t)want[b] << 16 | 127u << 24);
            mo_r = mo_w;
            fm1_in.buttons = 0;
            ctl_surface_buttons(0);
            int rel = mo_r != mo_w && midi_out_q[mo_r % MQ] == (0x0Bu | 0xB0u << 8 | (uint32_t)want[b] << 16);
            mo_r = mo_w;
            map_ok &= hit && rel;
        }
        check("control-surface buttons map to CC 102..112; OCT- / OCT+ emit nothing", map_ok);
        {
            static const struct { int32_t steps; uint8_t value; } cases[] = {
                {1, 65}, {-1, 63}, {4, 68}, {-100, 0}, {100, 127}
            };
            static const struct { uint32_t role; uint32_t cc; const char *name; } encs[] = {
                {EN_ALGO, 30u, "ALGO"}, {EN_SELECT, 31u, "SELECT"}, {EN_PRESET, 32u, "PRESETS"}
            };
            for (uint32_t e = 0; e < sizeof encs / sizeof encs[0]; e++) {
                int enc_ok = 1;
                for (uint32_t k = 0; k < sizeof cases / sizeof cases[0]; k++) {
                    mo_r = mo_w = 0;
                    ctl_surface_enc(encs[e].role, cases[k].steps);
                    enc_ok &= mo_r != mo_w && midi_out_q[mo_r % MQ] ==
                              (0x0Bu | 0xB0u << 8 | encs[e].cc << 16 | (uint32_t)cases[k].value << 24);
                    mo_r = mo_w;
                }
                char what[96];
                snprintf(what, sizeof what,
                         "control-surface %s encoder emits relative steps on CC %u (64 + steps)",
                         encs[e].name, (unsigned)encs[e].cc);
                check(what, enc_ok);
            }
        }
    }
    ctl_surface_set(0);
    check("leaving control-surface mode stops pass-through and CC output", !ctl_surface && uac_out.sink == 0u);
    fm1_in.buttons = 0;
    ctl_surface_buttons(1u << panel.btn[B_OCTUP]);
    check("buttons emit nothing while control-surface mode is off", mo_r == mo_w);

    printf(fails ? "USB SAMPLE TEST FAILED (%d)\n" : "usb_sample: all ok\n", fails);
    return fails != 0;
}

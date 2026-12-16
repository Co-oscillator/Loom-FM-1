/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* USB sampling (non-control-surface mode): record the UAC OUT stereo 44.1 kHz stream into
 * one of the three user sample slots (USR1..USR3). The incoming stream is mixed to mono,
 * decimated 2:1 to 22.05 kHz and IMA ADPCM encoded (same slot format as the web uploader);
 * data streams to flash in 256-byte pages while recording. The target slot's header sector
 * is erased first, so a cancelled or failed take leaves the slot empty.
 *
 * Included after storage.c (flash helpers + CRC) and ui.c (ui_message / transport_busy). */
#if FELUCCA_UAC_OUT

#define USB_REC_DATA_MAX (SMP_USER_SIZE - SMP_USER_DATA)
#define USB_REC_SAMPLES_MAX (USB_REC_DATA_MAX * 2u)
_Static_assert(USB_REC_SLOTS == SMP_USER_SLOTS, "the recorder uses the user sample slots");
_Static_assert(USB_REC_DATA_MAX == 81408u, "user slot payload");

static struct {
    int16_t pred;
    uint8_t idx;
    uint8_t nib;
    uint8_t have_nib;
    uint8_t decim_have;
    int16_t decim_prev;
    uint32_t page_fill;
    uint32_t written;
    uint32_t crc_run;
    uint32_t last_level_ms;
} rec;
#ifndef REC_POOL
#ifdef __APPLE__
#define REC_POOL
#else
#define REC_POOL __attribute__((section(".pool")))
#endif
#endif
static uint8_t rec_page[256] __attribute__((aligned(4))) REC_POOL;
static smp_user_hdr_t usb_rec_hdr __attribute__((aligned(4))) REC_POOL;

static uint32_t usb_rec_base(uint32_t slot) { return SMP_USER_BASE + slot * SMP_USER_SIZE; }

static void usb_rec_clear_ram(uint32_t k)
{
    uint32_t i;
    fm1_irq_off();
    usr_nz[k] = 0;
    for (i = 0; i < 16u; i++)
        usr_zone[k][i].n = 0;
    smp_user_gen++;
    fm1_irq_on();
}

#if FELUCCA_FLASH
static int rec_flush(uint32_t len)
{
    uint32_t off = usb_rec_base(usb_rec.slot) + SMP_USER_DATA + rec.written;
    if (!len)
        return 1;
    rec.crc_run = st_crc32_add(rec.crc_run, rec_page, len);
    if (fl_write(off, rec_page, len))
        return 0;
    rec.written += len;
    return 1;
}

static int usb_rec_erase_slot(uint32_t k)
{
    uint32_t base = usb_rec_base(k), i, took;
    panic_req = 0xFFu;                                /* release voices that were on the slot */
    usb_rec_clear_ram(k);
    fl_inval(base, SMP_USER_SIZE);
    for (i = 0; i < SMP_USER_SIZE / 0x1000u; i++) {
        audio_silence();
        if (fl_erase4k(base + i * 0x1000u, &took))
            return 0;
        fm1_wdt_feed();
    }
    smp_user_scan(k);
    return 1;
}
#endif

static int rec_put_byte(uint8_t b)
{
    rec_page[rec.page_fill++] = b;
    if (rec.page_fill == 256u) {
#if FELUCCA_FLASH
        if (!rec_flush(256u))
            return 0;
#endif
        rec.page_fill = 0;
    }
    return 1;
}

static int rec_sample(int32_t x)
{
    int32_t step = IMA_STEP[rec.idx <= 88u ? rec.idx : 88u];
    int32_t diff = x - rec.pred;
    uint32_t code = 0;
    int32_t vd;
    if (diff < 0) {
        code = 8u;
        diff = -diff;
    }
    vd = step >> 3;
    if (diff >= step) {
        code |= 4u;
        diff -= step;
        vd += step;
    }
    if (diff >= (step >> 1)) {
        code |= 2u;
        diff -= step >> 1;
        vd += step >> 1;
    }
    if (diff >= (step >> 2)) {
        code |= 1u;
        vd += step >> 2;
    }
    rec.pred = (int16_t)clamp(rec.pred + ((code & 8u) ? -vd : vd), -32768, 32767);
    rec.idx = (uint8_t)clamp((int32_t)rec.idx + IMA_IDX[code & 7u], 0, 88);
    if (!rec.have_nib) {
        rec.nib = (uint8_t)code;
        rec.have_nib = 1;
    } else {
        rec.have_nib = 0;
        if (!rec_put_byte((uint8_t)(rec.nib | (code << 4))))
            return 0;
    }
    usb_rec.samples++;
    return 1;
}

static int rec_frame(int16_t l, int16_t r)
{
    int32_t mono = ((int32_t)l + (int32_t)r) >> 1;
    int32_t s;
    if (!rec.decim_have) {
        rec.decim_have = 1;
        rec.decim_prev = (int16_t)mono;
        return 1;
    }
    rec.decim_have = 0;
    s = ((int32_t)rec.decim_prev + mono) >> 1;
    return rec_sample(s);
}

static void usb_rec_stop_sink(void)
{
    fm1_irq_off();
    uac_out_sink(0);
    fm1_irq_on();
}

static void usb_rec_fail(uint8_t err)
{
    usb_rec_stop_sink();
    usb_rec.state = USB_REC_ERROR;
    usb_rec.err = err;
    ui.force = 1;
}

static void usb_rec_finish(void)                       /* RECORDING -> READY (or ERROR) */
{
    int ok = 1;
    if (usb_rec.state != USB_REC_RECORDING)
        return;
    if (rec.have_nib) {
        rec.have_nib = 0;
        if (!rec_put_byte(rec.nib))
            ok = 0;
    }
    if (ok && rec.page_fill) {
        uint32_t fill = rec.page_fill;
#if FELUCCA_FLASH
        if (!rec_flush(fill))
            ok = 0;
        else
#endif
            rec.page_fill = 0;
    }
    usb_rec_stop_sink();
    usb_rec.data_len = rec.written;
    if (!ok) {
        usb_rec.state = USB_REC_ERROR;
        usb_rec.err = USB_REC_E_FLASH;
    } else if (usb_rec.samples < 64u) {
        usb_rec.state = USB_REC_ERROR;
        usb_rec.err = USB_REC_E_SHORT;
    } else {
        usb_rec.state = USB_REC_READY;
    }
    ui.force = 1;
}

static void usb_rec_open(void)
{
#if FELUCCA_FLASH
    if (ctl_surface) {
        ui_message("CTL SURFACE ON");
        return;
    }
    if (!flash_ok) {
        ui_message("FLASH UNAVAILABLE");
        return;
    }
#else
    ui_message("FLASH UNAVAILABLE");
    return;
#endif
    if (usb_rec.state != USB_REC_OFF)
        return;
    if (usb_rec.slot >= USB_REC_SLOTS)
        usb_rec.slot = 0;
    usb_rec.state = USB_REC_IDLE;
    usb_rec.err = USB_REC_E_NONE;
    usb_rec.clip = 0;
    usb_rec.samples = usb_rec.data_len = usb_rec.start_ms = 0;
    usb_rec.level_l = usb_rec.level_r = 0;
    ui.force = 1;
}

static void usb_rec_slot_step(int32_t steps)
{
    int32_t s;
    if (usb_rec.state != USB_REC_IDLE || !steps)
        return;
    s = (int32_t)usb_rec.slot + steps;
    while (s < 0)
        s += (int32_t)USB_REC_SLOTS;
    while (s >= (int32_t)USB_REC_SLOTS)
        s -= (int32_t)USB_REC_SLOTS;
    usb_rec.slot = (uint8_t)s;
    ui.force = 1;
}

static int usb_rec_begin(void)
{
    if (usb_rec.state != USB_REC_IDLE && usb_rec.state != USB_REC_CONFIRM)
        return 0;
    if (ctl_surface) {
        ui_message("CTL SURFACE ON");
        return 0;
    }
#if FELUCCA_FLASH
    if (!flash_ok) {
        ui_message("FLASH UNAVAILABLE");
        return 0;
    }
    if (transport_busy()) {
        ui_message("STOP TO SAMPLE");
        return 0;
    }
    if (usb_rec.slot >= USB_REC_SLOTS || usb_rec.slot >= SMP_USER_SLOTS)
        return 0;
    if (!usb_rec_erase_slot(usb_rec.slot)) {
        usb_rec.state = USB_REC_ERROR;
        usb_rec.err = USB_REC_E_ERASE;
        ui.force = 1;
        return 0;
    }
    memset(&rec, 0, sizeof rec);
    rec.crc_run = 0xFFFFFFFFu;
    rec.last_level_ms = fm1_ms;
    usb_rec.samples = usb_rec.data_len = usb_rec.start_ms = 0;
    usb_rec.clip = 0;
    usb_rec.err = USB_REC_E_NONE;
    usb_rec.level_l = usb_rec.level_r = 0;
    fm1_irq_off();
    uac_out_sink(1u);
    fm1_irq_on();
    usb_rec.state = USB_REC_RECORDING;
    ui.force = 1;
    return 1;
#else
    ui_message("FLASH UNAVAILABLE");
    return 0;
#endif
}

static void usb_rec_stop(void)
{
    if (usb_rec.state == USB_REC_RECORDING)
        usb_rec_finish();
}

static void usb_rec_save(void)
{
#if FELUCCA_FLASH
    uint32_t k = usb_rec.slot;
    if (usb_rec.state != USB_REC_READY || k >= SMP_USER_SLOTS)
        return;
    memset(&usb_rec_hdr, 0, sizeof usb_rec_hdr);
    usb_rec_hdr.magic = SMP_USER_MAGIC;
    usb_rec_hdr.version = 1;
    usb_rec_hdr.nz = 1;
    usb_rec_hdr.name[0] = 'U';
    usb_rec_hdr.name[1] = 'S';
    usb_rec_hdr.name[2] = 'B';
    usb_rec_hdr.name[3] = ' ';
    usb_rec_hdr.name[4] = 'T';
    usb_rec_hdr.name[5] = 'A';
    usb_rec_hdr.name[6] = 'K';
    usb_rec_hdr.name[7] = 'E';
    usb_rec_hdr.data_len = rec.written;
    usb_rec_hdr.crc = ~rec.crc_run;
    usb_rec_hdr.zone[0].off = 0;
    usb_rec_hdr.zone[0].n = usb_rec.samples;
    usb_rec_hdr.zone[0].ls = 0;
    usb_rec_hdr.zone[0].le = usb_rec.samples - 1u;
    usb_rec_hdr.zone[0].rate = 32768u;                 /* 22050 / 44100, Q16 */
    usb_rec_hdr.zone[0].root16 = 60 * 16;
    usb_rec_hdr.zone[0].pred = 0;
    usb_rec_hdr.zone[0].idx = 0;
    usb_rec_hdr.zone[0].lo = 0;
    usb_rec_hdr.zone[0].hi = 127;
    if (fl_write(usb_rec_base(k), (const uint8_t *)&usb_rec_hdr, sizeof usb_rec_hdr)) {
        usb_rec.state = USB_REC_ERROR;
        usb_rec.err = USB_REC_E_FLASH;
        ui.force = 1;
        return;
    }
    smp_user_scan(k);
    if (!usr_nz[k]) {
        usb_rec.state = USB_REC_ERROR;
        usb_rec.err = USB_REC_E_FLASH;
        ui.force = 1;
        return;
    }
    usb_rec.state = USB_REC_OFF;
    usb_rec.samples = usb_rec.data_len = usb_rec.start_ms = 0;
    usb_rec.level_l = usb_rec.level_r = 0;
    ui.force = 1;
    ui_message("SAMPLE SAVED");
#else
    ui_message("FLASH UNAVAILABLE");
#endif
}

static void usb_rec_discard(void)                     /* RECORDING / READY / ERROR / CONFIRM -> IDLE */
{
    uint8_t st = usb_rec.state;
    if (st == USB_REC_RECORDING)
        usb_rec_stop_sink();
    if (st == USB_REC_RECORDING || st == USB_REC_READY || st == USB_REC_ERROR) {
        if (usb_rec.slot < SMP_USER_SLOTS)
            smp_user_scan(usb_rec.slot);
    }
    usb_rec.state = USB_REC_IDLE;
    usb_rec.err = USB_REC_E_NONE;
    usb_rec.clip = 0;
    usb_rec.samples = usb_rec.data_len = usb_rec.start_ms = 0;
    usb_rec.level_l = usb_rec.level_r = 0;
    ui.force = 1;
}

static void usb_rec_close(void)
{
    uint8_t st = usb_rec.state;
    if (st == USB_REC_OFF)
        return;
    if (st == USB_REC_RECORDING)
        usb_rec_stop_sink();
    if (st == USB_REC_RECORDING || st == USB_REC_READY || st == USB_REC_ERROR) {
        if (usb_rec.slot < SMP_USER_SLOTS)
            smp_user_scan(usb_rec.slot);
    }
    usb_rec.state = USB_REC_OFF;
    usb_rec.err = USB_REC_E_NONE;
    usb_rec.clip = 0;
    usb_rec.samples = usb_rec.data_len = usb_rec.start_ms = 0;
    usb_rec.level_l = usb_rec.level_r = 0;
    ui.force = 1;
    ui.head_sig = ~0u;
}

static void usb_rec_poll(void)                         /* main loop + its idle wait: drain the USB ring */
{
    uint32_t r;
    if (usb_rec.state != USB_REC_RECORDING)
        return;
    if (ctl_surface) {                                 /* mode changed under the overlay: abort the take */
        usb_rec_discard();
        usb_rec_close();
        ui_message("CTL SURFACE ON");
        return;
    }
    if ((!usb.up || !usb.config || usb.suspended) && usb_rec.samples) {
        usb_rec_fail(USB_REC_E_USB);
        return;
    }
    r = uac_out.r;
    for (;;) {
        uint32_t w = uac_out.w, n, end;
        if (r == w)
            break;
        n = w - r;
        if (n > 512u)
            n = 512u;
        end = r + n;
        while (r != end) {
            uint32_t f = uac_out_ring[r & (UAC_OUT_N - 1u)];
            int16_t l = (int16_t)f, rr = (int16_t)(f >> 16);
            r++;
            uac_out.r = r;                             /* publish room before a flash wait can add packets */
            if (usb_rec.samples >= USB_REC_SAMPLES_MAX)
                break;
            if (!rec_frame(l, rr)) {
                usb_rec_fail(USB_REC_E_FLASH);
                return;
            }
            if (usb_rec.samples && !usb_rec.start_ms)
                usb_rec.start_ms = fm1_ms;
        }
        if (usb_rec.samples >= USB_REC_SAMPLES_MAX) {
            usb_rec_finish();
            return;
        }
        if (uac_out.drop) {
            usb_rec_fail(USB_REC_E_OVERRUN);
            return;
        }
        if (n < 512u)
            break;
    }
    if (uac_out.drop) {
        usb_rec_fail(USB_REC_E_OVERRUN);
        return;
    }
    if (!uac_out.alt && usb_rec.samples) {             /* host closed the stream: finish the take */
        usb_rec_finish();
        return;
    }
    usb_rec.data_len = rec.written + rec.page_fill;
    if ((int32_t)(fm1_ms - rec.last_level_ms) >= 30) {
        uint32_t pl, pr;
        rec.last_level_ms = fm1_ms;
        fm1_irq_off();
        pl = uac_out.peak_l;
        pr = uac_out.peak_r;
        uac_out.peak_l = uac_out.peak_r = 0;
        fm1_irq_on();
        if (pl >= 32767u || pr >= 32767u)
            usb_rec.clip = 1;
        usb_rec.level_l = pl > usb_rec.level_l ? pl : usb_rec.level_l - (usb_rec.level_l >> 2) - (usb_rec.level_l ? 1u : 0u);
        usb_rec.level_r = pr > usb_rec.level_r ? pr : usb_rec.level_r - (usb_rec.level_r >> 2) - (usb_rec.level_r ? 1u : 0u);
    }
}
#endif

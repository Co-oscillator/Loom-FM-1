/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* LED-less USB sampling overlay (MENU > AUDIO > USB SAMPLE): closed by default; opened by
 * usb_rec_open(). Included after ui_draw.c, before ui_input.c. */
#if FELUCCA_UAC_OUT
#define USB_REC_UI_MAXS ((SMP_USER_SIZE - SMP_USER_DATA) * 2u)

static void usb_ui_time(char *b, uint32_t samples)
{
    uint32_t tenths = samples / 2205u, n;
    fmt_int(b, (int32_t)(tenths / 10u));
    n = str_len(b);
    b[n++] = '.';
    b[n++] = (char)('0' + (int32_t)(tenths % 10u));
    b[n] = 0;
}

static void usb_ui_input(uint32_t pressed, uint32_t notes)
{
    uint32_t st = usb_rec.state;
    int32_t s;
    int rec, save, octp, octm, home;
    (void)notes;
    if (ui.msg_t && !--ui.msg_t) {                     /* overlay owns the message timers */
        if (ui.msg2[0]) {
            str_cpy(ui.msg, ui.msg2, sizeof ui.msg);
            ui.msg2[0] = 0;
            ui.msg_t = 60;
        }
    }
    s = panel_enc(EN_K1);
    panel_enc(EN_K2);
    panel_enc(EN_K3);
    panel_enc(EN_K4);
    panel_enc(EN_PRESET);
    panel_enc(EN_ALGO);
    panel_enc(EN_SELECT);
    rec = (pressed >> panel.btn[B_REC]) & 1u;
    save = (pressed >> panel.btn[B_SAVE]) & 1u;
    octp = (pressed >> panel.btn[B_OCTUP]) & 1u;
    octm = (pressed >> panel.btn[B_OCTDN]) & 1u;
    home = (pressed >> panel.btn[B_HOME]) & 1u;
    if (ctl_surface) {                                 /* USB audio is pass-through only in control-surface mode */
        usb_rec_discard();
        usb_rec_close();
        ui_message("CTL SURFACE ON");
        song.grid = 2;
        return;
    }
    switch (st) {
    case USB_REC_IDLE:
        if (s)
            usb_rec_slot_step(s);
        if (rec || octp) {
            if (usb_rec.slot < SMP_USER_SLOTS && usr_nz[usb_rec.slot]) {
                usb_rec.state = USB_REC_CONFIRM;
                ui.force = 1;
            } else
                usb_rec_begin();
        } else if (octm || home)
            usb_rec_close();
        break;
    case USB_REC_CONFIRM:
        if (rec || octp)
            usb_rec_begin();
        else if (octm || home) {
            usb_rec.state = USB_REC_IDLE;
            ui.force = 1;
        }
        break;
    case USB_REC_RECORDING:
        if (rec || octp)
            usb_rec_stop();
        else if (octm)
            usb_rec_discard();
        break;
    case USB_REC_READY:
        if (save || octp)
            usb_rec_save();
        else if (octm)
            usb_rec_discard();
        break;
    case USB_REC_ERROR:
        if (rec || save || octp || octm || home)
            usb_rec_discard();
        break;
    }
    song.grid = 2;                                     /* the keys are silent under the overlay */
}

static const char *usb_ui_error(uint8_t err)
{
    switch (err) {
    case USB_REC_E_SHORT: return "TAKE TOO SHORT";
    case USB_REC_E_USB: return "USB DISCONNECTED";
    case USB_REC_E_OVERRUN: return "USB OVERRUN";
    case USB_REC_E_FLASH: return "FLASH WRITE FAILED";
    case USB_REC_E_ERASE: return "FLASH ERASE FAILED";
    default: return "USB SAMPLE ERROR";
    }
}

static void usb_ui_head(void)
{
    cv_begin(240, H_HEAD, T_BG);
    cv_text_in(0, HEAD_MY, 240, &AF_M, "USB SAMPLE", T_TEXT, T_BG);
    cv_blit(0, 0);
}

static void usb_ui_cards(void)
{
    uint32_t st = usb_rec.state, k = usb_rec.slot;
    char slot[8] = "USR1", v[16], u[8], state[16];
    int used = k < SMP_USER_SLOTS && usr_nz[k];
    uint32_t lvl = usb_rec.level_l > usb_rec.level_r ? usb_rec.level_l : usb_rec.level_r;
    slot[3] = (char)('1' + (k % 3u));
    u[0] = 0;
    v[0] = 0;
    if (st == USB_REC_IDLE || st == USB_REC_CONFIRM) {
        str_cpy(state, used ? "USED" : "EMPTY", sizeof state);
        str_cpy(v, "7.4", sizeof v);
        str_cpy(u, "s", sizeof u);
        draw_column(0, "SLOT", slot, "", VAL(0u), -1, ICON_AUTO);
        draw_column(1, "STATE", state, "", used ? T_THEME : T_DIM, -1, ICON_NONE);
        draw_column(2, "USB IN", uac_out.alt ? "ON" : "WAIT", "", uac_out.alt ? T_THEME : T_DIM, -1, ICON_NONE);
        draw_column(3, "MAX", v, u, T_DIM, -1, ICON_AUTO);
    } else if (st == USB_REC_RECORDING) {
        int wait = !uac_out.alt || !usb_rec.samples;
        str_cpy(state, wait ? "WAIT" : "REC", sizeof state);
        usb_ui_time(v, usb_rec.samples);
        fmt_int(u, (int32_t)(lvl * 100u / 32768u));
        draw_column(0, "SLOT", slot, "", VAL(0u), -1, ICON_AUTO);
        draw_column(1, "STATE", state, "", wait ? T_DIM : T_ACCENT, -1, ICON_NONE);
        draw_column(2, "TIME", v, "s", VAL(2u), (int32_t)(usb_rec.samples * 1000u / USB_REC_UI_MAXS), ICON_AUTO);
        draw_column(3, "LEVEL", u, "%", lvl ? VAL(3u) : T_DIM, (int32_t)(lvl * 1000u / 32768u), ICON_AUTO);
    } else if (st == USB_REC_READY) {
        usb_ui_time(v, usb_rec.samples);
        fmt_int(u, (int32_t)(lvl * 100u / 32768u));
        draw_column(0, "SLOT", slot, "", VAL(0u), -1, ICON_AUTO);
        draw_column(1, "STATE", "READY", "", T_THEME, -1, ICON_NONE);
        draw_column(2, "TIME", v, "s", VAL(2u), (int32_t)(usb_rec.samples * 1000u / USB_REC_UI_MAXS), ICON_AUTO);
        draw_column(3, "LEVEL", u, "%", T_DIM, -1, ICON_NONE);
    } else {
        draw_column(0, "SLOT", slot, "", T_DIM, -1, ICON_AUTO);
        draw_column(1, "STATE", "FAILED", "", T_ACCENT, -1, ICON_NONE);
        draw_column(2, "ERROR", "SEE PANEL", "", T_DIM, -1, ICON_NONE);
        draw_column(3, "", "", "", T_DIM, -1, ICON_NONE);
    }
}

static void usb_ui_meter(void)
{
    uint32_t st = usb_rec.state;
    int32_t gh = (int32_t)graph_h();
    int32_t bl = (int32_t)(usb_rec.level_l * 176u / 32768u);
    int32_t br = (int32_t)(usb_rec.level_r * 176u / 32768u);
    int32_t by = gh > 100 ? 46 : 24;
    const char *msg;
    char line[32];
    cv_begin(240, (uint32_t)gh, T_BG);
    cv_rrect(3, 0, 234, gh, 5, T_SURF, T_BG);
    cv_bg = T_SURF;
    cv_oy = 0;
    switch (st) {
    case USB_REC_IDLE: msg = "SELECT SLOT, PRESS REC"; break;
    case USB_REC_CONFIRM: msg = "OVERWRITE SELECTED SLOT?"; break;
    case USB_REC_RECORDING: msg = (!uac_out.alt || !usb_rec.samples) ? "WAITING FOR USB AUDIO" : "RECORDING"; break;
    case USB_REC_READY: msg = usb_rec.clip ? "CLIPPED - SAVE OR DISCARD" : "TAKE READY - SAVE OR DISCARD"; break;
    default: msg = usb_ui_error(usb_rec.err); break;
    }
    cv_text_in(PANEL_X0, 8, PANEL_W, &AF_M, msg, st == USB_REC_ERROR ? T_ACCENT : T_TEXT, T_SURF);
    cv_text_on(PANEL_X0 + 4, by - 14, &AF_S, "L", T_MID, T_SURF);
    cv_rect(PANEL_X0 + 20, by - 12, 176, 8, T_RAISE);
    if (bl > 0) cv_rrect(PANEL_X0 + 20, by - 12, bl, 8, 3, st == USB_REC_ERROR ? T_ACCENT : T_THEME, T_RAISE);
    cv_text_on(PANEL_X0 + 4, by, &AF_S, "R", T_MID, T_SURF);
    cv_rect(PANEL_X0 + 20, by + 2, 176, 8, T_RAISE);
    if (br > 0) cv_rrect(PANEL_X0 + 20, by + 2, br, 8, 3, st == USB_REC_ERROR ? T_ACCENT : T_THEME, T_RAISE);
    if (st == USB_REC_RECORDING && (!uac_out.alt || !usb_rec.samples))
        str_cpy(line, "SELECT USB AUDIO OUT ON THE HOST", sizeof line);
    else if (st == USB_REC_RECORDING)
        str_cpy(line, "44.1k STEREO > 22.05k MONO IMA", sizeof line);
    else if (st == USB_REC_READY) {
        usb_ui_time(line, usb_rec.samples);
        str_cpy(line + str_len(line), " s  ", sizeof line - str_len(line));
        fmt_int(line + str_len(line), (int32_t)usb_rec.data_len);
        str_cpy(line + str_len(line), " B", sizeof line - str_len(line));
    } else if (st == USB_REC_CONFIRM)
        str_cpy(line, "PRESS REC AGAIN TO OVERWRITE", sizeof line);
    else
        str_cpy(line, "44.1k STEREO USB IN", sizeof line);
    if (ui.msg_t)
        cv_text_in(PANEL_X0, gh - 24, PANEL_W, &AF_S, ui.msg, T_ACCENT, T_SURF);
    else
        cv_text_in(PANEL_X0, gh - 24, PANEL_W, &AF_S, line, T_MID, T_SURF);
    cv_bg = T_BG;
    cv_blit(0, (uint32_t)graph_y());
}

static void usb_ui_foot(void)
{
    khint_t kh[3];
    uint32_t n = 0, st = usb_rec.state;
    switch (st) {
    case USB_REC_IDLE:
        kh[n++] = (khint_t){KC_REC, "RECORD"};
        kh[n++] = (khint_t){KC_K1, "SLOT"};
        kh[n++] = (khint_t){KC_OCTDN, "BACK"};
        break;
    case USB_REC_CONFIRM:
        kh[n++] = (khint_t){KC_REC, "AGAIN"};
        kh[n++] = (khint_t){KC_OCTDN, "CANCEL"};
        break;
    case USB_REC_RECORDING:
        kh[n++] = (khint_t){KC_REC, "STOP"};
        kh[n++] = (khint_t){KC_OCTDN, "CANCEL"};
        break;
    case USB_REC_READY:
        kh[n++] = (khint_t){KC_SAVE, "SAVE"};
        kh[n++] = (khint_t){KC_OCTDN, "DISCARD"};
        break;
    default:
        kh[n++] = (khint_t){KC_OCTDN, "BACK"};
        break;
    }
    cv_begin(240, H_FOOT, T_BG);
    cv_key_row(8, 232, 2, kh, n, 7u, T_BG);
    cv_text_on(8, 22, &AF_S, "44.1k STEREO USB > 22.05k MONO IMA", T_MID, T_BG);
    cv_blit(0, Y_FOOT);
}

static void usb_ui_draw(void)
{
    uint32_t st = usb_rec.state, k = usb_rec.slot, sig;
    static uint32_t last_sig, last_ms;
    uint32_t lvl = (usb_rec.level_l > usb_rec.level_r ? usb_rec.level_l : usb_rec.level_r) / 2048u;
    sig = st * 131u + k * 17u + usb_rec.err * 257u + usb_rec.clip * 1021u +
          (usb_rec.samples / 2205u) * 37u + (usb_rec.samples / 220500u) * 7919u + lvl * 4099u +
          (uac_out.alt ? 11u : 0u) + (uint32_t)ux.style * 104729u +
          (ui.msg_t ? str_hash(3u, ui.msg) | 1u : 0u);
    if (!ui.force && sig == last_sig && (uint32_t)(fm1_ms - last_ms) < 100u)
        return;
    last_sig = sig;
    last_ms = fm1_ms;
    draw_frame();
    usb_ui_head();
    usb_ui_cards();
    usb_ui_meter();
    usb_ui_foot();
    ui.force = 0;
}
#endif

/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* USB audio OUT feed during a flash page program wait, with IRQs masked and XIP
 * disabled (uac_out_take is inlined here; FL_PROGRAM_POLL is called from the
 * RAM flash wait loop). Keep this free of XIP calls: only SIE registers and RAM. */
FM1_INLINE int uac_out_flash_sie(uint32_t reg, uint32_t value, int read)
{
    if (read)
        fm1_usb_sie_rd_start(reg);
    else
        fm1_usb_sie_wr_start(reg, value);
    for (uint32_t n = 0; n < 20000u; n++)
        if (fm1_usb_sie_done())
            return (int)fm1_usb_sie_data();
    uac_out.drop = 1;
    return -1;
}

FM1_INLINE void uac_out_flash_poll(void)
{
    if (!uac_out.alt || uac_out.sink != 1u || !fm1_usb_sie_on())
        return;
    if (uac_out_flash_sie(S_INDEX, 4, 0) < 0)
        return;
    int rx = uac_out_flash_sie(S_RXCSR1, 0, 1);
    if (rx < 0 || !(rx & 1))
        return;
    int bytes = uac_out_flash_sie(S_RXCOUNT1, 0, 1);
    if (bytes < 0)
        return;
    fm1_usb_rx_sync();
    if (rx & 0x04)
        uac_out.drop = 1;
    uac_out_take(uac_out_pkt, (uint32_t)bytes);
    rx = (int)(((uint32_t)rx & ~0x164u) | 0x10u);
    uac_out_flash_sie(S_RXCSR1, (uint32_t)rx & 0xFFu, 0);
    uac_out_flash_sie(S_RXCSR2, (uint32_t)rx >> 8, 0);
}

/* SPDX-License-Identifier: GPL-3.0-only
 * LoomVibe: host replacement for the FM-1 XIP window header.
 * The eight active-bank user sample slots (USR1..USR8) live in a RAM-backed
 * XIP window here (1 MiB data each), so the engine's FSMP scanner/decoder
 * works unchanged and the firmware can record microphone input / load banks
 * from storage into them. Other FM-1 flash addresses point at a safe zero page. */
#pragma once
#include <stdint.h>

#define FM1_XIP_USER_SLOTS 8u
#define FM1_XIP_USER_BASE  0xA0000u
#define FM1_XIP_USER_SIZE  0x100200u   /* 512-byte FSMP header + 1 MiB IMA data */

static union {
    uint64_t align;
    uint8_t b[FM1_XIP_USER_SLOTS][FM1_XIP_USER_SIZE];
} fm1_user_store;

static inline uint8_t *fm1_user_slot(uint32_t k)
{
    return k < FM1_XIP_USER_SLOTS ? fm1_user_store.b[k] : (uint8_t *)0;
}

static inline const uint8_t *fm1_xip_ptr(uint32_t off)
{
    static const uint8_t zero[512];
    if (off >= FM1_XIP_USER_BASE &&
        off < FM1_XIP_USER_BASE + FM1_XIP_USER_SLOTS * FM1_XIP_USER_SIZE) {
        uint32_t d = off - FM1_XIP_USER_BASE;
        return fm1_user_store.b[d / FM1_XIP_USER_SIZE] + (d % FM1_XIP_USER_SIZE);
    }
    return zero;
}

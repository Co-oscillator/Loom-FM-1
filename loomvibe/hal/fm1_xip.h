/* SPDX-License-Identifier: GPL-3.0-only
 * LoomVibe: host replacement for the FM-1 XIP window header.  User sample slots
 * are empty on VIBE for now; this points at a safe zero page so the engine's
 * probe sees no "FSMP" header instead of dereferencing an FM-1 flash address. */
#pragma once
#include <stdint.h>
static inline const uint8_t *fm1_xip_ptr(uint32_t off)
{
    (void)off;
    static const uint8_t zero[512];
    return zero;
}

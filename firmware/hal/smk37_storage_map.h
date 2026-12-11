/* SPDX-License-Identifier: GPL-3.0-only */
/* Switch Blade SMK-37 storage allocation, addresses are exclusive at the upper end.
 * Hardware reference: https://github.com/genkigenki/Felucca/tree/smk37
 * No I/O here: the RAM driver and OTA integration must independently enforce
 * their respective allowlists. USRFLASH requires stock marker invalidation
 * BEFORE any writes, plus a full flash backup for recovery. */
#pragma once
#include <stdint.h>

#define SB_SMK_SECTOR       0x1000u
#define SB_SMK_VM_LO        0x9D000u
#define SB_SMK_VM_HI        0xAD000u
#define SB_SMK_OWNER        0xAF000u
#define SB_SMK_OTA_LO       0xBB000u
#define SB_SMK_OTA_HI       0xC0000u
#define SB_SMK_SCENE_LO     0xC2000u
#define SB_SMK_SCENE_HI     0xE2000u
#define SB_SMK_STOCKTAG     0xEA000u
#define SB_SMK_INVALID      UINT32_MAX

_Static_assert(SB_SMK_VM_HI - SB_SMK_VM_LO == 16u * SB_SMK_SECTOR, "8 A/B objects");
_Static_assert(SB_SMK_SCENE_HI - SB_SMK_SCENE_LO == 32u * SB_SMK_SECTOR, "16 A/B scenes");
_Static_assert(SB_SMK_VM_LO >= 0x9D000u && SB_SMK_VM_HI <= SB_SMK_OWNER, "app/owner isolation");
_Static_assert(SB_SMK_OWNER + SB_SMK_SECTOR <= SB_SMK_OTA_LO && SB_SMK_OTA_HI <= 0xC0000u, "OTA/BTIF isolation");
_Static_assert(SB_SMK_SCENE_LO >= 0xC2000u && SB_SMK_SCENE_HI <= SB_SMK_STOCKTAG, "calibration/stock marker isolation");

static inline uint32_t sb_smk_sector(uint32_t obj, uint32_t copy)
{
    if (copy > 1u) return SB_SMK_INVALID;
    if (obj <= 6u) return SB_SMK_VM_LO + (2u * obj + copy) * SB_SMK_SECTOR;
    if (obj == 9u) return SB_SMK_VM_LO + (14u + copy) * SB_SMK_SECTOR;
    if (obj >= 10u && obj <= 25u)
        return SB_SMK_SCENE_LO + (2u * (obj - 10u) + copy) * SB_SMK_SECTOR;
    return SB_SMK_INVALID;
}

static inline int sb_smk_in(uint32_t off, uint32_t n, uint32_t lo, uint32_t hi)
{
    return n != 0u && off >= lo && off < hi && n <= hi - off;
}

static inline int sb_smk_store_ok(uint32_t off, uint32_t n)
{
    return sb_smk_in(off, n, SB_SMK_VM_LO, SB_SMK_VM_HI) ||
           sb_smk_in(off, n, SB_SMK_SCENE_LO, SB_SMK_SCENE_HI);
}

/* Application writes: precisely the A/B object sectors and OTA staging.
 * The stock marker is an erase-only exception. The separate loader policy
 * below never permits programming outside the app region.
 * Macros avoid calls from RAM flash code when XIP is disabled. */
#define SB_SMK_IN(off,n,lo,hi) ((uint32_t)(n) != 0u && (uint32_t)(off) >= (lo) && (uint32_t)(off) < (hi) && (uint32_t)(n) <= (hi) - (uint32_t)(off))
#define SB_SMK_STORE_OK(off,n) (SB_SMK_IN(off,n,SB_SMK_VM_LO,SB_SMK_VM_HI) || SB_SMK_IN(off,n,SB_SMK_SCENE_LO,SB_SMK_SCENE_HI))
#define SB_SMK_OTA_OK(off,n) SB_SMK_IN(off,n,SB_SMK_OTA_LO,SB_SMK_OTA_HI)
#define SB_SMK_PROG_OK(off,n) (SB_SMK_STORE_OK(off,n) || SB_SMK_OTA_OK(off,n))
#define SB_SMK_ERASE_OK(off) (SB_SMK_PROG_OK(off,SB_SMK_SECTOR) || (uint32_t)(off) == SB_SMK_STOCKTAG)

/* Loader policy: program only app; erase app and verified record sectors
 * in VM. Application storage and the owner sector are not record sectors. */
#define SB_SMK_APP_LO 0x4000u
#define SB_SMK_APP_HI SB_SMK_VM_LO
#define SB_SMK_LDR_PROG_OK(off,n) SB_SMK_IN(off,n,SB_SMK_APP_LO,SB_SMK_APP_HI)
#define SB_SMK_LDR_REC_OK(off) ((uint32_t)(off) % SB_SMK_SECTOR == 0u && \
    SB_SMK_IN(off,SB_SMK_SECTOR,SB_SMK_VM_HI,SB_SMK_OTA_HI) && (uint32_t)(off) != SB_SMK_OWNER)
#define SB_SMK_LDR_ERASE_OK(off) ((uint32_t)(off) % SB_SMK_SECTOR == 0u && \
    (SB_SMK_LDR_PROG_OK(off,SB_SMK_SECTOR) || SB_SMK_LDR_REC_OK(off)))
_Static_assert(SB_SMK_APP_HI == 0x9D000u && SB_SMK_APP_LO == 0x4000u, "SMK PRCT boundary");

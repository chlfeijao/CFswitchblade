/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdint.h>
#include "../firmware/hal/smk37_storage_map.h"

int main(void)
{
    uint8_t used[256] = {0};
    unsigned count = 0;
    for (uint32_t obj = 0; obj < 28; ++obj) {
        for (uint32_t copy = 0; copy < 3; ++copy) {
            uint32_t off = sb_smk_sector(obj, copy);
            if (obj == 7 || obj == 8 || obj >= 26 || copy > 1) {
                assert(off == SB_SMK_INVALID);
                continue;
            }
            assert(off % SB_SMK_SECTOR == 0);
            assert(sb_smk_store_ok(off, SB_SMK_SECTOR));
            assert(off / SB_SMK_SECTOR < sizeof used);
            assert(!used[off / SB_SMK_SECTOR]++);
            ++count;
        }
    }
    assert(count == 48);
    for (uint32_t off = 0; off < 0x100000u; off += SB_SMK_SECTOR)
        assert(!!sb_smk_store_ok(off, SB_SMK_SECTOR) == !!used[off / SB_SMK_SECTOR]);
    assert(!sb_smk_store_ok(SB_SMK_VM_HI - 1, 2));
    assert(!sb_smk_store_ok(SB_SMK_SCENE_HI - 1, 2));
    assert(!sb_smk_store_ok(SB_SMK_VM_LO, UINT32_MAX));
    assert(!sb_smk_store_ok(UINT32_MAX, 1));
    assert(!sb_smk_store_ok(SB_SMK_SCENE_LO, 0));
    for (uint32_t off = 0; off < 0x100000u; off += SB_SMK_SECTOR) {
        int ota = off >= SB_SMK_OTA_LO && off < SB_SMK_OTA_HI;
        assert(!!SB_SMK_PROG_OK(off, SB_SMK_SECTOR) == (!!used[off / SB_SMK_SECTOR] || ota));
        assert(!!SB_SMK_ERASE_OK(off) == (!!used[off / SB_SMK_SECTOR] || ota || off == SB_SMK_STOCKTAG));
    }
    assert(!SB_SMK_PROG_OK(SB_SMK_STOCKTAG, 1u));
    assert(!SB_SMK_PROG_OK(0xC1000u, 1u));
    assert(!SB_SMK_PROG_OK(0xBFFFFu, 2u));
    assert(!SB_SMK_PROG_OK(SB_SMK_SCENE_LO, UINT32_MAX));
    for (uint32_t off = 0; off < 0x100000u; off += SB_SMK_SECTOR) {
        int app = off >= 0x4000u && off < 0x9D000u;
        int rec = off >= 0xAD000u && off < 0xC0000u && off != SB_SMK_OWNER;
        assert((!!SB_SMK_LDR_PROG_OK(off, SB_SMK_SECTOR)) == app);
        assert(!!SB_SMK_LDR_ERASE_OK(off) == (app || rec));
    }
    assert(!SB_SMK_LDR_PROG_OK(0x9CFFFu, 2));
    assert(!SB_SMK_LDR_PROG_OK(0xC1000u, 1));
    assert(!SB_SMK_LDR_ERASE_OK(SB_SMK_OWNER));
    assert(!SB_SMK_LDR_ERASE_OK(SB_SMK_STOCKTAG));
    assert(!SB_SMK_LDR_ERASE_OK(0x4001u));
    return 0;
}

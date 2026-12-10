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
    return 0;
}

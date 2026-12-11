#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Synthetic package geometry test. No vendor files or device connection."""
import sys
import unittest
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import fm1pkg_make as pkg

class TestLayout(unittest.TestCase):
    def tearDown(self):
        pkg.set_board("fm1")
    def test_smk_geometry(self):
        pkg.set_board("smk37")
        old = pkg.sdk_file
        pkg.sdk_file = lambda name: {"uboot.boot": b"S" * 128,
            "cfg_tool.bin": b"C" * 64, "cfg/eq_cfg_hw.bin": b"E" * 64}[name]
        try:
            flash = pkg.flash_image(b"TEST", pkg.KEY)
        finally:
            pkg.sdk_file = old
        self.assertEqual(len(flash), 0x9D000)
        area = bytearray(flash[0x4000:0x4000 + 0x120])
        pkg.sfc(area, 0, len(area), 0, pkg.KEY)
        import struct
        regions = {}
        for pos in range(32, 0x120, 32):
            e = area[pos:pos+32]
            self.assertEqual(pkg.crc16(e[2:]), int.from_bytes(e[:2], "little"))
            name = bytes(e[16:32]).split(b"\0")[0].decode()
            regions[name] = struct.unpack_from("<II", e, 4)
        self.assertEqual(regions["PRCT"], (0, 0x9D000))
        self.assertEqual(regions["BTIF"], (0xC0000, 0x1000))
        self.assertEqual(regions["USRTRIM"], (0xC1000, 0x1000))
        self.assertEqual(regions["USRFLASH"], (0xC2000, 0x29000))
        self.assertEqual(regions["VM"], (0x9D000, 0x23000))
        self.assertEqual(regions["app.bin"], (0x120, 0x97400))
        for model in ("Pro", "Elite"):
            product = f"SMK-37 {model}_940"
            pkg.validate_product(product)
            raw = pkg.ufw(flash, b"dummy", product)
            marker = "".join(chr((raw[i*48+47]-i-1)&255) for i in range(len(product)))
            self.assertEqual(marker, product)
        with self.assertRaises(ValueError):
            pkg.validate_product("FM-1_940")
    def test_fm1_default(self):
        pkg.set_board("fm1")
        self.assertEqual((pkg.FLASH_SIZE, pkg.APP_SLOT), (0x93000, 0x8DFBC))
        pkg.validate_product("FM-1_940")
        with self.assertRaises(ValueError):
            pkg.validate_product("SMK-37 Elite_940")

if __name__ == "__main__":
    unittest.main()

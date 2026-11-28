#!/usr/bin/env python3
"""Boots each draft on the vchip interpreter with its family's core.py profile,
as fwmatrix.py does for vendor ucode: boot, and with initvals the beacon run.

Usage: vchipboot.py VCHIP_INTERPRETER_DIR OUTDIR [VENDOR_B43_DIR]

VENDOR_B43_DIR is b43-fwcutter's output for the DSL-3580_EU driver
(interpreter/STATUS.md): the arch15 drafts take their initvals from there.
"""
import os
import sys

if len(sys.argv) not in (3, 4):
    sys.exit(__doc__)
sys.path.insert(0, sys.argv[1])
import core      # noqa: E402
import fwmatrix  # noqa: E402

out = sys.argv[2]
vendor = sys.argv[3] if len(sys.argv) == 4 else None
DRAFTS = (                        # ucode, corerev, PHY type, initvals
    ("ucode5.fw", 5, 0x02, ("b0g0initvals5.fw", "b0g0bsinitvals5.fw")),
    ("ucode16.fw", 16, 0x04, ("n0initvals16.fw", "n0bsinitvals16.fw")),
    ("ucode24.fw", 24, 0x04, ("n0initvals24.fw", "n0bsinitvals24.fw")),
    ("ucode42.fw", 42, 0x0B, ("ac1initvals42.fw", "ac1bsinitvals42.fw")),
)
for name, corerev, phy, ivs in DRAFTS:
    hw = core.for_corerev(corerev)
    prog = hw.isa.load_program(os.path.join(out, name))
    where = out if corerev == 5 else vendor
    files = [os.path.join(where, f) for f in ivs] if where else []
    print(f"{name}: corerev {corerev}, {hw.isa.NAME}, {len(prog)} instructions")
    ls = fwmatrix.run(prog, hw, files, phy, fwmatrix.BOOT, mhz=80)
    print(f"  boot:   {fwmatrix.boot_summary(ls)}")
    if files:
        ls = fwmatrix.run(prog, hw, files, phy, fwmatrix.BEACON, tx=(20, 10, 30), mhz=80)
        print(f"  beacon: {fwmatrix.beacon_summary(ls)}")
    else:
        print("  beacon: needs the vendor initvals (VENDOR_B43_DIR)")

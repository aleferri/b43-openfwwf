D11 ucode drafts
================

One draft ucode per PSM generation, built with `b43-masm`, from a common
body (OpenFWWF) and a hardware layer that follows the per-generation
profile of the vchip branch (`interpreter/core.py`, `STATUS.md`, commit
4172b04).

    family/rev05-14/ucode.asm   corerev 5..14, arch5   built as corerev 5
    family/rev15-23/ucode.asm   corerev 15..23, arch15 built as corerev 16
    family/rev24-39/ucode.asm   corerev 24..39, arch15 built as corerev 24
    family/rev40plus/ucode.asm  corerev 40..,   arch15 built as corerev 42
    common/openfwwf.asm         the state machine, OpenFWWF's ucode5.asm
    common/initvals.asm         OpenFWWF's corerev 5 initvals
    include/family.inc          the hardware profile of each generation
    include/hw.inc              call/return, PHY, radio, TX launch, suspend
    include/*.inc               OpenFWWF's SPR, SHM, condition, register names
    tools/vchipboot.py          boots the drafts on the vchip interpreter

    make B43MASM=path/to/b43-masm

Each family file lists, at its top, what is known not to fit that
generation yet.


Provenance
----------

`common/` and the OpenFWWF includes come from github.com/fullstory/openfwwf
(commit d4bf46f), converted with `macroassembler/tools/b43asm2masm.py
--swap-jand` (upstream b43-asm names jand/jnand the other way round). They are
GPL v2, as is everything here (COPYING).

The common body differs from OpenFWWF only where `hw.inc` takes over:
`call`/`ret` (xcall/xret), the PHY routines `sel_phy_reg`/`write_phy_reg`,
the two 0x0826 TX launches and the RX FIFO suspend before a MAC suspend.


Checked
-------

- The corerev 5 draft, ucode and both initvals, is byte-identical to OpenFWWF
  built by b43-asm.
- All four assemble with `-W`; the arch15 ones are 1192 instructions, two
  more than corerev 5 for the CORECTL request at init.
- Every hw.inc macro assembles for corerev 5, 16, 24 and 42.
- On the vchip interpreter (`tools/vchipboot.py`, the boot and beacon runs of
  `fwmatrix.py`, each family with its core.py profile). The arch15 drafts use
  the vendor initvals of their revision, extracted with the vchip branch's
  b43-fwcutter from the DSL-3580_EU driver (md5 74fc1362..., see
  interpreter/STATUS.md); they are not part of this archive.

        draft    initvals          boot                        beacon run
        ucode5   OpenFWWF b0g0     done, 1 PHY access, idle    3 TBTTs, 9 TX conditions, IRQs 1 4 8
        ucode16  vendor n0 (16)    done, 1 PHY access, idle    3 TBTTs, 9 TX conditions, IRQs 1 4 8
        ucode24  vendor n0 (24)    done, 1 PHY access, idle    3 TBTTs, 9 TX conditions, IRQs 1 4 8
        ucode42  vendor ac1 (42)   done, 1 PHY access, idle    3 TBTTs, 9 TX conditions, IRQs 1 4 8

  On corerev 42 the PHY access goes through the bit 14 protocol and the
  beacons start from spr320. This is the interpreter's model of the
  hardware, measured on nothing but the vendor ucode.

    python3 tools/vchipboot.py VCHIP/interpreter out VENDOR/b43

CORECTL (spr078) follows the vendor ucode 16..42: requested at init right
after the PHY clock is enabled (bit 5, then wait for bit 13) and released
only where the ucode stops the PHY clock; OpenFWWF never does, so the drafts
never release it (`corectl_release` is there for a doze path).


Not done
--------

The hardware layer covers what core.py knows; the rest of the body is
OpenFWWF for the corerev 5 G-PHY. For the newer generations that means:
PHY routines (G-PHY workarounds, the B/G noise sample) that do not apply to
N/LP/SSLPN/HT/LCN/AC PHYs; SPR and condition names that are corerev 5 ones;
on corerev 40 and later, RX/TX descriptors and an SHM layout that differ from
the b43 ABI, and TXE0_SELECT values other than 0x0826 without a counterpart.

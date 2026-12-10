D11 ucode drafts
================

One draft ucode per PSM generation, built with `b43-masm`, from a common
body (OpenFWWF) and a hardware layer that follows the per-generation
profile of the vchip branch (`interpreter/core.py`, `STATUS.md`, as of
a92d1d6).

    family/rev05-14/ucode.asm   corerev 5..14, arch5   built as corerev 5, 11
    family/rev15-23/ucode.asm   corerev 15..23, arch15 built as corerev 16
    family/rev24-39/ucode.asm   corerev 24..39, arch15 built as corerev 24, 29, 30, 32, 34
    family/rev40plus/ucode.asm  corerev 40..,   arch15 built as corerev 42
    common/openfwwf.asm         the state machine, OpenFWWF's ucode5.asm
    common/initvals.asm         OpenFWWF's corerev 5 initvals
    include/family.inc          the hardware profile of each generation
    include/hw.inc              call/return, PHY, radio, TX launch, template RAM, RX
    include/*.inc               OpenFWWF's SPR, SHM, condition, register names
    tools/vchipcheck.py         runs the drafts on the vchip interpreter

    make B43MASM=path/to/b43-masm
    make check VCHIP=path/to/vchip/interpreter VENDOR=path/to/fwcutter/out/b43

Each family file lists, at its top, what is known not to fit that
generation yet. `make` builds each with `-r` for the core revisions in
the Makefile's REVS lists; what differs within a family, such as the RX
copy lead, is decided at build time from `@CoreRev`.


Provenance
----------

`common/` and the OpenFWWF includes come from github.com/fullstory/openfwwf
(commit d4bf46f), converted with `macroassembler/tools/b43asm2masm.py
--swap-jand` (upstream b43-asm names jand/jnand the other way round). They are
GPL v2, as is everything here (COPYING).

The common body differs from OpenFWWF only where `hw.inc` takes over:
`call`/`ret` (xcall/xret), the PHY routines `sel_phy_reg`/`write_phy_reg`,
the two 0x0826 TX launches, the RX FIFO suspend before a MAC suspend, the
beacon's template TX pointer and the TIM's template cells (in 4-byte cells
on arch15, through spr0B2 from corerev 40), the RX buffer release at the
MAC header (FIFOCTL1 bit 7 from corerev 24), the RX copy set at every MAC
enable on arch15 (its offset and length whatever the initvals left, up to
SHM_RXHDR, the frame a word into it on corerev 26, 29 and from 32), and
from corerev 40 the address match through the AMT lookup and the RX DMA
(spr290). From corerev 11, where b43 loads the vendor initvals, the RX copy
is set at every MAC enable on arch5 too, the TX engine is disarmed once a
beacon or a response has gone out, and OpenFWWF's words past the TX header
are cleared at every MAC enable (`tx_disarm`, `tx_resume`).


Checked
-------

- The corerev 5 draft, ucode and both initvals, is byte-identical to OpenFWWF
  built by b43-asm.
- All assemble with `-W`: 1190 instructions on corerev 5, 1200 on 11, 1202
  on 16 to 34, 1207 on 42.
- Every hw.inc macro assembles for corerev 5, 16, 24 and 42.
- On the vchip interpreter, each draft as the core revisions of
  `tools/vchipcheck.py`'s DRAFTS with their core.py profiles (`make check`;
  VCHIP the vchip branch's interpreter): boot and beacons as `fwmatrix.py`
  runs them, the beacon's bytes, frames received as by `rxframe.py` and
  frames queued as by `txframe.py`. VENDOR is the vchip branch's
  b43-fwcutter output for wl 6.30.223.271's `lib/wlc_hybrid.o_shipped` (md5
  6889dbd2..., in github.com/antoineco/broadcom-wl), not part of this
  archive; the drafts from corerev 11 take the initvals of their revision and PHY
  from there; without it OpenFWWF's corerev 5 ones, which the model runs on
  and no such chip would (the results are the same). With VENDOR:

        check      5     11    16    24    29    30    32    34    42
        initvals   b0g0  n0    n0    n0    ht0   n16   n18   n19   ac1
        boot       PASS  PASS  PASS  PASS  PASS  PASS  PASS  PASS  PASS
        beacon     PASS  PASS  PASS  PASS  PASS  PASS  PASS  PASS  PASS
        template   PASS  PASS  PASS  PASS  PASS  PASS  PASS  PASS  SKIP   beacon bytes not modelled on 40+
        seq        PASS  PASS  PASS  PASS  PASS  PASS  PASS  PASS  SKIP   beacon bytes not modelled on 40+
        tim        PASS  PASS  PASS  PASS  PASS  PASS  PASS  PASS  PASS
        rx         PASS  PASS  PASS  PASS  PASS  PASS  PASS  PASS  PASS
        rx-fcs     PASS  PASS  PASS  PASS  PASS  PASS  PASS  PASS  PASS
        rx-other   PASS  PASS  PASS  PASS  PASS  PASS  PASS  PASS  PASS
        rx-long    PASS  PASS  PASS  PASS  PASS  PASS  PASS  PASS  PASS
        rx-hdr     XFAIL PASS  PASS  PASS  PASS  PASS  PASS  PASS  PASS   copy length out of reset
        rx-chip    PASS  PASS  PASS  PASS  PASS  PASS  PASS  PASS  PASS
        rx-ver     PASS  PASS  PASS  PASS  PASS  PASS  PASS  PASS  PASS
        rx-ack     PASS  PASS  PASS  PASS  PASS  PASS  PASS  PASS  PASS
        rx-offset  SKIP  PASS  PASS  PASS  PASS  PASS  PASS  PASS  PASS   up to corerev 10 the copy is OpenFWWF's initvals'
        rts        XFAIL XFAIL XFAIL XFAIL XFAIL XFAIL XFAIL XFAIL XFAIL  OpenFWWF answers no RTS
        tx         XFAIL PASS  PASS  PASS  PASS  PASS  PASS  PASS  SKIP   OpenFWWF leaves the TX engine armed after a beacon; the TX FIFOs and header from corerev 40 are not b43's
        tx-noack   XFAIL PASS  PASS  PASS  PASS  PASS  PASS  PASS  SKIP   OpenFWWF leaves the TX engine armed after a beacon; the TX FIFOs and header from corerev 40 are not b43's

  On corerev 5 the copy length is the model's reset value (0xA8), which
  OpenFWWF's initvals leave: past SHM_RXHDR. On corerev 30 the RX header's
  frame length is 2 short of the frame, as FRAMELEN is there in the model
  (rxe.py's framelen_short), and the check takes it so. On corerev 42 a
  beacon is its launch through spr320: its bytes are not modelled. The
  naps are capped at 100 us, as vchipd does for the wake-ups the model does
  not know: OpenFWWF waits on the TSF in a nap, with COND_TX_DONE held and
  no MAC suspend until it goes.

  OpenFWWF leaves bit 0 of TXE0_CTL set after a beacon or a response, and the
  model raises COND_TX_NOW only when the bit is set anew: a queued frame
  waits for a received one that makes rx_plcp clear it. Whether the chip
  clears the bit at the end of a frame is not known; `tx_disarm` clears it
  from corerev 11 either way. Corerev 5 stays OpenFWWF's, hence its XFAILs.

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
b43 sends OpenFWWF the TX header of format 410 (UCODEREV 0x19A).

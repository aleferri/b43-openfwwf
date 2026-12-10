#!/usr/bin/env python3
"""Runs each draft on the vchip interpreter with the core.py profile of the
core revisions in DRAFTS, and prints a table of checks:

  boot       the initvals written, the ucode idle (fwmatrix.py's BOOT)
  beacon     a beacon at each of the TBTTs of fwmatrix.py's BEACON
  template   their bytes are the template's, past the sequence number and
             the TIM's DTIM count and bitmap control
  seq        their sequence numbers count up by one
  tim        the DTIM count the ucode writes to the TIM's template cells
             counts down through the DTIM period
  rx         a data frame to the station (rxframe.py's setup) is pushed
             whole, behind an RX header with its length and PHY type
  rx-fcs     with a bad FCS it is neither pushed nor acknowledged
  rx-other   one to another station is not acknowledged
  rx-long    1500 bytes of body, with the RX buffer of the chip (rxe.py's
             RX_BUFFER_CHIP), are pushed whole with a good FCS
  rx-hdr     the RX header of a frame longer than the RX copy, as rx's
             but for the length and mac_time
  rx-chip    two frames with the chip's RXE behaviours (rxframe.py's
             CHIP_RXE) are both pushed
  rx-ver     a frame of protocol version 1 is not pushed
  rx-ack     the frame to the station is acknowledged
  rx-offset  rx and rx-ack after a MAC suspend and enable with another copy
             offset and length in the RXE, as vendor initvals leave them
  rts        an RTS to the station gets a CTS
  tx         two data frames queued by the host (txframe.py's, with b43's
             format 410 TX header) go out as queued, each acknowledged by
             the peer once sent, and are reported acked
  tx-noack   a broadcast one, which wants no ACK, is reported once and the
             unicast one queued behind it goes out and is reported acked

KNOWN lists the failures expected, which show as XFAIL.

Usage: vchipcheck.py VCHIP_INTERPRETER_DIR OUTDIR [VENDOR_B43_DIR]

VENDOR_B43_DIR is the vchip branch's b43-fwcutter output for wl
6.30.223.271's wlc_hybrid.o_shipped (interpreter/STATUS.md): the drafts from
corerev 11 take the initvals of DRAFTS from there, else OpenFWWF's corerev 5
ones.
"""
import math
import os
import struct
import sys
import tempfile
import types
import zlib

if len(sys.argv) not in (3, 4):
    sys.exit(__doc__)
sys.path.insert(0, sys.argv[1])
import core      # noqa: E402
import fwmatrix  # noqa: E402
import lockstep  # noqa: E402
import rxe       # noqa: E402
import rxframe   # noqa: E402
import txframe   # noqa: E402
import vchip     # noqa: E402

OUT = sys.argv[2]
VENDOR = sys.argv[3] if len(sys.argv) == 4 else None

DRAFTS = (                        # draft, corerev, PHY type, vendor initvals
    ("ucode5", 5, 0x02, None),
    ("ucode11", 11, 0x04, "n0initvals11"),
    ("ucode16", 16, 0x04, "n0initvals16"),
    ("ucode24", 24, 0x04, "n0initvals24"),
    ("ucode29", 29, 0x07, "ht0initvals29"),
    ("ucode30", 30, 0x04, "n16initvals30"),
    ("ucode32", 32, 0x04, "n18initvals32"),
    ("ucode34", 34, 0x04, "n19initvals34"),
    ("ucode42", 42, 0x0B, "ac1initvals42"),
)
KNOWN = {                         # (corerev or "*", check): reason
    (5, "rx-hdr"): "copy length out of reset",
    ("*", "rts"): "OpenFWWF answers no RTS",
    (5, "tx"): "OpenFWWF leaves the TX engine armed after a beacon",
    (5, "tx-noack"): "OpenFWWF leaves the TX engine armed after a beacon",
}


class Skip(Exception):
    pass


# The beacon b43 uploads (b43_write_beacon_template()): template 0 at 0x68,
# template 1 at 0x468, each the PLCP's 4 bytes, 2 bytes left blank and the
# frame; SHM_BTL0/1 its length with the 6 PLCP bytes, SHM_TIMBPOS the TIM
# element's offset from there, SHM_DTIMPER the DTIM period (byte offsets).
TEMPLATES = (0x068, 0x468)
SHM_DTIMPER, SHM_BTL0, SHM_BTL1, SHM_TIMBPOS = 0x012, 0x018, 0x01A, 0x01E
DTIM_PERIOD = 3
SEQ = 28                          # the sequence control's byte, PLCP included
# The longest nap, as vchipd caps it in place of the wake-ups the model does
# not know: OpenFWWF naps with SPR_MAC_MAX_NAP 0xFFFF in loops that wait on
# the TSF (tx_end_completed, with COND_TX_DONE held: no MAC suspend until it
# goes).
NAP_US = 100


def beacon_template():
    ies = b"\x00\x04open" + b"\x01\x01\x82" + b"\x03\x01\x01"
    tim = bytes((5, 4, 0, DTIM_PERIOD, 0, 0))
    body = bytes(8) + struct.pack("<HH", 100, 0x0001) + ies + tim
    mpdu = struct.pack("<HH", 0x0080, 0) + b"\xff" * 6 + rxframe.ME * 2 + bytes(2) + body
    plcp = struct.pack("<I", 0xB | (len(mpdu) + 4) << 5) + bytes(2)
    return plcp + mpdu, len(plcp) + 24 + 12 + len(ies)


def upload(chip, frame):
    for base in TEMPLATES:
        data = frame + bytes(-len(frame) % 4)
        for i in range(0, len(data), 4):
            chip.template.write(base + i, int.from_bytes(data[i:i + 4], "little"))


def shm_ops(frame, timpos):
    return "".join(f"cpu0 OBJ.WR sel=0x00010000 addr={a:#06x} val={v:#06x}\n"
                   for a, v in ((SHM_BTL0, len(frame)), (SHM_BTL1, len(frame)),
                                (SHM_TIMBPOS, timpos), (SHM_DTIMPER, DTIM_PERIOD)))


def run(prog, hw, sets, phy, ops, setup=None, at="", **kw):
    """fwmatrix.run, with setup(chip) before the op `at` begins with (the
    initvals written by then)."""
    inits = [e for p in sets for e in vchip.load_inits(p)]
    ls = lockstep.Lockstep(prog, 100, 300000, inits, hw=hw, phy_ver=phy << 8, **kw)
    ls.chip.nap_us = NAP_US
    cut = ops.index(at) if at else 0
    for i, part in enumerate((ops[:cut], ops[cut:])):
        if i and setup:
            setup(ls.chip)
        with tempfile.NamedTemporaryFile("w", suffix=".ops") as f:
            f.write(part)
            f.flush()
            ls.feed(f.name)
    return ls


class Draft:
    def __init__(self, name, corerev, phy, vendor):
        self.name, self.corerev, self.phy = name, corerev, phy
        self.hw = core.for_corerev(corerev)
        self.path = os.path.join(OUT, name + ".fw")
        self.prog = self.hw.isa.load_program(self.path)
        if corerev != 5 and VENDOR and vendor:
            where, iv = VENDOR, vendor
        else:
            where, iv = OUT, "b0g0initvals5"
        self.initvals = iv[:iv.index("initvals")]
        self.sets = [os.path.join(where, iv + ".fw"),
                     os.path.join(where, iv.replace("initvals", "bsinitvals") + ".fw")]
        self._beacons = None

    def label(self):
        rev = self.name.removeprefix("ucode")
        return rev if rev == str(self.corerev) else f"{rev} as {self.corerev}"

    # ---- boot and beacons ----
    def boot(self):
        ls = run(self.prog, self.hw, self.sets, self.phy, fwmatrix.BOOT, mhz=80)
        return ls.chip.inits_state == "done" and not ls.chip.stopped and \
            ls.reactions and ls.reactions[-1][3] is not None

    def beacons(self):
        """The beacon run with b43's template: its TBTTs, the beacons
        launched, their bytes up to corerev 39 (sent), the DTIM counts the
        ucode wrote to the TIM's cell, the template and the TIM's offset."""
        if self._beacons is None:
            frame, timpos = beacon_template()
            dtim = timpos + 2
            written = []

            def setup(chip):
                # b43 uploads the beacon after the initvals, which may write
                # template RAM of their own
                upload(chip, frame)
                tpl = chip.template
                write = tpl.write

                def hook(addr, value):
                    write(addr, value)
                    if addr in [(b + dtim) & ~3 for b in TEMPLATES]:
                        count = value >> 8 * (dtim & 3) & 0xFF
                        if not written or written[-1] != count:     # a cell in halves up to corerev 39
                            written.append(count)
                tpl.write = hook

            enable = "cpu0 MAC.MCTRL val=0x04060403"
            ops = fwmatrix.BEACON.replace(enable, shm_ops(frame, timpos) + enable)
            ls = run(self.prog, self.hw, self.sets, self.phy, ops, setup, enable,
                     tx=(20, 10, 30), mhz=80)
            chip = ls.chip
            sent = [data for _t, fifo, data, _wm in chip.txe.sent
                    if fifo == "tpl" and len(data) == len(frame)]
            self._beacons = types.SimpleNamespace(
                tbtts=len(ls.rec.tbtt_log), launched=len(chip.beacons) if self.corerev >= 40 else len(sent),
                sent=sent, written=written, frame=frame, timpos=timpos)
        return self._beacons

    def beacon(self):
        b = self.beacons()
        return b.tbtts >= 3 and b.launched == b.tbtts

    def template(self):
        if self.corerev >= 40:
            raise Skip("beacon bytes not modelled on 40+")
        b = self.beacons()
        ignore = {SEQ, SEQ + 1, b.timpos + 2, b.timpos + 4}
        strip = lambda data: bytes(x for i, x in enumerate(data) if i not in ignore)
        return bool(b.sent) and all(strip(data) == strip(b.frame) for data in b.sent)

    def seq(self):
        if self.corerev >= 40:
            raise Skip("beacon bytes not modelled on 40+")
        seqs = [struct.unpack_from("<H", data, SEQ)[0] >> 4 for data in self.beacons().sent]
        return len(seqs) >= 2 and all(n == (m + 1) & 0xFFF for m, n in zip(seqs, seqs[1:]))

    def tim(self):
        b = self.beacons()
        return len(b.written) == b.tbtts and all(c < DTIM_PERIOD for c in b.written) and \
            all(n == (m - 1) % DTIM_PERIOD for m, n in zip(b.written, b.written[1:]))

    # ---- reception ----
    def station(self, chip_rxe=False, buffer=False):
        """rxframe.py's setup for this core revision: its chip, idle."""
        with tempfile.TemporaryDirectory() as tmp:
            os.symlink(os.path.abspath(self.path), os.path.join(tmp, f"ucode{self.corerev}.fw"))
            chip, _ = rxframe.setup(tmp, f"ucode{self.corerev}", self.sets, self.phy)
        chip.nap_us = NAP_US
        if buffer:
            chip.rxe.rx_buffer = rxe.RX_BUFFER_CHIP.get(self.corerev)
        for name, _ in rxframe.CHIP_RXE:
            setattr(chip.rxe, name, chip_rxe)
        # each launch as the template modifications make it: from corerev 40
        # the TX engine has no bytes for a response, only the modifications
        chip.tx_frames = []
        launch = chip.txe.launch

        def hook(chunk, *args, **kw):
            chip.tx_frames.append(chip.txe.modified(chunk or bytes(16)))
            return launch(chunk, *args, **kw)
        chip.txe.launch = hook
        chip.tx_conds = []
        tx_condition = chip.recorder.tx_condition

        def cond(sel):
            chip.tx_conds.append((chip.clock, sel))
            tx_condition(sel)
        chip.recorder.tx_condition = cond
        return chip

    def receive(self, chip, fc=0x0108, length=40, ra=rxframe.ME, fcs_ok=True, data=None):
        """A frame from the peer, rxframe.py's or data: (its bytes, what was
        pushed, what was launched)."""
        old = self.corerev < 40
        pushed, sent = len(chip.rxe.fifo), len(chip.tx_frames)
        data = data or rxframe.frame(fc, length, ra, fcs_ok)
        f = rxe.RxFrame(data, fcs_ok=fcs_ok, ra_match=old and ra == rxframe.ME, bss_match=old)
        chip.rxe.rx_frame(f)
        chip.wait(math.ceil(f.air()) + 400, 300000)
        return data, chip.rxe.fifo[pushed:], chip.tx_frames[sent:]

    def header_ok(self, chip, data, p):
        """b43's RX header as OpenFWWF fills it: the frame's length (FRAMELEN),
        mac_status bit 0 the FCS error, the channel word's bits 0..2 the PHY
        type."""
        flen, = struct.unpack_from("<H", p.rxhdr)
        mac_status, = struct.unpack_from("<H", p.rxhdr, 12)
        chan, = struct.unpack_from("<H", p.rxhdr, 18)
        return flen == len(data) - chip.rxe.framelen_short and not mac_status & 1 and \
            chan & 7 == self.phy & 7

    def pushed_whole(self, chip, data, pushed):
        return len(pushed) == 1 and pushed[0].data == data and self.header_ok(chip, data, pushed[0])

    def rx(self):
        chip = self.station()
        return self.pushed_whole(chip, *self.receive(chip)[:2])

    def rx_fcs(self):
        _d, pushed, sent = self.receive(self.station(), fcs_ok=False)
        return not pushed and not acks(sent)

    def rx_other(self):
        _d, _p, sent = self.receive(self.station(), ra=bytes.fromhex("020000000003"))
        return not acks(sent)

    def rx_long(self):
        data, pushed, _s = self.receive(self.station(buffer=True), length=1500)
        return len(pushed) == 1 and pushed[0].data == data

    def rx_hdr(self):
        chip = self.station()
        _d, short, _s = self.receive(chip)
        data, pushed, _s = self.receive(chip, length=chip.m.spr.get(rxe.SPR_RXE_COPY_LEN, 0) + 64)
        if len(short) != 1 or len(pushed) != 1:
            return False
        # all but the length and mac_time as for a frame the copy holds
        same = lambda h: h[2:16] + h[18:]
        return self.header_ok(chip, data, pushed[0]) and same(pushed[0].rxhdr) == same(short[0].rxhdr)

    def rx_chip(self):
        chip = self.station(chip_rxe=True)
        return all(self.pushed_whole(chip, *self.receive(chip)[:2]) for _ in range(2))

    def rx_ver(self):
        _d, pushed, _s = self.receive(self.station(), fc=0x0109)
        return not pushed

    def rx_ack(self):
        _d, _p, sent = self.receive(self.station())
        return len(acks(sent)) == 1

    def rx_offset(self):
        if self.corerev <= 10:
            raise Skip("up to corerev 10 the copy is OpenFWWF's initvals'")
        chip = self.station()
        chip.m.spr[rxe.SPR_RXE_COPY_OFFSET] = 0x340
        chip.m.spr[rxe.SPR_RXE_COPY_LEN] = 0x20
        ctl = chip.macctl
        chip.host_macctl_write(ctl & ~1)
        chip.wait(200, 300000)
        chip.host_macctl_write(ctl)
        chip.wait(200, 300000)
        data, pushed, sent = self.receive(chip)
        return self.pushed_whole(chip, data, pushed) and len(acks(sent)) == 1

    def rts(self):
        mpdu = struct.pack("<HH", 0x00B4, 0x100) + rxframe.ME + rxframe.PEER
        mpdu += struct.pack("<I", zlib.crc32(mpdu))
        data = struct.pack("<I", 0xB | len(mpdu) << 5) + bytes(2) + mpdu
        _d, _p, sent = self.receive(self.station(), data=data)
        return bool(responses(sent, 0x00C4))

    def transmitter(self):
        if self.corerev >= 40:
            raise Skip("the TX FIFOs and header from corerev 40 are not b43's")
        return self.station()

    def tx(self):
        chip = self.transmitter()
        queued = [tx_queued(self.phy, cookie) for cookie in (0x1001, 0x1002)]
        sent, status = transmit(chip, queued)
        return [d[TXH_PLCP:TXH_PLCP + SEQ] + d[TXH_PLCP + SEQ + 2:] for _r, d in queued] == sent and \
            [w0 >> 16 for w0, _w1 in status] == [0x1001, 0x1002] and all(w0 & TXST_ACKED for w0, _w1 in status)

    def tx_noack(self):
        chip = self.transmitter()
        queued = [tx_queued(self.phy, 0x1001, b"\xff" * 6), tx_queued(self.phy, 0x1002)]
        sent, status = transmit(chip, queued)
        return [d[TXH_PLCP:TXH_PLCP + SEQ] + d[TXH_PLCP + SEQ + 2:] for _r, d in queued] == sent and \
            [w0 >> 16 for w0, _w1 in status] == [0x1001, 0x1002] and status[1][0] & TXST_ACKED


# The TX header b43 builds for OpenFWWF (UCODEREV 410, B43_FW_HDR_410):
# txframe.py's format 598 without max_n_mpdus .. min_m_bytes.
TXH_410_LEN, TXH_PLCP = 110, 104
TXH_MAC_ACK = 0x0001
TXST_ACKED = 0x0002             # b43's struct b43_txstatus acked, XMITSTAT_0 bit 1
COND_TX_DONE = 0x22


def tx_queued(phy, cookie, ra=None):
    """(FIFO, TX header and frame) of txframe.py's data frame to the peer,
    or to ra without an ACK wanted."""
    ring, hdr, frame = txframe.synthetic(phy, cookie=cookie)
    hdr = bytearray(hdr[:80] + hdr[88:])
    if ra is not None:
        frame = frame[:4] + ra + frame[10:]
        hdr[38:44] = ra
        struct.pack_into("<I", hdr, 0, struct.unpack_from("<I", hdr)[0] & ~TXH_MAC_ACK)
    return ring, bytes(hdr) + frame


def transmit(chip, queued, us=20000):
    """Queue the frames, the peer acknowledging each one that wants it once
    it has gone out; then (the frames sent from their FIFO, without the
    sequence number the ucode puts in, the TX status words)."""
    for ring, data in queued:
        chip.txe.tx_frame(ring, data)
    rings = {ring for ring, _d in queued}
    end, acked = chip.clock + us * chip.mhz, 0
    while chip.clock < end:
        sent = [s for s in chip.txe.sent if s[1] in rings]
        wanted = [s for s in sent if s[2][10:16] == rxframe.PEER]
        done = wanted and any(sel == COND_TX_DONE and c > wanted[-1][0] for c, sel in chip.tx_conds)
        if len(wanted) > acked and done and not chip.rxe.busy():
            chip.rxe.rx_frame(rxe.RxFrame(txframe.ack_frame(rxframe.ME), ra_match=True, bss_match=True,
                                          plcp_us=10, air_us=34), at=chip.clock + 16 * chip.mhz)
            acked = len(wanted)
        chip.wait(10, 300000)
    sent = [data[:SEQ] + data[SEQ + 2:] for _t, f, data, _w in chip.txe.sent if f in rings]
    return sent, [s.words for s in chip.txe.status]


def responses(sent, fc):
    """The frames launched to the peer with this frame control."""
    return [data for data in sent if data[6:8] == struct.pack("<H", fc) and data[10:16] == rxframe.PEER]


def acks(sent):
    return responses(sent, 0x00D4)


CHECKS = ("boot", "beacon", "template", "seq", "tim", "rx", "rx-fcs", "rx-other", "rx-long",
          "rx-hdr", "rx-chip", "rx-ver", "rx-ack", "rx-offset", "rts", "tx", "tx-noack")


def verdict(d, check):
    known = KNOWN.get((d.corerev, check)) or KNOWN.get(("*", check))
    try:
        ok = getattr(d, check.replace("-", "_"))()
    except Skip as e:
        return "SKIP", str(e)
    if ok:
        return ("XPASS", known) if known else ("PASS", None)
    return ("XFAIL", known) if known else ("FAIL", None)


def main():
    drafts = [Draft(*d) for d in DRAFTS]
    width = max(6, *(len(d.label()) + 2 for d in drafts))
    row = lambda name, cells, note="": \
        f"{name:10s} " + "".join(f"{c:{width}s}" for c in cells) + (f" {note}" if note else "")
    print(row("check", [d.label() for d in drafts]))
    print(row("initvals", [d.initvals for d in drafts]))
    failed = False
    for check in CHECKS:
        results = [verdict(d, check) for d in drafts]
        notes = list(dict.fromkeys(note for _v, note in results if note))
        print(row(check, [v for v, _n in results], "; ".join(notes)), flush=True)
        failed |= any(v in ("FAIL", "XPASS") for v, _n in results)
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()

// Draft ucode for core revision 40 and later (arch15), profile read from
// corerev 40, 42 and 49.
//
// Open points:
// - the PHY bus starts a transaction with bit 14 and reads with bit 13;
//   hw.inc follows it, nothing else in the body depends on it;
// - frames start from spr320 (0x8001 queued frame, 0x8000 beacon): only the
//   two 0x0826 launches of OpenFWWF are mapped; its other TXE0_SELECT
//   values (0x0805, SHM_TXFCUR | 7, ...) have no known counterpart here;
// - conditions 0x61 and 0x63 after the AMT lookup (rx_lookup) stand for
//   OpenFWWF's RA and BSS match, as rxe.py reads them in ucode42;
// - the beacon's bytes are not modelled: only its launch through spr320 and
//   the TIM's cells through spr0B2 are checked;
// - RX and TX descriptors and the driver's SHM layout differ from the b43
//   ABI that OpenFWWF implements;
// - initvals must come from the vendor driver of the same revision.

IFNDEF @CoreRev
	.corerev 42
ENDIF
	INCLUDE	openfwwf.asm

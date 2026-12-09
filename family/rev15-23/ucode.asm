// Draft ucode for core revisions 15..23 (arch15), profile read from corerev
// 16 and 22.
//
// Open points:
// - the radio sits behind the PHY's four-wire registers 0x00B/0x00D
//   (radio_read/radio_write in hw.inc); OpenFWWF never reaches it;
// - OpenFWWF's PHY routines are for the corerev 5 G-PHY, not for the N, LP
//   or SSLPN PHYs of this generation;
// - SPR and condition names are OpenFWWF's corerev 5 ones: on arch15 they
//   are leads, not guarantees;
// - initvals must come from the vendor driver of the same revision.

IFNDEF @CoreRev
	.corerev 16
ENDIF
	INCLUDE	openfwwf.asm

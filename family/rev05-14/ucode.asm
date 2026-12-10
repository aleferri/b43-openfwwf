// Draft ucode for core revisions 5..14 (arch5).
//
// This is OpenFWWF for corerev 5..10 and builds to the same bytes. Its PHY
// code (G-PHY workarounds, the B/G noise sample) and initvals are for the B/G
// PHY of corerev 5; corerev 11 (N-PHY) shares the hardware profile, not the
// PHY, and runs on the vendor initvals (OPENFWWF_REV in family.inc).

IFNDEF @CoreRev
	.corerev 5
ENDIF
	INCLUDE	openfwwf.asm

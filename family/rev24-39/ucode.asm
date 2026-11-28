// Draft ucode for core revisions 24..39 (arch15), profile read from corerev
// 24, 26, 29 and 30.
//
// Open points:
// - the radio has its own bus at spr030/spr031 (radio_read/radio_write);
//   the HT ucode writes 0x184, 0x584, 0x984 there, the LCN one 0x033,
//   0x112, 0x113;
// - OpenFWWF's PHY routines are for the corerev 5 G-PHY;
// - SPR and condition names are OpenFWWF's corerev 5 ones;
// - initvals must come from the vendor driver of the same revision.

	.corerev 24
	INCLUDE	openfwwf.asm

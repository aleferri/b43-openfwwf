// Hardware profile of each PSM generation, as interpreter/core.py of the
// vchip branch reads it from the vendor and OpenFWWF ucode.
//
//   corerev  ISA     PHY (spr018/spr019)             radio                  TX launch
//   5..14    arch5   bit 12 read, 13 write, 14 busy  -                      0x0826 in TXE0_SELECT
//   15..23   arch15  as above                        PHY 0x00B/0x00D        as above
//   24..39   arch15  as above                        spr030/spr031          as above
//   40..     arch15  bit 14 start/busy, 13 read      spr030/spr031          0x8001/0x8000 in spr320
//
//   corerev  template RAM, RX
//   5..14    TX pointer (spr0A6) in bytes; the RX copy as the initvals set it
//            up to corerev 10, from 11 as on 15..23; RA and BSS match as
//            conditions 0x60 and 0x66
//   15..23   TX pointer in 4-byte cells; the RX copy set at every MAC enable,
//            from SHM_RXHEADER up to the RX header (SHM_RXHDR)
//   24..39   as above; the RX buffer released at the MAC header (FIFOCTL1
//            bit 7), without which the BCM43217 (corerev 30) cuts a frame
//            at 383 bytes
//   40..     as above; the TIM's cells through spr0B2 (bit 1 reads, bit 0
//            writes, each clears when done), the push to the host with the
//            RX DMA on (spr290 bit 0), the address match through the AMT
//            lookup (command 1 in spr260, then wait for spr271
//            bit 0), conditions 0x61, 0x63
//
// From corerev 40 condition 0x63 also holds for a broadcast addr3. With the
// core revisions of RX_COPY_LEAD the frame starts a word into the RX copy:
// the vendor ucode's off1 against its initvals' copy offset, 832.127 (the
// vchip branch's core.py copy_lead()), whatever the PHY.
//
// Revisions other than 5, 11, 16, 22, 24, 26, 29, 30, 40, 42, 49 get the
// profile of their generation without having been read from a ucode.

IFNDEF FAMILY_INC
FAMILY_INC	EQU 1

IFNDEF @CoreRev
	.ERR <set .corerev before including family.inc>
ENDIF

IF @CoreRev LE 14
FAMILY		EQU 5
ELSEIF @CoreRev LE 23
FAMILY		EQU 15
ELSEIF @CoreRev LE 39
FAMILY		EQU 24
ELSE
FAMILY		EQU 40
ENDIF

// The revisions OpenFWWF was written for, which b43 runs on OpenFWWF's
// initvals (its initvals5): there the body stays OpenFWWF's. From 11 b43
// loads the vendor driver's, which set the RX copy and SHM for the vendor
// ucode.
IF @CoreRev LE 10
OPENFWWF_REV	EQU 1
ELSE
OPENFWWF_REV	EQU 0
ENDIF

PHY_ADDR	EQU spr018
PHY_DATA	EQU spr019

IF FAMILY LT 40
PHY_READ_BIT	EQU 12
PHY_WRITE_BIT	EQU 13
PHY_BUSY_BIT	EQU 14
PHY_ADDR_MASK	EQU 0x0FFF
ELSE
PHY_GO_BIT	EQU 14			/* starts a transaction, clears when done */
PHY_READ_BIT	EQU 13			/* with PHY_GO_BIT: a read */
PHY_BUSY_BIT	EQU 14
PHY_ADDR_MASK	EQU 0x1FFF
ENDIF

IF FAMILY GE 24
RADIO_ADDR	EQU spr030
RADIO_DATA	EQU spr031
ENDIF
IF FAMILY EQ 15
PHY_4WI_ADDR	EQU 0x00B		/* b43's B43_NPHY_4WI_ADDR */
PHY_4WI_DATA	EQU 0x00D		/* b43's B43_NPHY_4WI_DATALO */
ENDIF

IF FAMILY LT 40
TX_LAUNCH_SPR	EQU spr0B4		/* SPR_TXE0_SELECT */
TX_LAUNCH_FRAME	EQU 0x0826		/* TX_Count bytes of template RAM to the serializer */
TX_LAUNCH_BCN	EQU 0x0826
ELSE
TX_LAUNCH_SPR	EQU spr320		/* SPR_TX_Serial_Control */
TX_LAUNCH_FRAME	EQU 0x8001
TX_LAUNCH_BCN	EQU 0x8000
ENDIF

IF FAMILY EQ 5
TRAM_UNIT	EQU 1			/* bytes a unit of the template TX pointer addresses */
ELSE
TRAM_UNIT	EQU 4
ENDIF
IF FAMILY GE 40
TPL_PTR		EQU spr0B2		/* d11.h's XmtTemplatePtr, data in spr0B0/spr0B1 */
TPL_READ_BIT	EQU 1
TPL_WRITE_BIT	EQU 0
ENDIF

RXE_FIFOCTL1	EQU spr004
RXE_SUSPEND_BIT	EQU 2			/* set before a MAC suspend, the hardware clears it */
IF FAMILY GE 24
RXE_RELEASE	EQU 0x080		/* the frame leaves the RX buffer as it arrives */
ELSE
RXE_RELEASE	EQU 0x000
ENDIF
IF FAMILY GE 40
RXE_LOOKUP	EQU spr260
RXE_LOOKUP_DONE	EQU spr271
RXE_DMA		EQU spr290
ENDIF
IF @CoreRev EQ 26 OR @CoreRev EQ 29 OR @CoreRev GE 32
RX_COPY_LEAD	EQU 1
ELSE
RX_COPY_LEAD	EQU 0
ENDIF
IF FAMILY GE 15
CORECTL		EQU spr078		/* brcmsmac psm_corectlsts */
CORECTL_REQ_BIT	EQU 5
CORECTL_ACK_BIT	EQU 13
ENDIF

ENDIF

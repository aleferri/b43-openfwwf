// Hardware profile of each PSM generation, as interpreter/core.py of the
// vchip branch reads it from the vendor and OpenFWWF ucode.
//
//   corerev  ISA     PHY (spr018/spr019)             radio                  TX launch
//   5..14    arch5   bit 12 read, 13 write, 14 busy  -                      0x0826 in TXE0_SELECT
//   15..23   arch15  as above                        PHY 0x00B/0x00D        as above
//   24..39   arch15  as above                        spr030/spr031          as above
//   40..     arch15  bit 14 start/busy, 13 read      spr030/spr031          0x8001/0x8000 in spr320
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
IF FAMILY GE 15
CORECTL		EQU spr078		/* brcmsmac psm_corectlsts */
CORECTL_REQ_BIT	EQU 5
CORECTL_ACK_BIT	EQU 13
ENDIF

ENDIF

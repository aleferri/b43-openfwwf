// Operations whose encoding differs between PSM generations. Everything
// here follows family.inc; callers pass GPRs, as OpenFWWF does.

IFNDEF HW_INC
HW_INC		EQU 1

INCLUDE family.inc

// Subroutine linkage: link registers on arch5, the return stack on arch15.
xcall MACRO lr:REQ, target:REQ
IF @Arch EQ 5
	call	lr, target
ELSE
	calls	target
ENDIF
	ENDM

xret MACRO lr:REQ
IF @Arch EQ 5
	ret	lr, lr
ELSE
	rets
ENDIF
	ENDM

// Reads the PHY register in reg; the value is then in PHY_DATA.
phy_select MACRO reg:REQ
	LOCAL idle, busy
idle:	jnzx	0, PHY_BUSY_BIT, PHY_ADDR, 0x000, idle
IF FAMILY LT 40
	orx	0, PHY_READ_BIT, 0x001, reg, PHY_ADDR
busy:	jnzx	0, PHY_READ_BIT, PHY_ADDR, 0x000, busy
ELSE
	orx	1, PHY_READ_BIT, 0x003, reg, PHY_ADDR
busy:	jnzx	0, PHY_GO_BIT, PHY_ADDR, 0x000, busy
ENDIF
	ENDM

// Starts writing val to the PHY register in reg; phy_write_wait completes it.
phy_write_start MACRO reg:REQ, val:REQ
	LOCAL idle
idle:	jnzx	0, PHY_BUSY_BIT, PHY_ADDR, 0x000, idle
	or	val, 0x000, PHY_DATA
IF FAMILY LT 40
	orx	0, PHY_WRITE_BIT, 0x001, reg, PHY_ADDR
ELSE
	orx	1, PHY_READ_BIT, 0x002, reg, PHY_ADDR
ENDIF
	ENDM

phy_write_wait MACRO
	LOCAL busy
IF FAMILY LT 40
busy:	jnzx	0, PHY_WRITE_BIT, PHY_ADDR, 0x000, busy
ELSE
busy:	jnzx	0, PHY_GO_BIT, PHY_ADDR, 0x000, busy
ENDIF
	ENDM

// Radio register reg <- val, and val <- radio register reg (GPRs).
radio_write MACRO reg:REQ, val:REQ, tmp:=<r63>
	LOCAL idle, busy
IF FAMILY EQ 5
	.ERR <the corerev 5..14 ucode does not reach the radio>
ELSEIF FAMILY EQ 15
	mov	PHY_4WI_ADDR, tmp
	phy_write_start	tmp, reg
	phy_write_wait
	mov	PHY_4WI_DATA, tmp
	phy_write_start	tmp, val
	phy_write_wait
ELSE
idle:	jnzx	0, 14, RADIO_ADDR, 0x000, idle
	or	val, 0x000, RADIO_DATA
	orx	0, 13, 0x001, reg, RADIO_ADDR
busy:	jnzx	0, 13, RADIO_ADDR, 0x000, busy
ENDIF
	ENDM

radio_read MACRO val:REQ, reg:REQ, tmp:=<r63>
	LOCAL idle, busy
IF FAMILY EQ 5
	.ERR <the corerev 5..14 ucode does not reach the radio>
ELSEIF FAMILY EQ 15
	mov	PHY_4WI_ADDR, tmp
	phy_write_start	tmp, reg
	phy_write_wait
	mov	PHY_4WI_DATA, tmp
	phy_select	tmp
	or	PHY_DATA, 0x000, val
ELSE
idle:	jnzx	0, 14, RADIO_ADDR, 0x000, idle
	orx	0, 12, 0x001, reg, RADIO_ADDR
busy:	jnzx	0, 12, RADIO_ADDR, 0x000, busy
	or	RADIO_DATA, 0x000, val
ENDIF
	ENDM

// Hands the prepared template bytes to the serializer.
tx_launch MACRO kind:=<FRAME>
	mov	TX_LAUNCH_&kind, TX_LAUNCH_SPR
	ENDM

// Before a MAC suspend: the RX FIFO suspend, which the hardware acknowledges.
suspend_handshake MACRO
	LOCAL rxe
	orx	0, RXE_SUSPEND_BIT, 0x001, RXE_FIFOCTL1, RXE_FIFOCTL1
rxe:	jnzx	0, RXE_SUSPEND_BIT, RXE_FIFOCTL1, 0x000, rxe
	ENDM

// arch15: the core control request is held while the PHY clock runs. The
// vendor ucode (corerev 16..42) requests it right after enabling the PHY
// clock at init and after a wake-up, and releases it where it stops the PHY
// clock (SPR_PHY_HDR_Parameter = 0) before sleeping.
corectl_request MACRO
	LOCAL ack
IF FAMILY GE 15
	orx	0, CORECTL_REQ_BIT, 0x001, CORECTL, CORECTL
ack:	jzx	0, CORECTL_ACK_BIT, CORECTL, 0x000, ack
ENDIF
	ENDM

corectl_release MACRO
IF FAMILY GE 15
	orx	0, CORECTL_REQ_BIT, 0x000, CORECTL, CORECTL
ENDIF
	ENDM

ENDIF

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

// The template TX pointer of a beacon at a byte offset of template RAM.
bcn_tx_ptr MACRO bytes:REQ
	mov	(bytes) / TRAM_UNIT, SPR_TXE0_Template_TX_Pointer
	ENDM

// The two template RAM cells from the byte offset in at (its low two bits
// ignored) to shared memory at SPR_BASE5: up to corerev 39 the TX engine
// copies 8 bytes from the template TX pointer, from corerev 40 each cell is
// read through TPL_PTR.
tim_read MACRO at:REQ
	LOCAL free, busy, cell0, cell1
IF FAMILY LT 40
	sl	SPR_BASE5, 0x001, SPR_TXE0_TX_SHM_ADDR
	mov	0, SPR_TXE0_SELECT
IF FAMILY EQ 5
	orx	1, 0, 0x000, at, SPR_TXE0_Template_TX_Pointer
ELSE
	sr	at, 0x002, SPR_TXE0_Template_TX_Pointer
ENDIF
	mov	0x0008, SPR_TXE0_TX_COUNT
	mov	0x0805, SPR_TXE0_SELECT
free:	jnext	COND_TX_BUSY, free
busy:	jext	COND_TX_BUSY, busy
ELSE
	orx	1, 0, 1 SHL TPL_READ_BIT, at, TPL_PTR
cell0:	jnzx	0, TPL_READ_BIT, TPL_PTR, 0x000, cell0
	or	SPR_TXE0_Template_Data_Low, 0x000, [0x00,off5]
	or	SPR_TXE0_Template_Data_High, 0x000, [0x01,off5]
	add	TPL_PTR, 4 + (1 SHL TPL_READ_BIT), TPL_PTR
cell1:	jnzx	0, TPL_READ_BIT, TPL_PTR, 0x000, cell1
	or	SPR_TXE0_Template_Data_Low, 0x000, [0x02,off5]
	or	SPR_TXE0_Template_Data_High, 0x000, [0x03,off5]
ENDIF
	ENDM

// The two cells tim_read took, back to template RAM.
tim_write MACRO at:REQ
	LOCAL cell0, cell1
IF FAMILY LT 40
	orx	1, 0, 0x000, at, SPR_TXE0_Template_Pointer
	or	[0x00,off5], 0x000, SPR_TXE0_Template_Data_Low
	or	[0x01,off5], 0x000, SPR_TXE0_Template_Data_High
cell0:	jnzx	0, 0, SPR_TXE0_Template_Pointer, 0x000, cell0
	add	SPR_TXE0_Template_Pointer, 0x004, SPR_TXE0_Template_Pointer
	or	[0x02,off5], 0x000, SPR_TXE0_Template_Data_Low
	or	[0x03,off5], 0x000, SPR_TXE0_Template_Data_High
ELSE
	or	[0x00,off5], 0x000, SPR_TXE0_Template_Data_Low
	or	[0x01,off5], 0x000, SPR_TXE0_Template_Data_High
	orx	1, 0, 1 SHL TPL_WRITE_BIT, at, TPL_PTR
cell0:	jnzx	0, TPL_WRITE_BIT, TPL_PTR, 0x000, cell0
	or	[0x02,off5], 0x000, SPR_TXE0_Template_Data_Low
	or	[0x03,off5], 0x000, SPR_TXE0_Template_Data_High
	add	TPL_PTR, 4 + (1 SHL TPL_WRITE_BIT), TPL_PTR
cell1:	jnzx	0, TPL_WRITE_BIT, TPL_PTR, 0x000, cell1
ENDIF
	ENDM

// After a beacon or a response has gone out: the TX engine disarmed, so that
// check_tx_data takes the next frame of the FIFOs. OpenFWWF leaves bit 0 of
// TXE0_CTL set there, and the model raises COND_TX_NOW only when the bit is
// set anew: a queued frame waited for a received one that cleared it.
tx_disarm MACRO
IF OPENFWWF_REV EQ 0
	orx	0, 0, 0x000, SPR_TXE0_CTL, SPR_TXE0_CTL
ENDIF
	ENDM

// Before a MAC suspend: the RX FIFO suspend, which the hardware acknowledges.
suspend_handshake MACRO
	LOCAL rxe
	orx	0, RXE_SUSPEND_BIT, 0x001, RXE_FIFOCTL1, RXE_FIFOCTL1
rxe:	jnzx	0, RXE_SUSPEND_BIT, RXE_FIFOCTL1, 0x000, rxe
	ENDM

// At every MAC enable from corerev 11, whatever offset and length the vendor
// initvals left: the RX copy from SHM_RXHEADER up to the RX header, with
// SPR_BASE1 at the frame's first word in it (family.inc), and from
// corerev 40 the RX DMA. Up to 10 OpenFWWF's initvals set the copy and init
// sets SPR_BASE1.
rx_resume MACRO tmp:=<r63>
IF OPENFWWF_REV EQ 0
	mov	SHM_RXHEADER, SPR_RXE_Copy_Offset
	mov	SHM_RXHEADER + RX_COPY_LEAD, SPR_BASE1
	mov	SHM_RXHDR, tmp
	sub	tmp, SPR_BASE1, SPR_RXE_Copy_Length
	sl	SPR_RXE_Copy_Length, 0x001, SPR_RXE_Copy_Length
ENDIF
IF FAMILY GE 40
	orx	0, 0, 0x001, RXE_DMA, RXE_DMA
ENDIF
	ENDM

// At every MAC enable from corerev 11: OpenFWWF's words past the TX header it
// copies (sequence number, PHY status, housekeeping) as after its SHM erase,
// so that load_tx_header_into_shm copies the next header from the FIFO, a
// frame cut by the suspend starting over. Its SHM is the vendor ucode's too:
// the initvals of corerev 29 and 32 fill it with a table of their own, whose
// housekeeping4 bit 1 read as a header loaded.
tx_resume MACRO
IF OPENFWWF_REV EQ 0
	mov	0, [SHM_TXHEADER + TXHDR_RTSSEQCTR]
	mov	0, [SHM_TXHEADER + TXHDR_RTSPHYSTAT]
	mov	0, [SHM_TXHEADER + TXHDR_HK4]
	mov	0, [SHM_TXHEADER + TXHDR_HK5]
ENDIF
	ENDM

// The MAC header is in: FIFOCTL1 with the pad bit of pad (OpenFWWF's write
// there), and from corerev 24 the RX buffer's release, after which the frame
// streams on to the FIFO as it arrives.
rx_release MACRO pad:REQ
	orx	0, 5, pad, RXE_RELEASE, SPR_RXE_FIFOCTL1
	ENDM

// From corerev 40, before the RA and BSS match conditions are tested: the
// AMT lookup of the frame's addresses.
rx_lookup MACRO
	LOCAL done
IF FAMILY GE 40
	mov	0x001, RXE_LOOKUP
done:	jzx	0, 0, RXE_LOOKUP_DONE, 0x000, done
ENDIF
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

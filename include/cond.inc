IFNDEF EXTERNAL_CONDITIONS_H_
EXTERNAL_CONDITIONS_H_	EQU 1

/* Definitions for the External Conditions */

EXTCOND MACRO reg, bit
	EXITM <((bit) | ((reg) << 4))>
	ENDM


/* Wrap a condition in the EOI() wrapper to EOI it.
 * Example:	jext EOI(COND_RADAR), jump_target
 */
EOI MACRO ext_condition
	EXITM <((ext_condition) | 0x80)>
	ENDM
/* Use extcond_eoi_only() to EOI a condition without jumping.
 * Example:	extcond_eoi_only(COND_RADAR)
 */
extcond_eoi_only MACRO ext_condition
	LOCAL __next_insn
	jext EOI(ext_condition), __next_insn
__next_insn:
	ENDM



/* RX condition register */
CONDREG_RX	EQU 0
COND_RX_IFS1	EQU EXTCOND(CONDREG_RX, 1) /* FIXME: Inter Frame Space related */
COND_RX_IFS2	EQU EXTCOND(CONDREG_RX, 2) /* FIXME: Inter Frame Space related */
COND_RX_FCS_GOOD	EQU EXTCOND(CONDREG_RX, 3) /* RX FCS good */
COND_RX_BADPLCP	EQU EXTCOND(CONDREG_RX, 5) /* Corrupt PLCP received */
COND_RX_COMPLETE	EQU EXTCOND(CONDREG_RX, 6) /* RX complete */
COND_RX_WME8	EQU EXTCOND(CONDREG_RX, 8) /* FIXME: Maybe WME related */
COND_RX_ATIMWINEND	EQU EXTCOND(CONDREG_RX, 9) /* FIXME: ATIM window end? */
COND_RX_CRYPTBUSY	EQU EXTCOND(CONDREG_RX, 10) /* RX crypto engine busy */
COND_RX_FIFOBUSY	EQU EXTCOND(CONDREG_RX, 11) /* RX FIFO operating */
COND_RX_FIFOFULL	EQU EXTCOND(CONDREG_RX, 13) /* RX FIFO full */
COND_RX_PLCP	EQU EXTCOND(CONDREG_RX, 14) /* We received a valid PLCP header */

/* RXE/MAC match condition register (core rev < 5) */
CONDREG_RXE	EQU 1

/* TX condition register */
CONDREG_TX	EQU 2
COND_TX_NOW	EQU EXTCOND(CONDREG_TX, 0) /* TX should be done now */
COND_TX_POWER	EQU EXTCOND(CONDREG_TX, 1) /* FIXME: TX power related */
COND_TX_DONE	EQU EXTCOND(CONDREG_TX, 2) /* The PHY has finished transmitting all bits */
COND_TX_PMQ	EQU EXTCOND(CONDREG_TX, 3) /* FIXME: PMQ related? */
COND_MACEN	EQU EXTCOND(CONDREG_TX, 4) /* MAC enabled */
COND_TX_NAV	EQU EXTCOND(CONDREG_TX, 9) /* FIXME: NAV/slot update required? */
COND_TX_UNDERFLOW	EQU EXTCOND(CONDREG_TX, 11) /* TX underflow */
COND_TX_TBTTEXPIRE	EQU EXTCOND(CONDREG_TX, 12) /* FIXME: TBTT timer expired? */
COND_TX_PHYERR	EQU EXTCOND(CONDREG_TX, 13) /* Check for PHY TX errors needed */
COND_TX_FLUSH	EQU EXTCOND(CONDREG_TX, 14) /* TX flush requested */
COND_TX_BUSY	EQU EXTCOND(CONDREG_TX, 15) /* TX engine busy */

/* PHY condition register */
CONDREG_PHY	EQU 3
COND_PHY0	EQU EXTCOND(CONDREG_PHY, 0) /* FIXME: Unknown meaning */
COND_PHY1	EQU EXTCOND(CONDREG_PHY, 1) /* FIXME: Unknown meaning */
COND_RADAR	EQU EXTCOND(CONDREG_PHY, 2) /* Radar detected */
COND_PHY6	EQU EXTCOND(CONDREG_PHY, 6) /* FIXME: Unknown meaning */

/* SPR_BRC condition register */
CONDREG_4	EQU 4
COND_NEED_BEACON	EQU EXTCOND(CONDREG_4, 0) /* Current transmission should TX a beacon */
COND_NEED_RESPONSEFR	EQU EXTCOND(CONDREG_4, 1) /* Transmission of a response frame is needed (ACK, CTS). */
COND_NEED_PROBE_RESP	EQU EXTCOND(CONDREG_4, 2) /* Current transmission should TX a probe response */
COND_CONTENTION_PARAM_MODIFIED	EQU EXTCOND(CONDREG_4, 3) /* Contention parameters has been modified */
COND_MORE_FRAGMENT	EQU EXTCOND(CONDREG_4, 4) /* Current transmission has more than one fragment */
COND_FRAME_BURST	EQU EXTCOND(CONDREG_4, 5) /* Use frame burst */
COND_REC_IN_PROGRESS	EQU EXTCOND(CONDREG_4, 6) /* The rx has not been completed yet */
COND_FRAME_NEED_ACK	EQU EXTCOND(CONDREG_4, 7) /* The frame need to be acknowledged */
COND_TX_ERROR	EQU EXTCOND(CONDREG_4, 8) /* Set when something goes wrong on transmission */
COND_RX_ERROR	EQU EXTCOND(CONDREG_4, 9) /* Set when something goes wrong on reception */
COND_TX_MULTICAST_FRAME	EQU EXTCOND(CONDREG_4, 10) /* Current transmission should TX a multicast frame */
COND_NEED_RTS	EQU EXTCOND(CONDREG_4, 11) /* Transmission of an RTS is needed */
COND_PROBE_RESP_LOADED	EQU EXTCOND(CONDREG_4, 12) /* Probe response was loaded into serializer */

/* PSM condition register */
CONDREG_PSM	EQU 5
COND_PSM MACRO bit
	EXITM <EXTCOND(CONDREG_PSM, bit)>
	ENDM

/* RCM condition register */
CONDREG_RCM	EQU 6
IF @CoreRev LT 40
COND_RX_RAMATCH	EQU EXTCOND(CONDREG_RCM, 0) /* RX RA match */
COND_RX_BSSMATCH	EQU EXTCOND(CONDREG_RCM, 6) /* RX BSS match */
ELSE
COND_RX_RAMATCH	EQU EXTCOND(CONDREG_RCM, 1) /* the RA in the AMT's SELF row */
COND_RX_BSSMATCH	EQU EXTCOND(CONDREG_RCM, 3) /* addr3 in a BSSID row, or broadcast */
ENDIF

/* Condition register 7 */
CONDREG_7	EQU 7
COND_TRUE	EQU EXTCOND(CONDREG_7, 15) /* Always true */

ENDIF /* EXTERNAL_CONDITIONS_H_ */

// vim: syntax=b43 ts=8

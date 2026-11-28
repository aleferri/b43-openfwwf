IFNDEF SHARED_MEMORY_H_
SHARED_MEMORY_H_	EQU 1

/* SHM (Shared Memory) offsets */

/* Host-side routing values for the SHM.
 * This is only useful for the initvals */
HOST_SHM_UCODE	EQU 0
HOST_SHM_SHARED	EQU 1
HOST_SHM_SCRATCH	EQU 2
HOST_SHM_IHR	EQU 3
HOST_SHM_RCMTA	EQU 4

/* Macro to convert a host-SHM-address to a microcode-SHM-address.
 * This also asserts that the address is word aligned. */
SHM MACRO address
	.ERRE (address & 1) == 0, <SHM: assertion failed>
	EXITM <(((address) / 2) +		 (0))>
	ENDM

/* Macro to convert a byte-offset into a microcode-SHM-word-offset.
 * This does the same as SHM(), but is used to mark offsets that are not
 * based on absolute zero, but relative. */
SHM_OFFSET MACRO offset
	EXITM <SHM(offset)>
	ENDM

/* BEGIN ABI: Start of the driver ABI definitions */

/* Misc variables */
SHM_PREAMBLE_DURATION	EQU SHM(0x00C) /* duration of the preamble */
SHM_PCTLWDPOS	EQU SHM(0x008)
SHM_WLCOREREV	EQU SHM(0x016) /* 802.11 core revision */
SHM_MAXPDULEN	EQU SHM(0x020) /* MAX PDU LENGTH, initialized by initvals */
SHM_TXPWRCUR	EQU SHM(0x032) /* Current tx power */
SHM_RXPADOFF	EQU SHM(0x034) /* RX Padding data offset (PIO only) */
SHM_TBL_OFF2DUR	EQU SHM(0x038) /* Offset to duration in second level rate tables */
SHM_PHYVER	EQU SHM(0x050) /* PHY version */
SHM_PHYTYPE	EQU SHM(0x052) /* PHY type */
SHM_ANTSWAP	EQU SHM(0x05C) /* Antenna swap threshold */
SHM_HF_LO	EQU SHM(0x05E) /* Hostflags for ucode options (low) */
SHM_HF_LO_ANTDIVHELP	EQU 0 /* bit0: ucode antenna div helper */
SHM_HF_LO_SYMW	EQU 1 /* bit1: G-PHY SYM workaround */
SHM_HF_LO_RXPULLW	EQU 2 /* bit2: RX pullup workaround */
SHM_HF_LO_CCKBOOST	EQU 3 /* bit3: 4dB CCK power boost (exclusive with OFDM boost) */
SHM_HF_LO_BTCOEX	EQU 4 /* bit4: Bluetooth coexistence */
SHM_HF_LO_GDCW	EQU 5 /* bit5: G-PHY DC canceller filter bw workaround */
SHM_HF_LO_OFDMPABOOST	EQU 6 /* bit6: Enable PA gain boost for OFDM */
SHM_HF_LO_ACPR	EQU 7 /* bit7: Disable for Japan, channel 14 */
SHM_HF_LO_EDCF	EQU 8 /* bit8: on if WME and MAC suspended */
SHM_HF_LO_TSSIRPSMW	EQU 9 /* bit9: TSSI reset PSM ucode workaround */
SHM_HF_LO_20IN40IQW	EQU 9 /* bit9: 20 in 40 MHz I/Q workaround (rev >= 13 only) */
SHM_HF_LO_DSCRQ	EQU 10 /* bit10: Disable slow clock request in ucode */
SHM_HF_LO_ACIW	EQU 11 /* bit11: ACI workaround: shift bits by 2 on PHY CRS */
SHM_HF_LO_2060W	EQU 12 /* bit12: 2060 radio workaround */
SHM_HF_LO_RADARW	EQU 13 /* bit13: Radar workaround */
SHM_HF_LO_USEDEFKEYS	EQU 14 /* bit14: Enable use of default keys */
SHM_HF_LO_AFTERBURNER	EQU 15 /* bit15: Afterburner enabled */
SHM_HF_MI	EQU SHM(0x060) /* Hostflags for ucode options (middle) */
SHM_HF_MI_BT4PRIOCOEX	EQU 0 /* bit0: Bluetooth 4-priority coexistence */
SHM_HF_MI_FWKUP	EQU 1 /* bit1: Fast wake-up ucode */
SHM_HF_MI_VCORECALC	EQU 2 /* bit2: Force VCO recalculation when powering up synthpu */
SHM_HF_MI_PCISCW	EQU 3 /* bit3: PCI slow clock workaround */
SHM_HF_MI_4318TSSI	EQU 5 /* bit5: 4318 TSSI */
SHM_HF_MI_FBCMCFIFO	EQU 6 /* bit6: Flush bcast/mcast FIFO immediately */
SHM_HF_MI_HWPCTL	EQU 7 /* bit7: Enable hardware power control */
SHM_HF_MI_BTCOEXALT	EQU 8 /* bit8: Bluetooth coexistence in alternate pins */
SHM_HF_MI_TXBTCHECK	EQU 9 /* bit9: Bluetooth check during transmission */
SHM_HF_MI_SKCFPUP	EQU 10 /* bit10: Skip CFP update */
SHM_HF_MI_N40W	EQU 11 /* bit11: N PHY 40 MHz workaround (rev >= 13 only) */
SHM_HF_MI_ANTSEL	EQU 13 /* bit13: Antenna selection (for testing antenna div.) */
SHM_HF_MI_BT3COEXT	EQU 13 /* bit13: Bluetooth 3-wire coexistence (rev >= 13 only) */
SHM_HF_MI_BTCANT	EQU 14 /* bit14: Bluetooth coexistence (antenna mode) (rev >= 13 only) */
SHM_HF_HI	EQU SHM(0x062) /* Hostflags for ucode options (high) */
SHM_HF_HI_ANTSELEN	EQU 0 /* bit0: Antenna selection enabled (rev >= 13 only) */
SHM_HF_HI_ANTSELMODE	EQU 1 /* bit1: Antenna selection mode (rev >= 13 only) */
SHM_HF_HI_MLADVW	EQU 4 /* bit4: N PHY ML ADV workaround (rev >= 13 only) */
SHM_HF_HI_PR45960W	EQU 11 /* bit11: PR 45960 workaround (rev >= 13 only) */
SHM_RFATT	EQU SHM(0x064) /* Current radio attenuation value */
SHM_RADAR	EQU SHM(0x066) /* Radar register */
SHM_PHYTXNOI	EQU SHM(0x06E) /* PHY noise directly after TX (lower 8bit only) */
SHM_RFRXSP1	EQU SHM(0x072) /* RF RX SP Register 1 */
SHM_RX_TIME_WORD3	EQU SHM(0x078)
SHM_RX_TIME_WORD2	EQU SHM(0x07A)
SHM_RX_TIME_WORD1	EQU SHM(0x07C)
SHM_RX_TIME_WORD0	EQU SHM(0x07E)
SHM_CHAN	EQU SHM(0x0A0) /* Current channel (low 8bit only) */
SHM_GCLASSCTL	EQU SHM(0x0A6) /* Value for the G-PHY classify control register */
SHM_BCMCFIFOID	EQU SHM(0x108) /* Last posted cookie to the bcast/mcast FIFO */

/* TSSI information */
SHM_TSSI_CCK_LO	EQU SHM(0x058) /* TSSI for the last 4 CCK frames (low) */
SHM_TSSI_CCK_HI	EQU SHM(0x05A) /* TSSI for the last 4 CCK frames (high) */
SHM_TSSI_OFDM_A_LO	EQU SHM(0x068) /* TSSI for the last 4 OFDM (A) frames (low) */
SHM_TSSI_OFDM_A_HI	EQU SHM(0x06A) /* TSSI for the last 4 OFDM (A) frames (high) */
SHM_TSSI_OFDM_G_LO	EQU SHM(0x070) /* TSSI for the last 4 OFDM (G) frames (low) */
SHM_TSSI_OFDM_G_HI	EQU SHM(0x072) /* TSSI for the last 4 OFDM (G) frames (high) */

/* TX FIFO variables */
SHM_TXFIFO_SIZE01	EQU SHM(0x098) /* TX FIFO size for FIFO 0 (low) and 1 (high) */
SHM_TXFIFO_SIZE23	EQU SHM(0x09A) /* TX FIFO size for FIFO 2 and 3 */
SHM_TXFIFO_SIZE45	EQU SHM(0x09C) /* TX FIFO size for FIFO 4 and 5 */
SHM_TXFIFO_SIZE67	EQU SHM(0x09E) /* TX FIFO size for FIFO 6 and 7 */

/* Background noise */
SHM_JSSI0	EQU SHM(0x088) /* Measure JSSI 0 */
SHM_JSSI1	EQU SHM(0x08A) /* Measure JSSI 1 */
SHM_JSSIAUX	EQU SHM(0x08C) /* Measure JSSI AUX */

/* Crypto engine */
SHM_DEFAULTIV	EQU SHM(0x03C) /* Default IV location */
SHM_NRRXTRANS	EQU SHM(0x03E) /* # of soft RX transmitter addresses (max 8) */
SHM_KTP	EQU SHM(0x056) /* Key table pointer */
SHM_TKIP_P1KEYS	EQU SHM(0x2E0) /* TKIP Phase 1 keys. */
SHM_KEYIDXBLOCK	EQU SHM(0x5D4) /* Key index/algorithm block. */

/* WME variables */
SHM_EDCFSTAT	EQU SHM(0x00E) /* EDCF status */
SHM_TXFCUR	EQU SHM(0x030) /* TXF current index */
SHM_EDCFQ	EQU SHM(0x240) /* EDCF Q info */
SHM_EDCFQCUR	EQU SHM(0x260) /* EDCF info for the current (the only one!) queue */
SHM_EDCFQ_TXOP	EQU SHM_OFFSET(0x00)
SHM_EDCFQ_CWMIN	EQU SHM_OFFSET(0x02)
SHM_EDCFQ_CWMAX	EQU SHM_OFFSET(0x04)
SHM_EDCFQ_CWCUR	EQU SHM_OFFSET(0x06)
SHM_EDCFQ_AIFS	EQU SHM_OFFSET(0x08)
SHM_EDCFQ_BSLOTS	EQU SHM_OFFSET(0x0A)
SHM_EDCFQ_REGGAP	EQU SHM_OFFSET(0x0C)
SHM_EDCFQ_STATUS	EQU SHM_OFFSET(0x0E) /* Informations about retries */

/* Powersave mode related variables */
SHM_SLOTT	EQU SHM(0x010) /* Slot time */
SHM_DTIMPER	EQU SHM(0x012) /* DTIM period */
SHM_NOSLPZNATDTIM	EQU SHM(0x04C) /* NOSLPZNAT DTIM */

/* Beacon/AP variables */
SHM_BTL0	EQU SHM(0x018) /* Beacon template length 0 */
SHM_BTL1	EQU SHM(0x01A) /* Beacon template length 1 */
SHM_BTSFOFF	EQU SHM(0x01C) /* Beacon TSF offset */
SHM_TIMBPOS	EQU SHM(0x01E) /* TIM B position in beacon */
SHM_MCASTCOOKIE	EQU SHM(0x0A8) /* Last bcast/mcast frame ID */
SHM_SFFBLIM	EQU SHM(0x044) /* Short frame fallback retry limit */
SHM_LFFBLIM	EQU SHM(0x046) /* Long frame fallback retry limit */
SHM_BEACPHYCTL	EQU SHM(0x054) /* Beacon PHY TX control word (see PHY TX control) */
SHM_EXTNPHYCTL	EQU SHM(0x0B0) /* Extended bytes for beacon PHY control (N) */

/* ACK/CTS control */
SHM_ACKCTSPHYCTL	EQU SHM(0x022) /* ACK/CTS PHY control word (see PHY TX control) */

/* Probe response variables */
SHM_PRSSID	EQU SHM(0x160) /* Probe Response SSID */
SHM_PRSSIDLEN	EQU SHM(0x048) /* Probe Response SSID length */
SHM_PRTLEN	EQU SHM(0x04A) /* Probe Response template length */
SHM_PRMAXTIME	EQU SHM(0x074) /* Probe Response max time */
SHM_PRPHYCTL	EQU SHM(0x188) /* Probe Response PHY TX control word */

/* Rate tables */
SHM_OFDMDIRECT	EQU SHM(0x1C0) /* Pointer to OFDM direct map */
SHM_OFDMBASIC	EQU SHM(0x1E0) /* Pointer to OFDM basic rate map */
SHM_CCKDIRECT	EQU SHM(0x200) /* Pointer to CCK direct map */
SHM_CCKBASIC	EQU SHM(0x220) /* Pointer to CCK basic rate map */

/* Microcode soft registers */
SHM_UCODEREV	EQU SHM(0x000) /* Microcode revision */
SHM_UCODEPATCH	EQU SHM(0x002) /* Microcode patchlevel */
SHM_UCODEDATE	EQU SHM(0x004) /* Microcode date */
SHM_UCODETIME	EQU SHM(0x006) /* Microcode time */
SHM_UCODESTAT	EQU SHM(0x040) /* Microcode debug status code */
SHM_UCODESTAT_INVALID	EQU 0
SHM_UCODESTAT_INIT	EQU 1
SHM_UCODESTAT_ACTIVE	EQU 2
SHM_UCODESTAT_SUSP	EQU 3 /* suspended */
SHM_UCODESTAT_SLEEP	EQU 4 /* asleep (PS) */
SHM_MAXBFRAMES	EQU SHM(0x080) /* Maximum number of frames in a burst */
SHM_SPUWKUP	EQU SHM(0x094) /* pre-wakeup for synth PU in us */
SHM_PRETBTT	EQU SHM(0x096) /* pre-TBTT in us */

SHM_CURMOD	EQU SHM(0x7FC) /* modulation used by the current rx or tx frame */
SHM_TXHEADER	EQU SHM(0x83C) /* start of the tx header buffer in shm */
SHM_RXHEADER	EQU SHM(0xA08) /* start of the tx header buffer in shm */

SHM_BEACON_TIM_PTR	EQU SHM(0xAB0) /* temporary memory buffer for beacon analysis */

SHM_BCNVAL0	EQU SHM(0x65C) /* Values within second level tables used for beacon */
SHM_BCNVAL1	EQU SHM(0x6FC) /* Values within second level tables used for beacon */

/* Received frame header fields */

RX_FRAME_PLCP_0	EQU SHM_OFFSET(0x00)
RX_FRAME_PLCP_1	EQU SHM_OFFSET(0x02)
RX_FRAME_PLPC_2	EQU SHM_OFFSET(0x04)
RX_FRAME_FC	EQU SHM_OFFSET(0x06)
RX_FRAME_DURATION	EQU SHM_OFFSET(0x08)
RX_FRAME_ADDR1_1	EQU SHM_OFFSET(0x0A)
RX_FRAME_ADDR1_2	EQU SHM_OFFSET(0x0C)
RX_FRAME_ADDR1_3	EQU SHM_OFFSET(0x0E)
RX_FRAME_ADDR2_1	EQU SHM_OFFSET(0x10)
RX_FRAME_ADDR2_2	EQU SHM_OFFSET(0x12)
RX_FRAME_ADDR2_3	EQU SHM_OFFSET(0x14)
RX_FRAME_ADDR3_1	EQU SHM_OFFSET(0x16)
RX_FRAME_ADDR3_2	EQU SHM_OFFSET(0x18)
RX_FRAME_ADDR3_3	EQU SHM_OFFSET(0x1A)

RX_FRAME_BCN_TIMESTAMP_0	EQU SHM_OFFSET(0x1E)
RX_FRAME_BCN_TIMESTAMP_1	EQU SHM_OFFSET(0x20)
RX_FRAME_BCN_TIMESTAMP_2	EQU SHM_OFFSET(0x22)
RX_FRAME_BCN_TIMESTAMP_3	EQU SHM_OFFSET(0x24)

/* RX-header for the driver.
 * The RXE will take it from here and put it into the DMA FIFO. */
SHM_RXHDR	EQU SHM(0xA88) /* start of the RX driver header */
SHM_RXHDR_LEN	EQU 0xA /* length of this header in 16bit words */
SHM_RXHDR_FLEN	EQU SHM(0xA88) /* frame length, not including the RX header length */
SHM_RXHDR_PAD	EQU SHM(0xA8A) /* unused padding */
SHM_RXHDR_PHYST0	EQU SHM(0xA8C) /* PHY RX Status 0 */
SHM_RXHDR_PHYST1	EQU SHM(0xA8E) /* PHY RX Status 1 */
SHM_RXHDR_PHYST2	EQU SHM(0xA90) /* PHY RX Status 2 */
SHM_RXHDR_PHYST3	EQU SHM(0xA92) /* PHY RX Status 3 */
SHM_RXHDR_MACST_LOW	EQU SHM(0xA94) /* MAC RX Status (low 16 bits) */
MACSTAT0_FCSERR	EQU 0 /* bit0: FCS error */
MACSTAT0_RESP	EQU 1 /* bit1: Response frame transmitted */
MACSTAT0_PADDING	EQU 2 /* bit2: Pad bytes present */
MACSTAT0_DEC	EQU 3 /* bit3: Decryption attempted */
MACSTAT0_DECERR	EQU 4 /* bit4: Decrypt error */
SHM_RXHDR_MACST_HIGH	EQU SHM(0xA96) /* MAX RX Status (high 16 bits) */
SHM_RXHDR_MACTIME	EQU SHM(0xA98) /* MAC time (time of first MAC symbol plus PHY delay */
SHM_RXHDR_RXCHAN	EQU SHM(0xA9A) /* RX Channel */

SHM_BGN_START_TSF1	EQU SHM(0xAD8) /* TSF word1 when the measurement started */
SHM_WAIT10_CLOCK	EQU SHM(0xADA) /* Clock is stored here when waiting 10us after tx without bg noise sampling */
SHM_LAST_RX_ANTENNA	EQU SHM(0xAE6) /* Last antenna that received a frame */


/* TX header WORD(!) offsets. These are used as offsets into the TX header
 * information fields in SHM for each FIFO via offset register pointer. 
 * This layout is v351 compliant */
TXHDR_MACLO	EQU SHM_OFFSET(0x00) /* MAC control lo */
TXHDR_MACLO_DFCS	EQU 6 /* bit6: Do not generate FCS */
TXHDR_MACHI	EQU SHM_OFFSET(0x02) /* MAC control hi */
TXHDR_FCTL	EQU SHM_OFFSET(0x04) /* Frame Control field copy */
TXHDR_FES	EQU SHM_OFFSET(0x06) /* TX FES Time Normal */
TXHDR_PHYCTL	EQU SHM_OFFSET(0x08) /* PHY control word */
TXHDR_PHYCTL1	EQU SHM_OFFSET(0x0A) /* PHY control word 1 */
TXHDR_PHYCTL1FB	EQU SHM_OFFSET(0x0C) /* PHY control word 1 for fallback */
TXHDR_PHYCTL1RTS	EQU SHM_OFFSET(0x0E) /* PHY control word 1 RTS */
TXHDR_PHYCTL1RTSFB	EQU SHM_OFFSET(0x10) /* PHY control word 1 RTS for fallback */
TXHDR_PHYRATES	EQU SHM_OFFSET(0x12) /* PHY rates */
TXHDR_EFT	EQU SHM_OFFSET(0x14) /* Extra Frame Types */
TXHDR_IV	EQU SHM_OFFSET(0x16) /* IV / crypto field */
TXHDR_RA	EQU SHM_OFFSET(0x26) /* Tx Frame receiver address */
TXHDR_FESFB	EQU SHM_OFFSET(0x2C) /* TX FES Time fallback */
TXHDR_RTSPLCPFB	EQU SHM_OFFSET(0x2E) /* RTS PLCP fallback */
TXHDR_RTSDURFB	EQU SHM_OFFSET(0x34) /* RTS duration fallback */
TXHDR_PLCPFB0	EQU SHM_OFFSET(0x36) /* PLCP fallback word 0 */
TXHDR_PLCPFB1	EQU SHM_OFFSET(0x38) /* PLCP fallback word 1 */
TXHDR_DURFB	EQU SHM_OFFSET(0x3C) /* Duration fallback */
TXHDR_MIMOML	EQU SHM_OFFSET(0x3E) /* MIMO mode length */
TXHDR_MIMOFBRL	EQU SHM_OFFSET(0x40) /* MIMO fallback rate length */
TXHDR_TOLO	EQU SHM_OFFSET(0x42) /* Timeout low */
TXHDR_TOHI	EQU SHM_OFFSET(0x44) /* Timeout high */
TXHDR_UNUSED	EQU SHM_OFFSET(0x4A) /* Unused */
TXHDR_COOKIE	EQU SHM_OFFSET(0x4C) /* Frame ID */
TXHDR_STAT	EQU SHM_OFFSET(0x4E) /* Status */
TXHDR_RTSPLCP	EQU SHM_OFFSET(0x50) /* RTS PLCP header */
TXHDR_RTSSEQCTR	EQU SHM_OFFSET(0x52) /* RTS PLCP sequence counter */
TXHDR_RTSPHYSTAT	EQU SHM_OFFSET(0x54) /* RTS PLCP phy status */
TXHDR_RTS	EQU SHM_OFFSET(0x56) /* RTS frame */
TXHDR_HK4	EQU SHM_OFFSET(0x58) /* Housekeeping field 4 */
TXHDR_HK5	EQU SHM_OFFSET(0x5A) /* Housekeeping field 5 */
TXHDR_UNUSED2	EQU SHM_OFFSET(0x66) /* Unused padding */

TXHDR_LEN	EQU 80 /* Length of this header in 16bit words */

/* END ABI: End of the driver ABI definitions */

ENDIF /* SHARED_MEMORY_H_ */

// vim: syntax=b43 ts=8

// SPDX-License-Identifier: GPL-2.0+
/*
 * Mailbox transport to the LAN8044's on-die MCU (drivers/net/phy/malibu25.c).
 *
 * This is the plumbing everything MCU-dependent runs over -- firmware
 * download in DFU mode today, KR ANEG later -- not a feature on its own.
 * malibu25_mcu_mbox_probe() is the bench primitive: build one packet, send
 * it, return whatever comes back. See malibu25_mcu.h for the register
 * layout and the address-translation caveat.
 */

#include <errno.h>
#include <phy.h>
#include <time.h>
#include <u-boot/crc.h>
#include <u-boot/sha256.h>
#include <linux/bitops.h>
#include <linux/delay.h>
#include <linux/kernel.h>
#include <linux/string.h>

#include "malibu25.h"
#include "malibu25_mcu.h"
#include "malibu25_mcu_fw.h"

#define M25_MCU_POLL_MS			1
#define M25_MCU_BUSY_TIMEOUT_MS		500
#define M25_MCU_RESP_TIMEOUT_MS		500
#define M25_MCU_DFU_MODE_TIMEOUT_MS	200
#define M25_MCU_FIRST_PKT_TIMEOUT_MS	200
#define M25_MCU_APP_READY_TIMEOUT_MS	2000

static int m25_mcu_read32(struct phy_device *phydev, u16 lo_addr, u32 *val)
{
	int lo, hi;

	lo = phy_read_mmd(phydev, M25_MMD_GLOBAL, lo_addr);
	if (lo < 0)
		return lo;
	hi = phy_read_mmd(phydev, M25_MMD_GLOBAL, lo_addr + 1);
	if (hi < 0)
		return hi;

	*val = (u16)lo | ((u32)(u16)hi << 16);

	return 0;
}

/*
 * These 32-bit registers commit atomically on the low-half write, using
 * whatever high half was most recently staged -- write high first or the
 * previous word's high half gets committed instead of this one's. Measured
 * live: writing low-then-high left every word's committed high half one
 * word behind what was written for it.
 */
static int m25_mcu_write32(struct phy_device *phydev, u16 lo_addr, u32 val)
{
	int ret;

	ret = phy_write_mmd(phydev, M25_MMD_GLOBAL, lo_addr + 1, val >> 16);
	if (ret < 0)
		return ret;

	return phy_write_mmd(phydev, M25_MMD_GLOBAL, lo_addr, val & 0xffff);
}

/*
 * Read-modify-write of a bitfield in an is32 (32-bit) register, any MMD --
 * same hi-before-low write ordering as m25_mcu_write32(), same reason.
 */
static int m25_mcu_rmw32(struct phy_device *phydev, int mmd, u16 lo_addr,
			 u32 mask, u32 set)
{
	int lo, hi;
	u32 cur;

	lo = phy_read_mmd(phydev, mmd, lo_addr);
	if (lo < 0)
		return lo;
	hi = phy_read_mmd(phydev, mmd, lo_addr + 1);
	if (hi < 0)
		return hi;

	cur = (u16)lo | ((u32)(u16)hi << 16);
	cur = (cur & ~mask) | set;

	lo = phy_write_mmd(phydev, mmd, lo_addr + 1, cur >> 16);
	if (lo < 0)
		return lo;

	return phy_write_mmd(phydev, mmd, lo_addr, cur & 0xffff);
}

/*
 * Header + payload + CRC into buf, which must hold M25_MCU_PKT_MAX_LEN
 * bytes. Returns the packet length, or a negative error.
 */
static int m25_mcu_build_packet(u8 cmd, const u8 *payload, int len, u8 *buf)
{
	struct m25_mcu_pkt_hdr *hdr = (struct m25_mcu_pkt_hdr *)buf;
	u16 crc;

	if (len < 0 || len > M25_MCU_PKT_MAX_PAYLOAD)
		return -EINVAL;

	hdr->cmd = cmd;
	hdr->reserved = M25_MCU_PKT_RESERVED;
	hdr->len = M25_MCU_PKT_HDR_LEN + len + M25_MCU_PKT_CRC_LEN;

	if (payload && len)
		memcpy(buf + M25_MCU_PKT_HDR_LEN, payload, len);

	crc = crc16_ccitt(M25_MCU_CRC_INIT, buf, M25_MCU_PKT_HDR_LEN + len);
	buf[M25_MCU_PKT_HDR_LEN + len] = crc & 0xff;
	buf[M25_MCU_PKT_HDR_LEN + len + 1] = crc >> 8;

	return hdr->len;
}

static int m25_mcu_validate_packet(const u8 *buf, int len)
{
	u16 crc, pkt_crc;

	if (len < M25_MCU_PKT_HDR_LEN + M25_MCU_PKT_CRC_LEN)
		return -EINVAL;

	crc = crc16_ccitt(M25_MCU_CRC_INIT, buf, len - M25_MCU_PKT_CRC_LEN);
	pkt_crc = buf[len - M25_MCU_PKT_CRC_LEN] |
		  (buf[len - M25_MCU_PKT_CRC_LEN + 1] << 8);

	return crc == pkt_crc ? 0 : -EIO;
}

/*
 * Write the packet as sequential 32-bit words starting at CMD_BASE, then
 * signal the request. Waits out any previous command's busy indicator
 * first, matching the vendor sequence -- ported as-is, not inferred.
 */
static int m25_mcu_send_request(struct phy_device *phydev, const u8 *pkt,
				int len)
{
	unsigned long start;
	u32 mask, word;
	int words, i, ret;

	start = get_timer(0);
	do {
		ret = m25_mcu_read32(phydev, M25_MCU_MAILBOX_MCU_MASK_LO,
				     &mask);
		if (ret < 0)
			return ret;
		if (!(mask & M25_MCU_MASK_INTR_ENABLE))
			break;
		mdelay(M25_MCU_POLL_MS);
	} while (get_timer(start) < M25_MCU_BUSY_TIMEOUT_MS);

	if (mask & M25_MCU_MASK_INTR_ENABLE)
		return -EBUSY;

	words = DIV_ROUND_UP(len, 4);
	for (i = 0; i < words; i++) {
		word = 0;
		memcpy(&word, pkt + i * 4, min(4, len - i * 4));
		ret = m25_mcu_write32(phydev,
				      M25_MCU_MAILBOX_CMD_BASE + i * 2, word);
		if (ret < 0)
			return ret;
	}

	ret = m25_mcu_write32(phydev, M25_MCU_MAILBOX_MCU_MASK_LO,
			      M25_MCU_MASK_INTR_ENABLE);
	if (ret < 0)
		return ret;

	return m25_mcu_write32(phydev, M25_MCU_MAILBOX_FLAG_LO,
			       M25_MCU_FLAG_SET_REQUEST);
}

/*
 * Poll for the response flag, read the response back from RESP_BASE, and
 * clear the flag. resp_buf must hold M25_MCU_PKT_MAX_LEN bytes; *resp_len is
 * set to the response packet's own length field.
 */
static int m25_mcu_read_response(struct phy_device *phydev, u8 *resp_buf,
				 int *resp_len)
{
	struct m25_mcu_pkt_hdr *hdr;
	unsigned long start;
	u32 flag, word;
	int words, i, ret;

	start = get_timer(0);
	do {
		ret = m25_mcu_read32(phydev, M25_MCU_MAILBOX_FLAG_LO, &flag);
		if (ret < 0)
			return ret;
		if (flag & M25_MCU_FLAG_HOST_INTR)
			break;
		mdelay(M25_MCU_POLL_MS);
	} while (get_timer(start) < M25_MCU_RESP_TIMEOUT_MS);

	if (!(flag & M25_MCU_FLAG_HOST_INTR))
		return -ETIMEDOUT;

	ret = m25_mcu_read32(phydev, M25_MCU_MAILBOX_RESP_BASE, &word);
	if (ret < 0)
		return ret;
	memcpy(resp_buf, &word, 4);

	hdr = (struct m25_mcu_pkt_hdr *)resp_buf;
	if (hdr->len < M25_MCU_PKT_HDR_LEN || hdr->len > M25_MCU_PKT_MAX_LEN)
		return -EIO;
	*resp_len = hdr->len;

	words = DIV_ROUND_UP(hdr->len, 4);
	for (i = 1; i < words; i++) {
		ret = m25_mcu_read32(phydev,
				     M25_MCU_MAILBOX_RESP_BASE + i * 2,
				     &word);
		if (ret < 0)
			return ret;
		memcpy(resp_buf + i * 4, &word,
		       min(4, hdr->len - i * 4));
	}

	return m25_mcu_write32(phydev, M25_MCU_MAILBOX_FLAG_LO,
			       M25_MCU_FLAG_CLEAR_RESPONSE);
}

int malibu25_mcu_mbox_probe(struct phy_device *phydev, u8 cmd,
			    const u8 *payload, int len, u8 *resp,
			    int *resp_len)
{
	u8 pkt[M25_MCU_PKT_MAX_LEN];
	int pkt_len, ret;

	pkt_len = m25_mcu_build_packet(cmd, payload, len, pkt);
	if (pkt_len < 0)
		return pkt_len;

	ret = m25_mcu_send_request(phydev, pkt, pkt_len);
	if (ret < 0)
		return ret;

	ret = m25_mcu_read_response(phydev, resp, resp_len);
	if (ret < 0)
		return ret;

	return m25_mcu_validate_packet(resp, *resp_len);
}

/*
 * Send one command and require the MCU to acknowledge that same command.
 * With resp, the response packet is left there, which must hold
 * M25_MCU_PKT_MAX_LEN bytes, and its payload length goes to *payload_len.
 * Without, only the acknowledgment is checked.
 */
static int m25_mcu_command(struct phy_device *phydev, u8 cmd,
			   const u8 *payload, int len, u8 *resp,
			   int *payload_len)
{
	struct m25_mcu_pkt_hdr *hdr;
	u8 buf[M25_MCU_PKT_MAX_LEN];
	int resp_len, ret;

	if (!resp)
		resp = buf;

	ret = malibu25_mcu_mbox_probe(phydev, cmd, payload, len, resp,
				      &resp_len);
	if (ret < 0)
		return ret;

	hdr = (struct m25_mcu_pkt_hdr *)resp;
	if (hdr->cmd != cmd + M25_MCU_RESP_ACK) {
		if (hdr->cmd == cmd + M25_MCU_RESP_NACK &&
		    resp_len > M25_MCU_PKT_HDR_LEN + M25_MCU_PKT_CRC_LEN)
			printf("%s: addr %d: MCU refused command 0x%02x, error 0x%02x\n",
			       phydev->bus->name, phydev->addr, cmd,
			       resp[M25_MCU_PKT_HDR_LEN]);
		else
			printf("%s: addr %d: MCU rejected command 0x%02x (replied 0x%02x)\n",
			       phydev->bus->name, phydev->addr, cmd, hdr->cmd);
		return -EIO;
	}

	if (payload_len)
		*payload_len = resp_len - M25_MCU_PKT_HDR_LEN -
			       M25_MCU_PKT_CRC_LEN;

	return 0;
}

/*
 * Reset into DFU mode, matching malibu_mcu_start's proven mechanics
 * (STRAP_OVERRIDE_REG, then BLOCK_LVL_SOFT_RESET2) but as a single driver
 * call with no console round trip before what follows -- the DFU-mode
 * window is short enough that two separate console commands reliably miss
 * it. Polls first for MCU_BOOT_STATUS == BOOT_STS_DFU_MODE, then for the
 * flag register's DFU_FIRST_PKT bit; both were measured live with 0 ms to
 * spare once polled this way, right after the previous, coarser attempt
 * (malibu_mcu_start's own poll for a "ready" flag that can never assert
 * without firmware) reliably missed the window.
 */
int malibu25_mcu_reset_to_dfu_mode(struct phy_device *phydev)
{
	unsigned long start;
	u32 flag;
	int ret, status;

	ret = phy_write_mmd(phydev, M25_MMD_GLOBAL, M25_MCU_STRAP_OVERRIDE_REG,
			    M25_MCU_STRAP_DFU | M25_MCU_STRAP_SERDES_INIT);
	if (ret < 0)
		return ret;

	ret = phy_write_mmd(phydev, M25_MMD_GLOBAL,
			    M25_MCU_BLOCK_LVL_SOFT_RESET2,
			    M25_MCU_SW_RESET_MCU);
	if (ret < 0)
		return ret;

	start = get_timer(0);
	do {
		status = phy_read_mmd(phydev, M25_MMD_GLOBAL,
				      M25_MCU_BOOT_STATUS_REG);
		if (status < 0)
			return status;
	} while (status != M25_MCU_BOOT_STS_DFU_MODE &&
		 get_timer(start) < M25_MCU_DFU_MODE_TIMEOUT_MS);

	if (status != M25_MCU_BOOT_STS_DFU_MODE)
		return -ETIMEDOUT;

	start = get_timer(0);
	do {
		ret = m25_mcu_read32(phydev, M25_MCU_MAILBOX_FLAG_LO, &flag);
		if (ret < 0)
			return ret;
	} while (!(flag & M25_MCU_FLAG_DFU_FIRST_PKT) &&
		 get_timer(start) < M25_MCU_FIRST_PKT_TIMEOUT_MS);

	if (!(flag & M25_MCU_FLAG_DFU_FIRST_PKT))
		return -ETIMEDOUT;

	return 0;
}

/*
 * One eMEM_READ round trip: address (4 bytes LE) + length (2 bytes LE) as
 * the request payload, raw bytes straight back as the response payload --
 * no extra framing beyond the standard packet header and CRC. Exported
 * because reading the firmware's KR log is nothing more than walking MCU
 * data RAM with this.
 */
int malibu25_mcu_mem_read(struct phy_device *phydev, u32 addr, u8 *buf,
			  int len)
{
	u8 req[6], resp[M25_MCU_PKT_MAX_LEN];
	int ret;

	if (len < 0 || len > M25_MCU_PKT_MAX_PAYLOAD)
		return -EINVAL;

	req[0] = addr & 0xff;
	req[1] = (addr >> 8) & 0xff;
	req[2] = (addr >> 16) & 0xff;
	req[3] = (addr >> 24) & 0xff;
	req[4] = len & 0xff;
	req[5] = (len >> 8) & 0xff;

	ret = m25_mcu_command(phydev, M25_MCU_CMD_MEM_READ, req, sizeof(req),
			      resp, NULL);
	if (ret < 0)
		return ret;

	memcpy(buf, resp + M25_MCU_PKT_HDR_LEN, len);

	return 0;
}

/*
 * The four UNG_MALIBU_25G-2476 erratum reads (results unused), then the
 * real image, chunked at the mailbox's own maximum payload and sent as
 * DFU_UPDATE packets. Each chunk's response must be a clean ACK.
 */
static int m25_mcu_dfu_send_image(struct phy_device *phydev)
{
	static const u32 ung_2476_addrs[] = {
		M25_MCU_UNG_2476_ADDR_0, M25_MCU_UNG_2476_ADDR_1,
		M25_MCU_UNG_2476_ADDR_2, M25_MCU_UNG_2476_ADDR_3,
	};
	u8 scratch[4];
	int total = sizeof(malibu25_mcu_fw_data);
	int offset, chunk_len, i, ret;

	for (i = 0; i < ARRAY_SIZE(ung_2476_addrs); i++) {
		ret = malibu25_mcu_mem_read(phydev, ung_2476_addrs[i],
					    scratch, sizeof(scratch));
		if (ret < 0)
			return ret;
	}

	for (offset = 0; offset < total; offset += chunk_len) {
		chunk_len = min(M25_MCU_PKT_MAX_PAYLOAD, total - offset);

		ret = m25_mcu_command(phydev, M25_MCU_CMD_DFU_UPDATE,
				      malibu25_mcu_fw_data + offset,
				      chunk_len, NULL, NULL);
		if (ret < 0) {
			printf("%s: addr %d: DFU chunk at offset %d failed (%d)\n",
			       phydev->bus->name, phydev->addr, offset, ret);
			return ret;
		}
	}

	return 0;
}

/*
 * Poll for MAILBOX_MCU_READY -- the same flag malibu_mcu_start polls right
 * after reset, where it can never assert without firmware already
 * running. Run here after streaming completes instead.
 */
static int m25_mcu_wait_app_ready(struct phy_device *phydev)
{
	unsigned long start;
	u32 flag;
	int ret;

	start = get_timer(0);
	do {
		ret = m25_mcu_read32(phydev, M25_MCU_MAILBOX_FLAG_LO, &flag);
		if (ret < 0)
			return ret;
		if (flag & M25_MCU_FLAG_MCU_READY)
			return 0;
		mdelay(M25_MCU_POLL_MS);
	} while (get_timer(start) < M25_MCU_APP_READY_TIMEOUT_MS);

	return -ETIMEDOUT;
}

/**
 * m25_mcu_post1_channel() - POST1 RAM_INIT for one channel
 * @phydev: the channel
 * @channel_id: this channel's index within its package (0-3), caller-
 *		supplied -- see the comment above M25_MCU_P1_STATUS in
 *		malibu25_mcu.h for why this isn't read from hardware
 *
 * Ported from the vendor's lan80xx_ram_init(): resets the MAC and MACsec
 * datapaths, re-initialises this channel's line-side RAM, then resets the
 * FC buffer controller to recover from any corruption RAM_INIT caused while
 * traffic was flowing. The MCU's boot ROM will not switch from its DFU
 * bootloader to running application firmware without this having run on
 * every channel of the package.
 *
 * This board is confirmed A1 silicon, which always takes this plain
 * RAM_INIT path -- the vendor's alternative, a BIST self-test, is
 * unreachable on this hardware and not ported.
 */
static int m25_mcu_post1_channel(struct phy_device *phydev, int channel_id)
{
	u32 slice_bits = M25_MCU_SLICE_CONFIG_MAC_RETIME |
			 M25_MCU_SLICE_CONFIG_BIST_CLK;
	int ret, busy;

	ret = phy_modify_mmd(phydev, M25_MMD_GLOBAL, M25_MCU_P1_STATUS,
			     M25_MCU_P1_BIST_BYPASS, M25_MCU_P1_BIST_BYPASS);
	if (ret < 0)
		return ret;
	ret = phy_modify_mmd(phydev, M25_MMD_GLOBAL, M25_MCU_P1_STATUS,
			     M25_MCU_P1_SLICE0_PASS << channel_id,
			     M25_MCU_P1_SLICE0_PASS << channel_id);
	if (ret < 0)
		return ret;

	ret = phy_modify_mmd(phydev, M25_MMD_LINE_PMA, M25_MCU_SLICE_CONFIG,
			     slice_bits, slice_bits);
	if (ret < 0)
		return ret;

	ret = m25_mcu_rmw32(phydev, M25_MMD_LINE_PCS, M25_MCU_LINE_MAC_ENA_LO,
			    M25_MCU_MAC_ENA_RX_RST | M25_MCU_MAC_ENA_TX_RST, 0);
	if (ret < 0)
		return ret;
	ret = m25_mcu_rmw32(phydev, M25_MMD_LINE_PCS, M25_MCU_HOST_MAC_ENA_LO,
			    M25_MCU_MAC_ENA_RX_RST | M25_MCU_MAC_ENA_TX_RST, 0);
	if (ret < 0)
		return ret;
	ret = m25_mcu_rmw32(phydev, M25_MMD_MACSEC_INGR, M25_MCU_MACSEC_ENA_LO,
			    M25_MCU_MACSEC_SW_RST, 0);
	if (ret < 0)
		return ret;
	ret = m25_mcu_rmw32(phydev, M25_MMD_MACSEC_EGR, M25_MCU_MACSEC_ENA_LO,
			    M25_MCU_MACSEC_SW_RST, 0);
	if (ret < 0)
		return ret;

	ret = phy_write_mmd(phydev, M25_MMD_LINE_PMA, M25_MCU_LINE_RAM_INIT,
			    M25_MCU_P1_TRIGGER);
	if (ret < 0)
		return ret;

	udelay(50);

	ret = m25_mcu_rmw32(phydev, M25_MMD_LINE_PCS, M25_MCU_FC_INGR_ECC_LO,
			    M25_MCU_FC_ECC_SWRST, M25_MCU_FC_ECC_SWRST);
	if (ret < 0)
		return ret;
	ret = m25_mcu_rmw32(phydev, M25_MMD_LINE_PCS, M25_MCU_FC_EGR_ECC_LO,
			    M25_MCU_FC_ECC_SWRST, M25_MCU_FC_ECC_SWRST);
	if (ret < 0)
		return ret;

	ret = phy_modify_mmd(phydev, M25_MMD_LINE_PMA, M25_MCU_SLICE_CONFIG,
			     slice_bits, 0);
	if (ret < 0)
		return ret;

	busy = phy_read_mmd(phydev, M25_MMD_LINE_PMA, M25_MCU_LINE_RAM_INIT_BUSY);
	if (busy < 0)
		return busy;

	if (busy) {
		phy_modify_mmd(phydev, M25_MMD_GLOBAL,
			       M25_MCU_P1_INIT_STATUS_BASE + channel_id,
			       M25_MCU_P1_TRIGGER, 0);
		printf("%s: addr %d: channel %d RAM_INIT did not complete\n",
		       phydev->bus->name, phydev->addr, channel_id);
		return -ETIMEDOUT;
	}

	return phy_modify_mmd(phydev, M25_MMD_GLOBAL,
			      M25_MCU_P1_INIT_STATUS_BASE + channel_id,
			      M25_MCU_P1_TRIGGER, M25_MCU_P1_TRIGGER);
}

/*
 * Dump the MCU/POST1 state behind a stalled app-ready poll: BOOT_STATUS,
 * strap, mailbox flag, the package-level POST1 status and each channel's
 * per-channel init-status register. Bench diagnostic only, so a channel
 * read failing does not stop the rest from being printed.
 */
static void m25_mcu_dump_stall_state(struct phy_device *package[4])
{
	struct phy_device *phydev = package[0];
	u32 flag = 0;
	int boot_status, strap, p1_status, i;

	boot_status = phy_read_mmd(phydev, M25_MMD_GLOBAL,
				   M25_MCU_BOOT_STATUS_REG);
	strap = phy_read_mmd(phydev, M25_MMD_GLOBAL, M25_MCU_STRAP_OVERRIDE_REG);
	m25_mcu_read32(phydev, M25_MCU_MAILBOX_FLAG_LO, &flag);
	p1_status = phy_read_mmd(phydev, M25_MMD_GLOBAL, M25_MCU_P1_STATUS);

	printf("%s: addr %d: boot_status=0x%x strap=0x%x flag=0x%08x p1_status=0x%x\n",
	       phydev->bus->name, phydev->addr, boot_status, strap, flag,
	       p1_status);

	for (i = 0; i < 4; i++) {
		int init_status = phy_read_mmd(package[i], M25_MMD_GLOBAL,
					       M25_MCU_P1_INIT_STATUS_BASE + i);

		printf("%s: addr %d: channel %d init_status=0x%x\n",
		       package[i]->bus->name, package[i]->addr, i,
		       init_status);
	}
}

/**
 * malibu25_mcu_dfu_boot() - stream the vendor firmware image and start it
 * @package: the four channels of one package, any order (channel_id below
 *	     comes from the array index, so callers must supply it in
 *	     ascending channel order)
 *
 * The MCU has no persistent firmware store, so this runs on every boot: SHA
 * check the compiled-in image, reset into DFU mode, stream it in chunks
 * over the mailbox, arm the MCU's own interrupt mask for the last-packet
 * event and signal it, run the vendor's POST1 (package-wide RAM_INIT and
 * MAC/MACsec datapath reset, with traffic held in reset across it), then
 * wait for the MCU to switch to running the firmware and confirm its own
 * signature check passed.
 *
 * The interrupt-mask write is the actual gate: confirmed on the bench that
 * without it the MCU sits in DFU mode indefinitely even though the flag
 * bit it would otherwise be waiting on is set correctly, and confirmed
 * that with it alone (POST1 skipped) the MCU boots the same as with both.
 * POST1 is kept anyway because the vendor calls it unconditionally in this
 * strap configuration and it resets datapath state POST1 also owns, but it
 * is not what was gating the boot.
 *
 * The mailbox itself is package-wide state, identically visible from any
 * channel, so package[0] alone carries the streaming steps.
 */
int malibu25_mcu_dfu_boot(struct phy_device *package[4])
{
	struct phy_device *phydev = package[0];
	u8 digest[SHA256_SUM_LEN];
	u8 status;
	int ret, i;

	sha256_csum_wd(malibu25_mcu_fw_data, sizeof(malibu25_mcu_fw_data),
		       digest, CHUNKSZ_SHA256);
	if (memcmp(digest, malibu25_mcu_fw_sha256, SHA256_SUM_LEN)) {
		printf("%s: addr %d: firmware image SHA256 mismatch\n",
		       phydev->bus->name, phydev->addr);
		return -EINVAL;
	}

	ret = malibu25_mcu_reset_to_dfu_mode(phydev);
	if (ret < 0)
		return ret;

	ret = m25_mcu_dfu_send_image(phydev);
	if (ret < 0)
		return ret;

	ret = phy_read_mmd(phydev, M25_MMD_GLOBAL, M25_MCU_STRAP_OVERRIDE_REG);
	if (ret < 0)
		return ret;
	ret = phy_write_mmd(phydev, M25_MMD_GLOBAL, M25_MCU_STRAP_OVERRIDE_REG,
			    ret & ~M25_MCU_STRAP_DFU);
	if (ret < 0)
		return ret;

	/*
	 * Arm the MCU's own interrupt logic for the last-packet event -- a
	 * separate gate from the flag register bit below, which the MCU's
	 * DFU-mode handler apparently never reacts to on its own. Without
	 * this write the flag bit still sets and reads back correctly, but
	 * the MCU stays in DFU mode indefinitely (confirmed on the bench: a
	 * plain overwrite, not a read-modify-write, matching the vendor).
	 */
	ret = m25_mcu_write32(phydev, M25_MCU_MAILBOX_MCU_MASK_LO,
			      M25_MCU_FLAG_DFU_LAST_PKT);
	if (ret < 0)
		return ret;

	ret = m25_mcu_write32(phydev, M25_MCU_MAILBOX_FLAG_LO,
			      M25_MCU_FLAG_SET_LAST_PKT);
	if (ret < 0)
		return ret;

	for (i = 0; i < 4; i++) {
		ret = malibu25_traffic_stop(package[i]);
		if (ret < 0)
			return ret;
	}

	ret = 0;
	for (i = 0; i < 4; i++) {
		int chret = m25_mcu_post1_channel(package[i], i);

		if (chret < 0)
			ret = chret;
	}

	for (i = 0; i < 4; i++) {
		int rret = malibu25_traffic_resume(package[i]);

		if (rret < 0)
			return rret;
	}

	if (ret < 0)
		return ret;

	/*
	 * The vendor also clears P1_DONE on failure; skipped here since a
	 * failure above already returns before reaching this write, and the
	 * bit is never set to begin with on a fresh boot.
	 */
	ret = phy_modify_mmd(phydev, M25_MMD_GLOBAL, M25_MCU_P1_STATUS,
			     M25_MCU_P1_DONE, M25_MCU_P1_DONE);
	if (ret < 0)
		return ret;

	ret = m25_mcu_wait_app_ready(phydev);
	if (ret < 0) {
		printf("%s: addr %d: image streamed, mask armed and POST1 ran but the MCU never switched to running it (%d)\n",
		       phydev->bus->name, phydev->addr, ret);
		m25_mcu_dump_stall_state(package);
		return ret;
	}

	ret = malibu25_mcu_mem_read(phydev, M25_MCU_DFU_STATUS_ADDR, &status, 1);
	if (ret < 0)
		return ret;

	if (status & M25_MCU_DFU_SIGN_FAIL) {
		printf("%s: addr %d: firmware signature verification failed\n",
		       phydev->bus->name, phydev->addr);
		return -EIO;
	}

	return 0;
}

/**
 * malibu25_mcu_get_device_info() - read back the running firmware's identity
 * @phydev: the channel
 * @part_id: set to the reported part ID
 * @fw_version: set to the reported firmware version
 *
 * Only meaningful once malibu25_mcu_dfu_boot() has succeeded -- the
 * DFU-mode bootloader does not answer this command.
 */
int malibu25_mcu_get_device_info(struct phy_device *phydev, u16 *part_id,
				 u16 *fw_version)
{
	u8 resp[M25_MCU_PKT_MAX_LEN];
	u8 *payload = resp + M25_MCU_PKT_HDR_LEN;
	int len, ret;

	ret = m25_mcu_command(phydev, M25_MCU_CMD_GET_DEVICE_INFO, NULL, 0,
			      resp, &len);
	if (ret < 0)
		return ret;
	if (len < 6)
		return -EIO;

	*part_id = payload[0] | (payload[1] << 8);
	*fw_version = (payload[4] << 8) | payload[5];

	return 0;
}

bool malibu25_mcu_running(struct phy_device *phydev)
{
	u32 flag;

	return !m25_mcu_read32(phydev, M25_MCU_MAILBOX_FLAG_LO, &flag) &&
	       (flag & M25_MCU_FLAG_MCU_READY);
}

/*
 * Byte 0 of every KR command selects which channels and sides it applies
 * to: one bit per channel for the line side, the same four shifted up by
 * four for the host side.
 */
static u8 m25_mcu_kr_select(int channel_id, enum malibu25_kr_side side)
{
	u8 sel = 0;

	if (side == MALIBU25_KR_LINE || side == MALIBU25_KR_BOTH)
		sel |= BIT(channel_id + M25_MCU_KR_SIDE_LINE_SHIFT);
	if (side == MALIBU25_KR_HOST || side == MALIBU25_KR_BOTH)
		sel |= BIT(channel_id + M25_MCU_KR_SIDE_HOST_SHIFT);

	return sel;
}

static u32 m25_mcu_kr_adv_word(const struct malibu25_kr_adv *adv)
{
	u32 word = 0;

	/*
	 * The vendor drives the 10G request and ability bits from one flag,
	 * so requesting clause 74 at 10G always offers it too.
	 */
	if (adv->fec_10g)
		word |= M25_MCU_KR_ADV_10G_FEC_REQ |
			M25_MCU_KR_ADV_10G_FEC_ABIL;
	if (adv->fec_25g_r)
		word |= M25_MCU_KR_ADV_25G_RFEC_REQ;
	if (adv->fec_25g_rs)
		word |= M25_MCU_KR_ADV_25G_RSFEC_REQ;

	if (adv->speed_1g)
		word |= M25_MCU_KR_ADV_1G;
	if (adv->speed_10g)
		word |= M25_MCU_KR_ADV_10G;
	if (adv->speed_25g_kr_s)
		word |= M25_MCU_KR_ADV_25G_KR_S;
	if (adv->speed_25g)
		word |= M25_MCU_KR_ADV_25G_KR;

	/* One next-page flag drives all three of the vendor's enable bits */
	if (adv->next_page)
		word |= M25_MCU_KR_ADV_NP_ENABLE |
			M25_MCU_KR_ADV_NP_25G_KR |
			M25_MCU_KR_ADV_NP_25G_CR;
	if (adv->np_fec_r)
		word |= M25_MCU_KR_ADV_NP_R_FEC;
	if (adv->np_fec_rs)
		word |= M25_MCU_KR_ADV_NP_RS_FEC;

	/* Inverted: the wire bit bypasses training, the flag asks for it */
	if (adv->bypass_training)
		word |= M25_MCU_KR_ADV_BYPASS_TRAIN;

	if (adv->fw_hcd_resolve)
		word |= M25_MCU_KR_ADV_FW_HCD_RES;

	/* The four bits no vendor code sets -- unproven, see the header */
	if (adv->serdes_64bit)
		word |= M25_MCU_KR_ADV_SERDES_64BIT;
	if (adv->aneg_enable)
		word |= M25_MCU_KR_ADV_ANEG_ENABLE;
	if (adv->bypass_training_b16)
		word |= M25_MCU_KR_ADV_BYPASS_TRAIN_B16;
	if (adv->ber_enable)
		word |= M25_MCU_KR_ADV_BER_ENABLE;

	return word;
}

/**
 * malibu25_mcu_kr_aneg_start() - hand the MCU a clause-73 advertisement
 * @phydev: the channel
 * @channel_id: the channel's index within its package, 0-3
 * @side: which side, or both
 * @adv: what to advertise
 * @restart: restart a negotiation already in progress
 *
 * Three mailbox commands: the advertisement, the enable, and (unless
 * restart is false) a restart. Returns once the MCU has taken the request;
 * the negotiation and any link training then run on-chip, so poll
 * malibu25_kr_status() to see the outcome.
 *
 * The caller must bring the channel up at a fixed speed first, with
 * malibu25_config_fixed(), even though the point of autonegotiation is not
 * to fix a speed. Neither this function nor the MCU firmware configures the
 * PCS or the SerDes, and with neither configured the negotiation does not
 * start at all: the arbitration state machine stays at state 0 with an empty
 * AN_HIST and nothing on the wire. Measured as a clean before/after on a
 * cold boot -- AN_HIST 0x0000 with no prior configuration, 0x3106 and a
 * negotiation that runs to completion with it.
 *
 * Whether a full fixed-speed configuration is the minimum sufficient step,
 * or merely the one that was tested, is not established.
 *
 * Going the other way is fine: malibu25_config_fixed() restores a working
 * forced-speed link on a channel whose negotiation has completed, measured
 * on four pairs after a successful 25GBASE-KR negotiation.
 */
int malibu25_mcu_kr_aneg_start(struct phy_device *phydev, int channel_id,
			       enum malibu25_kr_side side,
			       const struct malibu25_kr_adv *adv, bool restart)
{
	u8 param[M25_MCU_KR_CFG_LEN];
	u32 word;
	int ret;

	if (channel_id < 0 || channel_id > 3)
		return -EINVAL;

	if (!adv->speed_1g && !adv->speed_10g && !adv->speed_25g &&
	    !adv->speed_25g_kr_s) {
		printf("%s: addr %d: no speed advertised -- this PHY negotiates 1G, 10G and 25G only\n",
		       phydev->bus->name, phydev->addr);
		return -EINVAL;
	}

	if ((adv->np_fec_r || adv->np_fec_rs) && !adv->next_page) {
		printf("%s: addr %d: next-page FEC advertised without next page enabled\n",
		       phydev->bus->name, phydev->addr);
		return -EINVAL;
	}

	/*
	 * Clear a training failure left by an earlier negotiation first. The
	 * firmware sets TR_FAIL when a training's max-wait timer expires and
	 * never clears it again, not on restart either; while it is set, the
	 * training logic ends every later training on that side as soon as it
	 * starts. Cleared here, a training that timed out costs one attempt,
	 * not the side for the rest of the boot.
	 */
	if (side == MALIBU25_KR_LINE || side == MALIBU25_KR_BOTH) {
		ret = phy_modify_mmd(phydev, M25_MMD_LINE_KR, M25_KR_PMD_STS,
				     M25_KR_PMD_STS_TR_FAIL, 0);
		if (ret < 0)
			return ret;
	}
	if (side == MALIBU25_KR_HOST || side == MALIBU25_KR_BOTH) {
		ret = phy_modify_mmd(phydev, M25_MMD_HOST_KR, M25_KR_PMD_STS,
				     M25_KR_PMD_STS_TR_FAIL, 0);
		if (ret < 0)
			return ret;
	}

	word = m25_mcu_kr_adv_word(adv);

	param[0] = m25_mcu_kr_select(channel_id, side);
	param[1] = word & 0xff;
	param[2] = (word >> 8) & 0xff;
	param[3] = (word >> 16) & 0xff;
	param[4] = (word >> 24) & 0xff;

	ret = m25_mcu_command(phydev, M25_MCU_CMD_SET_ANEGKR_CFG, param,
			      M25_MCU_KR_CFG_LEN, NULL, NULL);
	if (ret < 0)
		return ret;

	ret = m25_mcu_command(phydev, M25_MCU_CMD_ANEGKR_ENABLE, param,
			      M25_MCU_KR_SEL_LEN, NULL, NULL);
	if (ret < 0)
		return ret;

	if (restart) {
		ret = m25_mcu_command(phydev, M25_MCU_CMD_RESTART_ANEG, param,
				      M25_MCU_KR_SEL_LEN, NULL, NULL);
		if (ret < 0)
			return ret;
	}

	/*
	 * Bounce the datapath of the side negotiated once the firmware has the
	 * new advertisement. These resets take the KR function down with the
	 * PCS, so the negotiation state machine restarts against the config
	 * just handed over rather than continuing on whatever it held before.
	 *
	 * Only that side: resetting both takes the other side's link down,
	 * so negotiating the line side dropped a negotiated host link and the
	 * other way round. The reference's own negotiation start resets
	 * nothing; it holds both sides in reset only around a full mode
	 * configuration, and resets one side when it configures that side's
	 * FEC -- the same pulse as the RS-FEC FIFO one.
	 */
	if (side == MALIBU25_KR_BOTH) {
		ret = malibu25_traffic_stop(phydev);
		if (ret < 0)
			return ret;
		return malibu25_traffic_resume(phydev);
	}

	return malibu25_rsfec_fifo_kick(phydev, side == MALIBU25_KR_LINE);
}

#ifdef CONFIG_CMD_MALIBU_DEBUG
/**
 * malibu25_mcu_kr_aneg_get() - read back the MCU's clause-73 config table
 * @phydev: any channel of the package -- the table covers all eight ports
 * @cfg: filled with one configuration word per port, indexed line channels
 *       0-3 then host channels 0-3
 *
 * The counterpart of SET_ANEGKR_CFG, and the only way to see what the
 * firmware actually stored rather than what was sent to it. Nothing in the
 * vendor tree issues this command, so both shapes were established on
 * hardware -- see the command ID in the header for what that established.
 *
 * Unconfigured ports read back as zero. A port that has been configured
 * carries the advertisement word that was set for it, plus bit 17, which the
 * firmware raises itself.
 */
int malibu25_mcu_kr_aneg_get(struct phy_device *phydev,
			     u32 cfg[MALIBU25_KR_CFG_PORTS])
{
	u8 resp[M25_MCU_PKT_MAX_LEN];
	int len, i, ret;

	/*
	 * No request payload: this command is refused outright if given one,
	 * the channel/side select its siblings all take included.
	 */
	ret = m25_mcu_command(phydev, M25_MCU_CMD_GET_ANEGKR_CFG, NULL, 0,
			      resp, &len);
	if (ret < 0)
		return ret;

	if (len != MALIBU25_KR_CFG_PORTS * 4) {
		printf("%s: addr %d: GET_ANEGKR_CFG returned %d bytes, expected %d\n",
		       phydev->bus->name, phydev->addr, len,
		       MALIBU25_KR_CFG_PORTS * 4);
		return -EIO;
	}

	for (i = 0; i < MALIBU25_KR_CFG_PORTS; i++) {
		const u8 *w = resp + M25_MCU_PKT_HDR_LEN + i * 4;

		cfg[i] = w[0] | w[1] << 8 | w[2] << 16 | (u32)w[3] << 24;
	}

	return 0;
}

/**
 * malibu25_kr_log_partition() - where one port's KR log lives
 * @port_mask: the set of ports tracing, as handed to
 *             malibu25_mcu_kr_log_enable()
 * @channel_id: the channel's index within its package, 0-3
 * @side: which side -- one side only, since each is its own port here
 * @addr: filled in with the partition's start address
 * @len: filled in with its length
 *
 * The log region is divided evenly between the tracing ports, in ascending
 * order of their mask bits. So a partition's address is not a property of
 * the port alone: enabling a second port halves the first one's space and
 * moves everything after it. Callers must pass the same mask they enabled.
 *
 * Pure arithmetic -- no register or mailbox access.
 */
int malibu25_kr_log_partition(u8 port_mask, int channel_id,
			      enum malibu25_kr_side side, u32 *addr, u32 *len)
{
	int nports = 0, index = -1, bit, i;

	if (channel_id < 0 || channel_id > 3)
		return -EINVAL;
	if (side != MALIBU25_KR_LINE && side != MALIBU25_KR_HOST)
		return -EINVAL;

	bit = channel_id + (side == MALIBU25_KR_HOST ?
			    M25_MCU_KR_SIDE_HOST_SHIFT :
			    M25_MCU_KR_SIDE_LINE_SHIFT);
	if (!(port_mask & BIT(bit)))
		return -ENOENT;

	for (i = 0; i < 8; i++) {
		if (!(port_mask & BIT(i)))
			continue;
		if (i == bit)
			index = nports;
		nports++;
	}

	if (nports < 1 || nports > M25_KR_LOG_MAX_PORTS)
		return -EINVAL;

	*len = M25_KR_LOG_REGION_LEN / nports;
	*addr = M25_KR_LOG_BASE + *len * index;

	return 0;
}

/**
 * malibu25_mcu_kr_log_enable() - turn the firmware's KR trace on or off
 * @phydev: any channel of the package -- the mask selects which are traced
 * @port_mask: the complete set to trace, line channels 0-3 in bits 0-3 and
 *             host channels 0-3 in bits 4-7
 *
 * The mask is absolute, not a change: the firmware stores what it is given,
 * so disabling one port means resending the mask without that bit. At most
 * four ports can be traced at once, and each one traced shrinks every
 * partition -- see malibu25_kr_log_partition().
 *
 * Passing 0 disables tracing entirely. The vendor's host code refuses that
 * case rather than sending it, so whether the firmware accepts it is
 * untested; a refusal here is not necessarily a fault.
 */
int malibu25_mcu_kr_log_enable(struct phy_device *phydev, u8 port_mask)
{
	if (hweight8(port_mask) > M25_KR_LOG_MAX_PORTS)
		return -EINVAL;

	return m25_mcu_command(phydev, M25_MCU_CMD_ENABLE_KR_LOG, &port_mask,
			       1, NULL, NULL);
}

/**
 * malibu25_mcu_kr_log_reset() - zero a region of KR log memory
 * @phydev: the channel whose MCU owns the memory
 * @addr: start address in MCU data RAM
 * @len: how many bytes to clear
 *
 * Worth doing before every negotiation being investigated: the records are
 * appended, and an old run left in place is indistinguishable from a new one
 * except by timestamp.
 */
int malibu25_mcu_kr_log_reset(struct phy_device *phydev, u32 addr, u32 len)
{
	u8 param[6];

	if (len > 0xffff)
		return -EINVAL;

	param[0] = addr & 0xff;
	param[1] = (addr >> 8) & 0xff;
	param[2] = (addr >> 16) & 0xff;
	param[3] = (addr >> 24) & 0xff;
	param[4] = len & 0xff;
	param[5] = (len >> 8) & 0xff;

	return m25_mcu_command(phydev, M25_MCU_CMD_RESET_KR_LOG, param,
			       sizeof(param), NULL, NULL);
}

#endif
static int m25_mcu_kr_hcd_speed(u8 hcd)
{
	switch (hcd) {
	case M25_KR_HCD_25G_KR:
	case M25_KR_HCD_25G_KR_S:
		return SPEED_25000;
	case M25_KR_HCD_10G_KR:
		return SPEED_10000;
	case M25_KR_HCD_1G_KX:
		return SPEED_1000;
	default:
		return 0;
	}
}

/**
 * malibu25_mcu_kr_status() - read one side's negotiation and training state
 * @phydev: the channel
 * @line: line side rather than host side
 * @st: filled in on success
 *
 * Speed is taken from AN_STS1's highest-common-denominator field, which is
 * what the vendor's own tooling polls, and cross-checked against
 * BP_ETH_STS's per-mode bits -- BP_ETH_STS is also where the negotiated
 * FEC shows up.
 */
int malibu25_mcu_kr_status(struct phy_device *phydev, bool line,
			   struct malibu25_kr_status *st)
{
	int mmd = line ? M25_MMD_LINE_KR : M25_MMD_HOST_KR;
	int an0, an1, bp, pmd;

	an0 = phy_read_mmd(phydev, mmd, M25_KR_AN_STS0);
	if (an0 < 0)
		return an0;
	an1 = phy_read_mmd(phydev, mmd, M25_KR_AN_STS1);
	if (an1 < 0)
		return an1;
	bp = phy_read_mmd(phydev, mmd, M25_KR_BP_ETH_STS);
	if (bp < 0)
		return bp;
	pmd = phy_read_mmd(phydev, mmd, M25_KR_PMD_STS);
	if (pmd < 0)
		return pmd;

	memset(st, 0, sizeof(*st));

	st->an_complete = !!(an0 & M25_KR_AN_STS0_AN_COMPLETE);
	st->page_received = !!(an0 & M25_KR_AN_STS0_PG_RCVD);
	st->link_status = !!(an0 & M25_KR_AN_STS0_LINKSTAT);
	st->rem_fault = !!(an0 & M25_KR_AN_STS0_REM_FLT);
	st->par_det_fault = !!(an0 & M25_KR_AN_STS0_PARDETFLT);

	st->hcd = an1 & M25_KR_AN_STS1_HCD_MASK;
	st->kr_active = !!(an1 & M25_KR_AN_STS1_KR_ACTV);
	st->nonce_match = !!(an1 & M25_KR_AN_STS1_NONCE_MATCH);
	st->incompatible_link = !!(an1 & M25_KR_AN_STS1_INCP_LINK);
	st->speed = m25_mcu_kr_hcd_speed(st->hcd);

	st->rs_fec = !!(bp & M25_KR_BP_STS_NEG_RS_FEC);
	st->r_fec = !!(bp & M25_KR_BP_STS_NEG_R_FEC);

	st->train_failed = !!(pmd & M25_KR_PMD_STS_TR_FAIL);
	st->train_in_progress = !!(pmd & M25_KR_PMD_STS_STPROT);
	st->frame_lock = !!(pmd & M25_KR_PMD_STS_FRLOCK);
	st->rcvr_ready = !!(pmd & M25_KR_PMD_STS_RCVR_RDY);

	return 0;
}

/*
 * The firmware enables RS-FEC itself when a negotiation resolves to it, so the
 * rate adaptation FIFO pulse that follows a host-side enable never runs.
 * Measured against an external partner: the first negotiation after a power
 * cycle came up carrying one direction only in 2 of about 9 runs, and one
 * pulse cleared it at once.
 */
int malibu25_mcu_kr_wait(struct phy_device *phydev, enum malibu25_kr_side side,
			 unsigned int timeout_ms, struct malibu25_kr_status *st)
{
	bool want[2] = { side != MALIBU25_KR_HOST, side != MALIBU25_KR_LINE };
	bool done[2] = { false, false };
	struct malibu25_kr_status s;
	ulong start = get_timer(0);
	int i, ret;

	for (;;) {
		for (i = 0; i < 2; i++) {
			if (!want[i] || done[i])
				continue;
			ret = malibu25_mcu_kr_status(phydev, i == 0, &s);
			if (ret < 0)
				return ret;
			if (i == 0 || !want[0])
				*st = s;
			if (!s.an_complete)
				continue;
			done[i] = true;
			if (s.rs_fec) {
				ret = malibu25_rsfec_fifo_kick(phydev, i == 0);
				if (ret < 0)
					return ret;
			}
		}

		if ((!want[0] || done[0]) && (!want[1] || done[1]))
			return 0;
		if (get_timer(start) >= timeout_ms)
			return -ETIMEDOUT;
		mdelay(M25_MCU_POLL_MS);
	}
}

// SPDX-License-Identifier: GPL-2.0+
/*
 * SFP cage access through a Microchip LAN8044 (Malibu-25): status pins and
 * the module's I2C bus.
 *
 * Each channel has its own SFP pins on the package's GPIO block, eight per
 * channel starting at GPIO 8 * channel: rate select, MOD_ABS, SCL, SDA,
 * TX_DISABLE, TX_FAULT, RX_LOS and the link LED, in that order. SCL and SDA
 * also carry the channel's TWI, an I2C master that performs one fixed
 * transaction: a single data byte at an 8-bit offset, with the slave address
 * held in a register. That reaches the ID EEPROM, but not the 16-bit
 * registers of a copper module's PHY, which need two data bytes per
 * transaction. Those go through the same two pins driven as GPIOs instead.
 */

#include <errno.h>
#include <phy.h>
#include <time.h>
#include <linux/bitfield.h>
#include <linux/bitops.h>
#include <linux/delay.h>

#include "malibu25.h"

/*
 * GPIO_CTRL, in the package-global MMD. Each register is 32 bits, at base +
 * 2 * index on the wire with the low half first; these are the words holding
 * GPIO 0-31, which covers every channel's SFP pins.
 */
#define M25S_GPIO_CFG			0xf202	/* 1 = output enabled */
#define M25S_GPIO_OUT			0xf206
#define M25S_GPIO_STAT			0xf20a	/* input level */
#define M25S_GPIO_FUN_SEL		0xf216	/* 1 = GPIO, 0 = alternate function */
#define M25S_GPIO_OUT_PP		0xf21a	/* 1 = push-pull, 0 = open drain */

#define M25S_IO_PAD_CTRL(n)		(0x280 + (n))
#define M25S_IO_PAD_PUPD_EN		GENMASK(1, 0)
#define M25S_IO_PAD_PUPD_OVR		BIT(2)
#define M25S_IO_PAD_PUPD_UP		1

/* Each channel's pins, from GPIO M25S_PINS_PER_CHANNEL * channel */
#define M25S_PINS_PER_CHANNEL		8
#define M25S_PIN_MOD_ABS		1
#define M25S_PIN_SCL			2
#define M25S_PIN_SDA			3
#define M25S_PIN_TX_DIS			4
#define M25S_PIN_TX_FAULT		5
#define M25S_PIN_RX_LOS			6

/* SFP_TWS, in the line-side PMA MMD, one per channel */
#define M25S_TWI_CLIENT_ID		0xc000
#define M25S_TWI_PRESCALE		0xc001
#define M25S_TWI_READ_ADDR		0xc004	/* writing starts the read */
#define M25S_TWI_READ_STATUS_DATA	0xc005
#define M25S_TWI_READ_BUSY		BIT(15)
#define M25S_TWI_READ_DATA		GENMASK(7, 0)
/* SCL = 300 MHz / (5 * (PRESCALE + 1)): 100 kHz, the SFP MSA's rate */
#define M25S_TWI_PRESCALE_100K		0x0257
#define M25S_TWI_TIMEOUT_US		10000
/* How long a module may hold SCL low to stretch the clock */
#define M25S_BB_STRETCH_US		10000

#define M25S_LINE_SLICE_MISC_RESET	0x8105
#define M25S_TWI_HOST_RST		BIT(0)

/*
 * SFF-8472 ID EEPROM, base page: the bytes that say what a module is. Code
 * values for the connector and the extended compliance are SFF-8024's.
 */
#define M25S_EEPROM_CONNECTOR		2
#define M25S_CONNECTOR_COPPER_PIGTAIL	0x21
#define M25S_EEPROM_10G_COMPLIANCE	3
#define M25S_10GBASE_SR_LR_LRM_ER	GENMASK(7, 4)
#define M25S_EEPROM_ETH_COMPLIANCE	6
#define M25S_ETH_1000BASE_T		BIT(3)
#define M25S_EEPROM_CABLE_TECH		8
#define M25S_CABLE_PASSIVE		BIT(2)
#define M25S_CABLE_ACTIVE		BIT(3)
#define M25S_EEPROM_NOMINAL_RATE	12	/* 100 MBd, 0xff = above 25.4 GBd */
#define M25S_RATE_25G			250
#define M25S_RATE_10G			100
#define M25S_EEPROM_COPPER_LENGTH	18	/* metres, 0 = unspecified */
#define M25S_EEPROM_EXT_COMPLIANCE	36
#define M25S_EXT_25GBASE_SR		0x02
#define M25S_EXT_25GBASE_LR		0x03
#define M25S_EXT_25GBASE_ER		0x04
#define M25S_EXT_25GBASE_CR_S		0x0c
#define M25S_EXT_25GBASE_CR		0x0d

static int m25s_channel(struct phy_device *phydev)
{
	return phydev->addr & 3;
}

static int m25s_gpio(struct phy_device *phydev, int pin)
{
	return M25S_PINS_PER_CHANNEL * m25s_channel(phydev) + pin;
}

static int m25s_rd32(struct phy_device *phydev, u16 reg, u32 *val)
{
	int lo, hi;

	/* The low half first: reading it latches the high half */
	lo = phy_read_mmd(phydev, M25_MMD_GLOBAL, reg);
	if (lo < 0)
		return lo;
	hi = phy_read_mmd(phydev, M25_MMD_GLOBAL, reg + 1);
	if (hi < 0)
		return hi;

	*val = ((u32)hi << 16) | lo;
	return 0;
}

static int m25s_wr32(struct phy_device *phydev, u16 reg, u32 val)
{
	int ret;

	/* The high half first: writing the low half commits both */
	ret = phy_write_mmd(phydev, M25_MMD_GLOBAL, reg + 1, val >> 16);
	if (ret < 0)
		return ret;

	return phy_write_mmd(phydev, M25_MMD_GLOBAL, reg, val & 0xffff);
}

static int m25s_rmw32(struct phy_device *phydev, u16 reg, u32 mask, u32 set)
{
	u32 cur;
	int ret;

	ret = m25s_rd32(phydev, reg, &cur);
	if (ret < 0)
		return ret;

	return m25s_wr32(phydev, reg, (cur & ~mask) | set);
}

static int m25s_pad_pull(struct phy_device *phydev, int gpio, bool pull_up)
{
	int cur;

	cur = phy_read_mmd(phydev, M25_MMD_GLOBAL, M25S_IO_PAD_CTRL(gpio));
	if (cur < 0)
		return cur;

	cur &= ~(M25S_IO_PAD_PUPD_OVR | M25S_IO_PAD_PUPD_EN);
	if (pull_up)
		cur |= M25S_IO_PAD_PUPD_OVR |
		       FIELD_PREP(M25S_IO_PAD_PUPD_EN, M25S_IO_PAD_PUPD_UP);

	return phy_write_mmd(phydev, M25_MMD_GLOBAL, M25S_IO_PAD_CTRL(gpio),
			     cur);
}

int malibu25_sfp_status(struct phy_device *phydev,
			struct malibu25_sfp_status *st)
{
	int base = m25s_gpio(phydev, 0);
	u32 in;
	int ret;

	ret = m25s_rd32(phydev, M25S_GPIO_STAT, &in);
	if (ret < 0)
		return ret;

	st->present = !(in & BIT(base + M25S_PIN_MOD_ABS));
	st->tx_disable = !!(in & BIT(base + M25S_PIN_TX_DIS));
	st->tx_fault = !!(in & BIT(base + M25S_PIN_TX_FAULT));
	st->rx_los = !!(in & BIT(base + M25S_PIN_RX_LOS));

	return 0;
}

/*
 * Drive the module's TX_DISABLE: low to transmit, high to turn the transmitter
 * off. Push-pull, since the pin has to be driven high as well as low. Left
 * undriven the pin reads low on the EDSX's cards, so modules transmit anyway,
 * but the SFP MSA has an undriven TX_DISABLE disable the transmitter, and
 * relying on the card's wiring for that is not something to keep.
 */
int malibu25_sfp_tx_enable(struct phy_device *phydev, bool enable)
{
	u32 pin = BIT(m25s_gpio(phydev, M25S_PIN_TX_DIS));
	int ret;

	/* The output level first, so enabling the driver cannot glitch it */
	ret = m25s_rmw32(phydev, M25S_GPIO_OUT, pin, enable ? 0 : pin);
	if (!ret)
		ret = m25s_rmw32(phydev, M25S_GPIO_OUT_PP, pin, pin);
	if (!ret)
		ret = m25s_rmw32(phydev, M25S_GPIO_FUN_SEL, pin, pin);
	if (!ret)
		ret = m25s_rmw32(phydev, M25S_GPIO_CFG, pin, pin);

	return ret;
}

/*
 * Hand SCL and SDA to the TWI, as the reference does for its I2C pins: pad
 * pulls back under function control, output enabled and open drain, then
 * the TWI reset pulsed and its rate set.
 */
static int m25s_twi_enable(struct phy_device *phydev)
{
	int scl = m25s_gpio(phydev, M25S_PIN_SCL);
	int sda = m25s_gpio(phydev, M25S_PIN_SDA);
	u32 pins = BIT(scl) | BIT(sda);
	int ret;

	ret = m25s_pad_pull(phydev, scl, false);
	if (!ret)
		ret = m25s_pad_pull(phydev, sda, false);
	if (!ret)
		ret = m25s_rmw32(phydev, M25S_GPIO_CFG, pins, pins);
	if (!ret)
		ret = m25s_rmw32(phydev, M25S_GPIO_OUT, pins, 0);
	if (!ret)
		ret = m25s_rmw32(phydev, M25S_GPIO_FUN_SEL, pins, 0);
	if (!ret)
		ret = phy_write_mmd(phydev, M25_MMD_LINE_PMA,
				    M25S_LINE_SLICE_MISC_RESET,
				    M25S_TWI_HOST_RST);
	if (!ret)
		ret = phy_write_mmd(phydev, M25_MMD_LINE_PMA,
				    M25S_LINE_SLICE_MISC_RESET, 0);
	if (!ret)
		ret = m25s_rmw32(phydev, M25S_GPIO_OUT_PP, pins, 0);
	if (!ret)
		ret = phy_write_mmd(phydev, M25_MMD_LINE_PMA,
				    M25S_TWI_PRESCALE,
				    M25S_TWI_PRESCALE_100K);

	return ret < 0 ? ret : 0;
}

/*
 * Take SCL and SDA back from the TWI as plain GPIOs, released: pad
 * pull-ups on, output value 0 and output disabled, so that enabling a
 * pin's output pulls its line low. The output enables as left are
 * stored in *cfg.
 */
static int m25s_twi_disable(struct phy_device *phydev, u32 *cfg)
{
	int scl = m25s_gpio(phydev, M25S_PIN_SCL);
	int sda = m25s_gpio(phydev, M25S_PIN_SDA);
	u32 pins = BIT(scl) | BIT(sda);
	int ret;

	ret = m25s_pad_pull(phydev, scl, true);
	if (!ret)
		ret = m25s_pad_pull(phydev, sda, true);
	if (!ret)
		ret = m25s_rmw32(phydev, M25S_GPIO_OUT, pins, 0);
	if (!ret)
		ret = m25s_rd32(phydev, M25S_GPIO_CFG, cfg);
	if (ret < 0)
		return ret;

	*cfg &= ~pins;
	ret = m25s_wr32(phydev, M25S_GPIO_CFG, *cfg);
	if (ret < 0)
		return ret;

	/* SCL and SDA to plain GPIO mode, driven by bit-banging */
	return m25s_rmw32(phydev, M25S_GPIO_FUN_SEL, pins, pins);
}

/*
 * The TWI reports no acknowledge on a read, so a module that is not there
 * reads as 0xff; check presence first.
 */
int malibu25_sfp_read(struct phy_device *phydev, u8 dev, u8 off, u8 *buf,
		      int len)
{
	ulong start;
	int i, ret;

	if (len <= 0 || off + len > 256)
		return -EINVAL;

	ret = m25s_twi_enable(phydev);
	if (ret < 0)
		return ret;
	ret = phy_write_mmd(phydev, M25_MMD_LINE_PMA, M25S_TWI_CLIENT_ID, dev);
	if (ret < 0)
		return ret;

	for (i = 0; i < len; i++) {
		ret = phy_write_mmd(phydev, M25_MMD_LINE_PMA,
				    M25S_TWI_READ_ADDR, off + i);
		if (ret < 0)
			return ret;

		start = timer_get_us();
		do {
			udelay(100);
			ret = phy_read_mmd(phydev, M25_MMD_LINE_PMA,
					   M25S_TWI_READ_STATUS_DATA);
			if (ret < 0)
				return ret;
		} while ((ret & M25S_TWI_READ_BUSY) &&
			 timer_get_us() - start < M25S_TWI_TIMEOUT_US);

		if (ret & M25S_TWI_READ_BUSY)
			return -ETIMEDOUT;
		buf[i] = FIELD_GET(M25S_TWI_READ_DATA, ret);
	}

	return 0;
}

/*
 * The line media for a module, from its ID EEPROM, at the rate the line is to
 * run. At 1G a copper (1000BASE-T) module is told apart and anything else
 * equalised as SR. At 10G and 25G a direct-attach cable -- a copper pigtail
 * connector, the SFP+ cable technology bits, or 25GBASE-CR -- takes the DAC
 * presets, a 25G one of 1 m only when the EEPROM gives that length, as the
 * reference application chooses; optics take the SR preset of the rate, the
 * only optical one there is.
 *
 * Returns the media, -ENODEV for an empty cage, -EIO when the EEPROM does not
 * answer, -ENOENT for a module not recognised, or another negative error;
 * the caller then keeps the rate's default.
 */
int malibu25_sfp_media(struct phy_device *phydev, int speed)
{
	struct malibu25_sfp_status st;
	u8 id[M25S_EEPROM_EXT_COMPLIANCE + 1];
	bool is25g = speed == SPEED_25000;
	u8 ext;
	int ret;

	ret = malibu25_sfp_status(phydev, &st);
	if (ret < 0)
		return ret;
	if (!st.present)
		return -ENODEV;

	ret = malibu25_sfp_read(phydev, MALIBU25_SFP_EEPROM, 0, id, sizeof(id));
	if (ret < 0)
		return ret;
	/* An unanswered read returns all ones, which no module reports */
	if (id[M25S_EEPROM_CONNECTOR] == 0xff)
		return -EIO;

	if (speed == SPEED_1000)
		return id[M25S_EEPROM_ETH_COMPLIANCE] & M25S_ETH_1000BASE_T ?
		       MALIBU25_MEDIA_1000BASE_T : MALIBU25_MEDIA_SR;

	ext = id[M25S_EEPROM_EXT_COMPLIANCE];
	if (id[M25S_EEPROM_CONNECTOR] == M25S_CONNECTOR_COPPER_PIGTAIL ||
	    id[M25S_EEPROM_CABLE_TECH] & (M25S_CABLE_PASSIVE | M25S_CABLE_ACTIVE) ||
	    (is25g && (ext == M25S_EXT_25GBASE_CR_S ||
		       ext == M25S_EXT_25GBASE_CR))) {
		if (!is25g)
			return MALIBU25_MEDIA_DAC;
		return id[M25S_EEPROM_COPPER_LENGTH] == 1 ?
		       MALIBU25_MEDIA_25G_DAC1M : MALIBU25_MEDIA_25G_DAC2M;
	}

	if (is25g && (ext == M25S_EXT_25GBASE_SR || ext == M25S_EXT_25GBASE_LR ||
		      ext == M25S_EXT_25GBASE_ER))
		return MALIBU25_MEDIA_25G_SR;
	if (id[M25S_EEPROM_10G_COMPLIANCE] & M25S_10GBASE_SR_LR_LRM_ER)
		return is25g ? MALIBU25_MEDIA_25G_SR : MALIBU25_MEDIA_SR;

	return -ENOENT;
}

/*
 * The fastest Ethernet rate a module runs, from the nominal signalling rate in
 * its ID EEPROM, with the reference's thresholds: 25G from 25 GBd, 10G from
 * 10 GBd, and 1G below. 0xff, a rate above what the byte holds, counts as 25G,
 * as SFF-8472 reserves it for rates beyond 25.4 GBd.
 *
 * Returns SPEED_1000, SPEED_10000 or SPEED_25000, -ENODEV for an empty cage,
 * -EIO when the EEPROM does not answer, -ENOENT when the module gives no rate,
 * or another negative error.
 */
int malibu25_sfp_rate(struct phy_device *phydev)
{
	struct malibu25_sfp_status st;
	u8 id[M25S_EEPROM_NOMINAL_RATE + 1];
	u8 rate;
	int ret;

	ret = malibu25_sfp_status(phydev, &st);
	if (ret < 0)
		return ret;
	if (!st.present)
		return -ENODEV;

	ret = malibu25_sfp_read(phydev, MALIBU25_SFP_EEPROM, 0, id, sizeof(id));
	if (ret < 0)
		return ret;
	/* An unanswered read returns all ones, which no module reports */
	if (id[M25S_EEPROM_CONNECTOR] == 0xff)
		return -EIO;

	rate = id[M25S_EEPROM_NOMINAL_RATE];
	if (!rate)
		return -ENOENT;
	if (rate >= M25S_RATE_25G)
		return SPEED_25000;
	if (rate >= M25S_RATE_10G)
		return SPEED_10000;
	return SPEED_1000;
}

/*
 * I2C driven by hand on the same two pins, for transactions the TWI cannot
 * make. Open drain through the output enable: the output value stays 0, so
 * enabling the output pulls a line low and disabling it lets the pull-up
 * take it high. Every edge is an MDIO write, which is far slower than the
 * SFP bus allows, so no further delay is needed. A released SCL is read
 * back until it is high, since a module may stretch the clock.
 */
struct m25s_bitbang {
	struct phy_device *phydev;
	u32 scl, sda;
	u32 cfg;	/* output enables as last written */
};

static int m25s_bitbang_set(struct m25s_bitbang *bb, u32 line, bool low)
{
	ulong start;
	u32 in;
	int ret;

	if (low)
		bb->cfg |= line;
	else
		bb->cfg &= ~line;

	ret = m25s_wr32(bb->phydev, M25S_GPIO_CFG, bb->cfg);
	if (ret < 0 || low || line != bb->scl)
		return ret;

	start = timer_get_us();
	do {
		ret = m25s_rd32(bb->phydev, M25S_GPIO_STAT, &in);
		if (ret < 0)
			return ret;
		if (in & bb->scl)
			return 0;
	} while (timer_get_us() - start < M25S_BB_STRETCH_US);

	return -ETIMEDOUT;
}

static int m25s_bitbang_sda(struct m25s_bitbang *bb)
{
	u32 in;
	int ret;

	ret = m25s_rd32(bb->phydev, M25S_GPIO_STAT, &in);
	if (ret < 0)
		return ret;

	return !!(in & bb->sda);
}

static int m25s_bitbang_begin(struct m25s_bitbang *bb,
			      struct phy_device *phydev)
{
	bb->phydev = phydev;
	bb->scl = BIT(m25s_gpio(phydev, M25S_PIN_SCL));
	bb->sda = BIT(m25s_gpio(phydev, M25S_PIN_SDA));

	return m25s_twi_disable(phydev, &bb->cfg);
}

/* SCL may be high or low on entry; SDA falls while SCL is high */
static int m25s_bitbang_start(struct m25s_bitbang *bb)
{
	int ret;

	ret = m25s_bitbang_set(bb, bb->sda, false);
	if (!ret)
		ret = m25s_bitbang_set(bb, bb->scl, false);
	if (!ret)
		ret = m25s_bitbang_set(bb, bb->sda, true);
	if (!ret)
		ret = m25s_bitbang_set(bb, bb->scl, true);

	return ret;
}

static int m25s_bitbang_stop(struct m25s_bitbang *bb)
{
	int ret;

	ret = m25s_bitbang_set(bb, bb->sda, true);
	if (!ret)
		ret = m25s_bitbang_set(bb, bb->scl, false);
	if (!ret)
		ret = m25s_bitbang_set(bb, bb->sda, false);

	return ret;
}

/* SCL is low on entry and on return. Returns -EIO on a missing acknowledge. */
static int m25s_bitbang_write_byte(struct m25s_bitbang *bb, u8 byte)
{
	int i, ret, sda;

	for (i = 7; i >= 0; i--) {
		ret = m25s_bitbang_set(bb, bb->sda, !(byte & BIT(i)));
		if (!ret)
			ret = m25s_bitbang_set(bb, bb->scl, false);
		if (!ret)
			ret = m25s_bitbang_set(bb, bb->scl, true);
		if (ret < 0)
			return ret;
	}

	ret = m25s_bitbang_set(bb, bb->sda, false);
	if (!ret)
		ret = m25s_bitbang_set(bb, bb->scl, false);
	if (ret < 0)
		return ret;
	sda = m25s_bitbang_sda(bb);
	ret = m25s_bitbang_set(bb, bb->scl, true);
	if (ret < 0)
		return ret;
	if (sda < 0)
		return sda;

	return sda ? -EIO : 0;
}

static int m25s_bitbang_read_byte(struct m25s_bitbang *bb, bool ack, u8 *byte)
{
	int i, ret, sda;
	u8 v = 0;

	ret = m25s_bitbang_set(bb, bb->sda, false);
	if (ret < 0)
		return ret;

	for (i = 0; i < 8; i++) {
		ret = m25s_bitbang_set(bb, bb->scl, false);
		if (ret < 0)
			return ret;
		sda = m25s_bitbang_sda(bb);
		if (sda < 0)
			return sda;
		v = (v << 1) | sda;
		ret = m25s_bitbang_set(bb, bb->scl, true);
		if (ret < 0)
			return ret;
	}

	ret = m25s_bitbang_set(bb, bb->sda, ack);
	if (!ret)
		ret = m25s_bitbang_set(bb, bb->scl, false);
	if (!ret)
		ret = m25s_bitbang_set(bb, bb->scl, true);
	if (ret < 0)
		return ret;

	*byte = v;
	return 0;
}

static int m25s_bitbang_end(struct m25s_bitbang *bb, int ret)
{
	int ret2;

	ret2 = m25s_bitbang_stop(bb);
	if (!ret)
		ret = ret2;
	/* Leave the pins on the TWI, where they were */
	ret2 = m25s_twi_enable(bb->phydev);

	return ret ? ret : ret2;
}

/*
 * One sequential read of len bytes from offset off, on the bit-banged bus.
 * Bench use: shows how a module's I2C bridge lays its registers out.
 */
int malibu25_sfp_bitbang_read(struct phy_device *phydev, u8 dev, u8 off,
			      u8 *buf, int len)
{
	struct m25s_bitbang bb;
	int i, ret;

	if (len <= 0)
		return -EINVAL;

	ret = m25s_bitbang_begin(&bb, phydev);
	if (ret < 0)
		return ret;

	ret = m25s_bitbang_start(&bb);
	if (!ret)
		ret = m25s_bitbang_write_byte(&bb, dev << 1);
	if (!ret)
		ret = m25s_bitbang_write_byte(&bb, off);
	if (!ret)
		ret = m25s_bitbang_start(&bb);
	if (!ret)
		ret = m25s_bitbang_write_byte(&bb, (dev << 1) | 1);
	for (i = 0; !ret && i < len; i++)
		ret = m25s_bitbang_read_byte(&bb, i < len - 1, &buf[i]);

	return m25s_bitbang_end(&bb, ret);
}

int malibu25_sfp_read16(struct phy_device *phydev, u8 dev, u8 reg, u16 *val)
{
	struct m25s_bitbang bb;
	u8 hi, lo;
	int ret;

	ret = m25s_bitbang_begin(&bb, phydev);
	if (ret < 0)
		return ret;

	ret = m25s_bitbang_start(&bb);
	if (!ret)
		ret = m25s_bitbang_write_byte(&bb, dev << 1);
	if (!ret)
		ret = m25s_bitbang_write_byte(&bb, reg);
	if (!ret)
		ret = m25s_bitbang_start(&bb);
	if (!ret)
		ret = m25s_bitbang_write_byte(&bb, (dev << 1) | 1);
	if (!ret)
		ret = m25s_bitbang_read_byte(&bb, true, &hi);
	if (!ret)
		ret = m25s_bitbang_read_byte(&bb, false, &lo);
	if (!ret)
		*val = (hi << 8) | lo;

	return m25s_bitbang_end(&bb, ret);
}

int malibu25_sfp_write16(struct phy_device *phydev, u8 dev, u8 reg, u16 val)
{
	struct m25s_bitbang bb;
	int ret;

	ret = m25s_bitbang_begin(&bb, phydev);
	if (ret < 0)
		return ret;

	ret = m25s_bitbang_start(&bb);
	if (!ret)
		ret = m25s_bitbang_write_byte(&bb, dev << 1);
	if (!ret)
		ret = m25s_bitbang_write_byte(&bb, reg);
	if (!ret)
		ret = m25s_bitbang_write_byte(&bb, val >> 8);
	if (!ret)
		ret = m25s_bitbang_write_byte(&bb, val & 0xff);

	return m25s_bitbang_end(&bb, ret);
}

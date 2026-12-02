// SPDX-License-Identifier: GPL-2.0+
/*
 * I2C multiplexer using pinctrl states, ported from Linux's i2c-mux-pinctrl:
 * channel N is selected by the mux node's Nth pinctrl state, and the
 * optional state named "idle" deselects every channel.
 *
 * Copyright (c) 2026 Microchip Technology Inc.
 */

#include <dm.h>
#include <dm/device_compat.h>
#include <dm/devres.h>
#include <dm/pinctrl.h>
#include <i2c.h>
#include <linux/errno.h>

/**
 * struct i2c_mux_pinctrl_priv - private data for a pinctrl I2C mux
 *
 * @states: the state name selecting each channel, by channel number
 * @n_states: the number of channels
 * @idle: whether the mux has an "idle" state, to deselect them all
 */
struct i2c_mux_pinctrl_priv {
	const char **states;
	int n_states;
	bool idle;
};

static int i2c_mux_pinctrl_select(struct udevice *dev, struct udevice *bus,
				  uint channel)
{
	struct i2c_mux_pinctrl_priv *priv = dev_get_priv(dev);

	if (channel >= priv->n_states)
		return -EINVAL;

	return pinctrl_select_state(dev, priv->states[channel]);
}

static int i2c_mux_pinctrl_deselect(struct udevice *dev, struct udevice *bus,
				    uint channel)
{
	struct i2c_mux_pinctrl_priv *priv = dev_get_priv(dev);

	if (!priv->idle)
		return 0;

	return pinctrl_select_state(dev, "idle");
}

static int i2c_mux_pinctrl_probe(struct udevice *dev)
{
	struct i2c_mux_pinctrl_priv *priv = dev_get_priv(dev);
	int n, i, ret;

	n = dev_read_string_count(dev, "pinctrl-names");
	if (n <= 0) {
		dev_err(dev, "Missing pinctrl-names property\n");
		return -EINVAL;
	}

	priv->states = devm_kcalloc(dev, n, sizeof(*priv->states), GFP_KERNEL);
	if (!priv->states)
		return -ENOMEM;

	for (i = 0; i < n; i++) {
		ret = dev_read_string_index(dev, "pinctrl-names", i,
					    &priv->states[i]);
		if (ret)
			return ret;
	}

	/* As in Linux, an "idle" state must be the last one, after the channels */
	priv->n_states = n;
	if (!strcmp(priv->states[n - 1], "idle")) {
		priv->idle = true;
		priv->n_states = n - 1;
	}
	for (i = 0; i < priv->n_states; i++) {
		if (!strcmp(priv->states[i], "idle")) {
			dev_err(dev, "Only the last state can be \"idle\"\n");
			return -EINVAL;
		}
	}

	return i2c_mux_pinctrl_deselect(dev, NULL, 0);
}

static const struct i2c_mux_ops i2c_mux_pinctrl_ops = {
	.select = i2c_mux_pinctrl_select,
	.deselect = i2c_mux_pinctrl_deselect,
};

static const struct udevice_id i2c_mux_pinctrl_ids[] = {
	{ .compatible = "i2c-mux-pinctrl", },
	{}
};

U_BOOT_DRIVER(i2c_mux_pinctrl) = {
	.name = "i2c_mux_pinctrl",
	.id = UCLASS_I2C_MUX,
	.of_match = i2c_mux_pinctrl_ids,
	.ops = &i2c_mux_pinctrl_ops,
	.probe = i2c_mux_pinctrl_probe,
	.priv_auto = sizeof(struct i2c_mux_pinctrl_priv),
};

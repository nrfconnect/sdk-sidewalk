/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#include <zephyr/kernel.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/spi.h>

#include <sid_pal_serial_bus_ifc.h>
#include <sid_pal_serial_bus_spi_config.h>
#include <sid_gpio_utils.h>
#include <lr20xx_config.h>

#include <app_subGHz_config.h>

#define LORA_DT DT_CHOSEN(zephyr_lora_transceiver)

/* Pending board measurements, same placeholders as the lr11xx configuration. */
#define RADIO_MAX_TX_POWER_NA 20
#define RADIO_MAX_TX_POWER_EU 14
#define RADIO_ANT_GAIN(X) ((X) * 100)

#if defined(CONFIG_SIDEWALK_SUBGHZ_REGION_EU868)
#define RADIO_REGION RADIO_REGION_EU
#define RADIO_CENTER_FREQ_HZ 868000000U
#else
#define RADIO_REGION RADIO_REGION_NA
#define RADIO_CENTER_FREQ_HZ 915000000U
#endif

#define RADIO_LR20XX_SPI_BUFFER_SIZE 255
#define RADIO_RX_LNA_GAIN 0
#define SPI_FREQUENCY_DEFAULT (8UL * 1000 * 1000)
#define INVALID_DT_GPIO { 0 }

static uint8_t radio_lr20xx_buffer[RADIO_LR20XX_SPI_BUFFER_SIZE];

static const struct sid_pal_serial_bus_factory radio_spi_factory = {
	.create = sid_pal_serial_bus_nordic_spi_create,
	.config = NULL,
};

static int32_t radio_lr20xx_pa_cfg(int8_t tx_power, smtc_shield_lr20xx_pa_pwr_cfg_t *pa_cfg)
{
	const smtc_shield_lr20xx_pa_pwr_cfg_t *cfg =
		smtc_shield_lr20xx_get_pa_pwr_cfg(RADIO_CENTER_FREQ_HZ, tx_power);

	if (cfg == NULL) {
		return -1;
	}
	*pa_cfg = *cfg;
	return 0;
}

static const radio_lr20xx_regional_param_t radio_lr20xx_regional_param[] = {
#if defined(CONFIG_SIDEWALK_SUBGHZ_REGION_US915)
	{ .param_region = RADIO_REGION_NA,
	  .max_tx_power = { RADIO_MAX_TX_POWER_NA, RADIO_MAX_TX_POWER_NA, RADIO_MAX_TX_POWER_NA,
			    RADIO_MAX_TX_POWER_NA, RADIO_MAX_TX_POWER_NA, RADIO_MAX_TX_POWER_NA,
			    RADIO_MAX_TX_POWER_NA, RADIO_MAX_TX_POWER_NA, RADIO_MAX_TX_POWER_NA },
	  .cca_level_adjust = { 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	  .ant_dbi = RADIO_ANT_GAIN(2.15) },
#endif
#if defined(CONFIG_SIDEWALK_SUBGHZ_REGION_EU868)
	{ .param_region = RADIO_REGION_EU,
	  .max_tx_power = { RADIO_MAX_TX_POWER_EU, RADIO_MAX_TX_POWER_EU, RADIO_MAX_TX_POWER_EU,
			    RADIO_MAX_TX_POWER_EU, RADIO_MAX_TX_POWER_EU, RADIO_MAX_TX_POWER_EU,
			    RADIO_MAX_TX_POWER_EU, RADIO_MAX_TX_POWER_EU, RADIO_MAX_TX_POWER_EU },
	  .cca_level_adjust = { 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	  .ant_dbi = RADIO_ANT_GAIN(2.15) },
#endif
};

static radio_lr20xx_device_config_t radio_lr20xx_cfg = {
	.bus_factory = &radio_spi_factory,
	.pa_cfg_callback = radio_lr20xx_pa_cfg,
	.pa_ramp_time = LR20XX_RADIO_COMMON_RAMP_16_US,
	.rx_boost_mode = LR20XX_RADIO_COMMON_RX_PATH_BOOST_MODE_NONE,
	.fsk_rx_bw_for_150KHz = LR20XX_RADIO_FSK_COMMON_RX_BW_153_000_HZ,
	/* transceiver_dio_cfg is unused: DIO routing is taken from the shield getters. */
	.lfclk_cfg = LR20XX_SYSTEM_LFCLK_RC,
	.regulator_mode = LR20XX_SYSTEM_REG_MODE_DCDC,
	.tcxo = {
		.has_tcxo = DT_PROP_OR(LORA_DT, tcxo_wakeup_time, 0) > 0,
		.supply = LR20XX_SYSTEM_TCXO_CTRL_3_0V,
		.startup_time_in_tick = DT_PROP_OR(LORA_DT, tcxo_wakeup_time, 0) * 32,
	},
	.wakeup_delay_us = 0, /* driver default */
	.lna_gain = RADIO_RX_LNA_GAIN,
	.internal_buffer = {
		.p = radio_lr20xx_buffer,
		.size = sizeof(radio_lr20xx_buffer),
	},
	.state_timings = {
		.sleep_to_full_power_us = 643,
		.full_power_to_sleep_us = 0,
		.rx_to_tx_us = 0,
		.tx_to_rx_us = 0,
		.tcxo_delay_us = 0,
	},
	.regional_config = {
		.radio_region = RADIO_REGION,
		.reg_param_table_size = ARRAY_SIZE(radio_lr20xx_regional_param),
		.reg_param_table = radio_lr20xx_regional_param,
	},
};

const void *get_radio_cfg(void)
{
	radio_lr20xx_cfg.gpios.power = sid_gpio_utils_register_gpio(
		(struct gpio_dt_spec)GPIO_DT_SPEC_GET_OR(LORA_DT, reset_gpios, INVALID_DT_GPIO));
	radio_lr20xx_cfg.gpios.int1 = sid_gpio_utils_register_gpio(
		(struct gpio_dt_spec)GPIO_DT_SPEC_GET_OR(LORA_DT, event_gpios, INVALID_DT_GPIO));
	radio_lr20xx_cfg.gpios.radio_busy = sid_gpio_utils_register_gpio(
		(struct gpio_dt_spec)GPIO_DT_SPEC_GET_OR(LORA_DT, busy_gpios, INVALID_DT_GPIO));
	radio_lr20xx_cfg.gpios.led_tx = sid_gpio_utils_register_gpio((struct gpio_dt_spec)GPIO_DT_SPEC_GET_OR(
		DT_PATH(zephyr_user), led_tx_gpios, INVALID_DT_GPIO));
	radio_lr20xx_cfg.gpios.led_rx = sid_gpio_utils_register_gpio((struct gpio_dt_spec)GPIO_DT_SPEC_GET_OR(
		DT_PATH(zephyr_user), led_rx_gpios, INVALID_DT_GPIO));
	radio_lr20xx_cfg.gpios.rf_sw_ena = GPIO_UNUSED_PIN;
	radio_lr20xx_cfg.gpios.tx_bypass = GPIO_UNUSED_PIN;
	radio_lr20xx_cfg.bus_selector.client_selector = sid_gpio_utils_register_gpio(
		(struct gpio_dt_spec)SPI_CS_GPIOS_DT_SPEC_GET(LORA_DT));
	radio_lr20xx_cfg.bus_selector.speed_hz =
		DT_PROP_OR(LORA_DT, spi_max_frequency, SPI_FREQUENCY_DEFAULT);

	__ASSERT(radio_lr20xx_cfg.gpios.power < GPIO_UNUSED_PIN, "gpio_power invalid GPIO");
	__ASSERT(radio_lr20xx_cfg.gpios.int1 < GPIO_UNUSED_PIN, "gpio_int1 invalid GPIO");
	__ASSERT(radio_lr20xx_cfg.gpios.radio_busy < GPIO_UNUSED_PIN, "gpio_radio_busy invalid GPIO");
	__ASSERT(radio_lr20xx_cfg.bus_selector.client_selector < GPIO_UNUSED_PIN,
		 "client_selector invalid GPIO");

	return &radio_lr20xx_cfg;
}

struct sid_sub_ghz_links_config sub_ghz_link_config = {
	.enable_link_metrics = true,
	.metrics_msg_retries = 3,
	.sar_dcr = 100,
	.registration_config = {
		.enable = true,
		.periodicity_s = UINT32_MAX,
	},
	.link2_max_tx_power_in_dbm = RADIO_MAX_TX_POWER_NA,
	.link3_max_tx_power_in_dbm = RADIO_MAX_TX_POWER_NA,
};

struct sid_sub_ghz_links_config *app_get_sub_ghz_config(void)
{
	return &sub_ghz_link_config;
}

#include <limits.h>
#include <stdio.h>
#include <lr20xx_radio.h>
#include <lr20xx_system.h>
#include <lr20xx_regmem.h>
#include <lr20xx_radio_common.h>
#include <lr20xx_radio_fifo.h>
#ifdef ENABLE_PATCH
#include <lr20xx_patch.h>
#endif /* ENABLE_PATCH */
#include <lr20xx_workarounds.h>
#include <sid_pal_log_ifc.h>
#include <sid_pal_delay_ifc.h>	
//yyy #include <sid_pal_timer_ifc.h>
#include <sid_clock_ifc.h>
#include <sid_time_ops.h>

#ifdef __clang__
#define countof(array_) \
	(sizeof(array_)/sizeof(array_[0]))
#else
#define countof(array_) \
	(1 \
		? sizeof(array_)/sizeof((array_)[0]) \
		: sizeof(struct { int do_not_use_countof_for_pointers : ((void*)(array_) == (void*)&array_);}) \
		)
#endif

#define INFINITE_TIME						0xFFFFFFFF

#define  LR20XX_DEFAULT_LORA_IRQ_MASK													 \
	( 	LR20XX_SYSTEM_IRQ_ERROR | LR20XX_SYSTEM_IRQ_CMD_ERROR | LR20XX_SYSTEM_IRQ_RX_DONE | LR20XX_SYSTEM_IRQ_TX_DONE | LR20XX_SYSTEM_IRQ_TIMEOUT | \
	  LR20XX_SYSTEM_IRQ_LORA_HEADER_ERROR | LR20XX_SYSTEM_IRQ_LEN_ERROR | LR20XX_SYSTEM_IRQ_CRC_ERROR )

#define  LR20XX_DEFAULT_FSK_IRQ_MASK													  \
	( /*LR20XX_SYSTEM_IRQ_PREAMBLE_DETECTED |*/ LR20XX_SYSTEM_IRQ_ERROR | LR20XX_SYSTEM_IRQ_CMD_ERROR | LR20XX_SYSTEM_IRQ_RX_DONE | LR20XX_SYSTEM_IRQ_TX_DONE | LR20XX_SYSTEM_IRQ_TIMEOUT | \
	  LR20XX_SYSTEM_IRQ_LEN_ERROR | LR20XX_SYSTEM_IRQ_CRC_ERROR )

#define LR20XX_RX_PATH		LR20XX_RADIO_COMMON_RX_PATH_LF /* todo only for NA region 902-928 */

#define LR20XX_CAD_DEFAULT_TX_TIMEOUT		0 // disable Tx timeout for CAD

#define LR20XX_TUS_IN_SEC						   32768UL
#define US_IN_SEC								   (1000000UL)
#define LR20XX_TUS_TO_US(X)						 ((X) * US_IN_SEC / LR20XX_TUS_IN_SEC)

#define LR20XX_RX_CONTINUOUS_VAL			0xFFFFFF
#define LR20XX_RTC_FREQ_IN_HZ				32768UL
#define COMMON_DIVIDER					64UL

#define LR20XX_NOISE_SAMPLE_SIZE           32
#define LR20XX_MIN_CHANNEL_NOISE_DELAY_US  30
#define LR20XX_MIN_CHANNEL_FREE_DELAY_US   1
#define LR20XX_CCA_RX_ENTRY_SETTLE_US      100u

#define LR20XX_RX_START_OVERHEAD_US		140

typedef struct {
	uint32_t start;
	uint32_t stop;
} freq_band_t;

static halo_drv_semtech_ctx_t drv_ctx = {0};

static const freq_band_t bands[] = {
	{430000000, 440000000},
	{470000000, 510000000},
	{779000000, 787000000},
	{863000000, 879000000},
	{902000000, 928000000},
	{2400000000, 2480000000},
};

unsigned user_sleep_to_full_power_us;

static inline uint32_t us_to_rtc_ticks(uint32_t us)
{
	/* Zero and 0xFFFFFF are two magic values in Semtech FW */
	switch(us) {
	case LR20XX_RX_CONTINUOUS_VAL:
		return LR20XX_RX_CONTINUOUS_VAL;
	case 0:
		return 0;
	default:
		return (((us)*(LR20XX_RTC_FREQ_IN_HZ/COMMON_DIVIDER))/(US_IN_SEC/COMMON_DIVIDER));
	}
}

uint8_t sid_pal_radio_get_status(void)
{
	return drv_ctx.radio_state;
}

int32_t radio_subghz_set_radio_mode(bool rf_en, bool tx_en)
{
	int32_t err = RADIO_ERROR_NONE;

	do {
		if (rf_en == false && tx_en == true) {
			/* Invalid pin config */
			err = RADIO_ERROR_INVALID_PARAMS;
			break;
		}

		if (drv_ctx.config->gpios.rf_sw_ena != HALO_GPIO_NOT_CONNECTED) {
			if (sid_pal_gpio_write(drv_ctx.config->gpios.rf_sw_ena, rf_en) != SID_ERROR_NONE) {
				err = RADIO_ERROR_IO_ERROR;
				break;
			}
		}

		if (drv_ctx.config->gpios.tx_bypass != HALO_GPIO_NOT_CONNECTED) {
			if (sid_pal_gpio_write(drv_ctx.config->gpios.tx_bypass, tx_en) != SID_ERROR_NONE) {
				err = RADIO_ERROR_IO_ERROR;
				break;
			}
		}
	} while (0);

	return err;
}

static inline int32_t radio_clear_irq_status_all(const char *txt)
{
	lr20xx_system_irq_mask_t irq;
	uint8_t pinState;
	if (sid_pal_gpio_read(drv_ctx.config->gpios.int1, &pinState) == SID_ERROR_NONE) {
		if (!pinState)
			return RADIO_ERROR_NONE;	// no need to clear anything
	} else
		return RADIO_ERROR_HARDWARE_ERROR;

	if (lr20xx_system_get_and_clear_irq_status(&drv_ctx, &irq) != LR20XX_STATUS_OK) {
		return RADIO_ERROR_HARDWARE_ERROR;
	}
	SID_PAL_LOG_WARNING("%s: stale irqs %x", txt, irq);
	return RADIO_ERROR_NONE;
}

int32_t sid_pal_radio_sleep(uint32_t sleep_us)
{
	int32_t err;
	/*Nov13 -- if (drv_ctx.inhibit_sleep) {
		SID_PAL_LOG_INFO("sid_pal_radio_sleep inhibited %u", sleep_us);
		drv_ctx.deferred_sleep_us = sleep_us;
		return RADIO_ERROR_NONE;
	}*/

	if (drv_ctx.radio_state == SID_PAL_RADIO_RX) {
		/* doesnt it let RX finish? */
		SID_PAL_LOG_WARNING("sleep during RX");
	}

	/* is this used?
	if (sleep_start_notify_cb && sleep_us) {
		struct sid_timespec delta_time, wakeup_time;
		sid_clock_now(SID_CLOCK_SOURCE_UPTIME, &wakeup_time, NULL);
		sid_us_to_timespec(sleep_us, &delta_time);
		sid_time_add(&wakeup_time, &delta_time);
		sleep_start_notify_cb(&wakeup_time);
	}*/

	do {
		if (drv_ctx.radio_state == SID_PAL_RADIO_SLEEP) {
			SID_PAL_LOG_INFO("sid_pal_radio_sleep already");
			err = RADIO_ERROR_NONE;
			break;
		}

		if ((err = radio_clear_irq_status_all("_sleep")) != RADIO_ERROR_NONE) {
			break;
		}

		if ((err = radio_subghz_set_radio_mode(false, false)) != RADIO_ERROR_NONE) {
			break;
		}

		lr20xx_system_sleep_cfg_t cfg = {
			.is_clk_32k_enabled = true,
			.is_ram_retention_enabled = true
		};

		if (lr20xx_system_set_sleep_mode(&drv_ctx, &cfg, INFINITE_TIME) != LR20XX_STATUS_OK) {
			err = RADIO_ERROR_HARDWARE_ERROR;
			break;
		} else {
			drv_ctx.radio_state = SID_PAL_RADIO_SLEEP;
			if (sid_pal_gpio_write(drv_ctx.config->gpios.led_tx, 0) != SID_ERROR_NONE) {
				SID_PAL_LOG_ERROR("tx_led write fail");
			}
			if (sid_pal_gpio_write(drv_ctx.config->gpios.led_rx, 0) != SID_ERROR_NONE) {
				SID_PAL_LOG_ERROR("rx_led write fail");
			}
		}
	} while(0);

	return err;
}

int32_t sid_pal_radio_standby(void)
{
	struct sid_timespec now;
	int32_t err = RADIO_ERROR_NONE;
	sid_clock_now(SID_CLOCK_SOURCE_UPTIME, &now, NULL);

	do {
		if (drv_ctx.radio_state == SID_PAL_RADIO_STANDBY) {
			break;
		}

		if (drv_ctx.radio_state == SID_PAL_RADIO_SLEEP) {
			if (lr20xx_system_wakeup(&drv_ctx) != LR20XX_STATUS_OK) {
				SID_PAL_LOG_INFO("fail wakeup");
				err = RADIO_ERROR_HARDWARE_ERROR;
				break;
			}
			drv_ctx.radio_state = SID_PAL_RADIO_UNKNOWN;
		}
		if (drv_ctx.last.stat.bits.chip_mode == LR20XX_SYSTEM_CHIP_MODE_STBY_RC ||
			drv_ctx.last.stat.bits.chip_mode == LR20XX_SYSTEM_CHIP_MODE_STBY_XOSC)
		{
			/* radio likely went to standby previously by itself */
			drv_ctx.radio_state = SID_PAL_RADIO_STANDBY;
			err = RADIO_ERROR_NONE;
			break;
		}

		if ((err = radio_clear_irq_status_all("_standby")) != RADIO_ERROR_NONE) {
			SID_PAL_LOG_INFO("fail radio_clear_irq_status_all");
			break;
		}

		if ((err = radio_subghz_set_radio_mode(false, false)) != RADIO_ERROR_NONE) {
			SID_PAL_LOG_INFO("fail radio_subghz_set_radio_mode");
			break;
		}

		lr20xx_system_standby_mode_t standby_cfg = LR20XX_SYSTEM_STANDBY_MODE_RC; // vs LR20XX_SYSTEM_STANDBY_MODE_XOSC

		if (drv_ctx.config->tcxo.has_tcxo) {
			standby_cfg = LR20XX_SYSTEM_STANDBY_MODE_XOSC;
		}

		if (lr20xx_system_set_standby_mode(&drv_ctx, standby_cfg) != LR20XX_STATUS_OK) {
			err = RADIO_ERROR_HARDWARE_ERROR;
			break;
		} else {
			drv_ctx.radio_state = SID_PAL_RADIO_STANDBY;
			if (sid_pal_gpio_write(drv_ctx.config->gpios.led_tx, 0) != SID_ERROR_NONE) {
				SID_PAL_LOG_ERROR("tx_led write fail");
			}
			if (sid_pal_gpio_write(drv_ctx.config->gpios.led_rx, 0) != SID_ERROR_NONE) {
				SID_PAL_LOG_ERROR("rx_led write fail");
			}
		}

	} while(0);

	return err;
}

int32_t sid_pal_radio_is_cad_exit_mode(sid_pal_radio_cad_param_exit_mode_t exit_mode)
{
	int32_t err = RADIO_ERROR_NONE;

	if (!((exit_mode == SID_PAL_RADIO_CAD_EXIT_MODE_CS_ONLY) ||
		(exit_mode == SID_PAL_RADIO_CAD_EXIT_MODE_CS_RX) ||
		(exit_mode == SID_PAL_RADIO_CAD_EXIT_MODE_CS_LBT) ||
		(exit_mode == SID_PAL_RADIO_CAD_EXIT_MODE_ED_ONLY) ||
		(exit_mode == SID_PAL_RADIO_CAD_EXIT_MODE_ED_RX) ||
		(exit_mode == SID_PAL_RADIO_CAD_EXIT_MODE_ED_LBT))) {
		err = RADIO_ERROR_INVALID_PARAMS;
	}

	return err;
}

int32_t sid_pal_radio_start_carrier_sense(const sid_pal_radio_fsk_cad_params_t *cad_params,
										  sid_pal_radio_cad_param_exit_mode_t exit_mode)
{
	int32_t err;

	do {
		unsigned cs_dur_us = cad_params->fsk_cs_duration_us;
		if (drv_ctx.modem != SID_PAL_RADIO_MODEM_MODE_FSK) {
			err = RADIO_ERROR_INVALID_PARAMS;
			break;
		}

		if ((err = sid_pal_radio_is_cad_exit_mode(exit_mode)) != RADIO_ERROR_NONE) {
			break;
		}

		if ((err = radio_subghz_set_radio_mode(true, false)) != RADIO_ERROR_NONE) {
			break;
		}

		if (lr20xx_radio_common_set_rx_with_timeout_in_rtc_step(&drv_ctx, us_to_rtc_ticks(cs_dur_us)) != LR20XX_STATUS_OK) {
			err = RADIO_ERROR_HARDWARE_ERROR;
			break;
		}
		drv_ctx.radio_state = SID_PAL_RADIO_RX;
		drv_ctx.cad_exit_mode = exit_mode;
	} while(0);

	return err;
}

sid_pal_radio_modem_mode_t sid_pal_radio_get_modem_mode(void)
{
	return (drv_ctx.modem == SID_PAL_RADIO_MODEM_MODE_FSK) ? SID_PAL_RADIO_MODEM_MODE_FSK
												: SID_PAL_RADIO_MODEM_MODE_LORA;
}

int32_t sid_pal_radio_set_modem_mode(sid_pal_radio_modem_mode_t mode)
{
	int32_t err = RADIO_ERROR_NONE;
	lr20xx_radio_common_pkt_type_t packet_type;

	do {
		if (mode == drv_ctx.modem) {
			err = RADIO_ERROR_NONE; // radio already in this mode
			break;
		}

		if (mode == SID_PAL_RADIO_MODEM_MODE_LORA) {
			packet_type = LR20XX_RADIO_COMMON_PKT_TYPE_LORA;
		} else if (mode == SID_PAL_RADIO_MODEM_MODE_FSK) {
			packet_type = LR20XX_RADIO_COMMON_PKT_TYPE_FSK;
		} else {
			err = RADIO_ERROR_NOT_SUPPORTED;
			break;
		}

		if (lr20xx_radio_common_set_pkt_type(&drv_ctx, packet_type) != LR20XX_STATUS_OK) {
			SID_PAL_LOG_ERROR("fail lr20xx_radio_common_set_pkt_type %x", packet_type);
			err = RADIO_ERROR_HARDWARE_ERROR;
			break;
		}

		if (mode == SID_PAL_RADIO_MODEM_MODE_LORA) {
			drv_ctx.modem = SID_PAL_RADIO_MODEM_MODE_LORA;
			drv_ctx.irq_mask = LR20XX_DEFAULT_LORA_IRQ_MASK;
		} else if (mode == SID_PAL_RADIO_MODEM_MODE_FSK) {
			drv_ctx.modem = SID_PAL_RADIO_MODEM_MODE_FSK;
			drv_ctx.irq_mask = LR20XX_DEFAULT_FSK_IRQ_MASK;
			if (drv_ctx.irq_mask & LR20XX_SYSTEM_IRQ_RX_TIMESTAMP) {
				SID_PAL_LOG_ERROR("RX_TIMESTAMP enabled");
				err = RADIO_ERROR_HARDWARE_ERROR;
				break;
			}
		}

		if (lr20xx_radio_common_set_rx_timeout_stop_event(&drv_ctx, true) != LR20XX_STATUS_OK) {
			SID_PAL_LOG_ERROR("set_stop fail");
			err = RADIO_ERROR_HARDWARE_ERROR;
			break;
		}

		if (drv_ctx.irq_dio == 0) {
			SID_PAL_LOG_ERROR("irq_dio not assigned to dio-pin");
			err = RADIO_ERROR_NOT_SUPPORTED;
			break;
		}
		
		/* enable interrupts acording to selected packet type */
		if (lr20xx_system_set_dio_irq_cfg(&drv_ctx, drv_ctx.irq_dio, drv_ctx.irq_mask) != LR20XX_STATUS_OK) {
			SID_PAL_LOG_ERROR("fail lr20xx_system_set_dio_irq_cfg");
			err = RADIO_ERROR_HARDWARE_ERROR;
			break;
		}

	} while (0);

	return err;
}


static const freq_band_t* lr20xx_get_freq_band(uint32_t freq)
{
	for (size_t i = 0; i < countof(bands); i++) {
		if (freq >= bands[i].start && freq <= bands[i].stop) {
			return &bands[i];
		}
	}
	return NULL;
}

int32_t sid_pal_radio_set_frequency(uint32_t freq)
{
	int32_t err = RADIO_ERROR_NONE;

	do {
		if (drv_ctx.radio_state != SID_PAL_RADIO_STANDBY) {
			err = RADIO_ERROR_INVALID_STATE;
			break;
		}

		const freq_band_t* const freq_band	= lr20xx_get_freq_band(freq);

		if (freq_band == NULL) {
			err = RADIO_ERROR_INVALID_PARAMS;
			break;
		}

		if ((drv_ctx.calibrated_radio_freq_hz - (int)freq) > 20000000 || ((int)freq - drv_ctx.calibrated_radio_freq_hz) > 20000000) {
			if (((int)freq - drv_ctx.calibrated_radio_freq_hz) > 20000000) {
				SID_PAL_LOG_WARNING("freq - cald > 20MHz: %u - %u", freq, drv_ctx.calibrated_radio_freq_hz);
			} else if ((drv_ctx.calibrated_radio_freq_hz - (int)freq) > 20000000) {
				SID_PAL_LOG_WARNING("cald - freq > 20MHz: %u - %u", drv_ctx.calibrated_radio_freq_hz, freq);
			}
			lr20xx_radio_common_rx_path_t rx_path = LR20XX_RX_PATH;
			lr20xx_radio_common_front_end_calibration_value_t calibration = {
				.frequency_in_hertz = freq,
				.rx_path = rx_path
			};
			if (lr20xx_radio_common_calibrate_front_end_helper( &drv_ctx, &calibration, 1 ) != LR20XX_STATUS_OK) {
				SID_PAL_LOG_ERROR("calib fail");
				err = RADIO_ERROR_HARDWARE_ERROR;
				break;
			} else {
				SID_PAL_LOG_INFO("%u: calib OK (%d, %d) (%u %u)", freq,
						drv_ctx.calibrated_radio_freq_hz - freq,
						freq - drv_ctx.calibrated_radio_freq_hz,
						drv_ctx.calibrated_radio_freq_hz,
					   	freq
				);
				drv_ctx.calibrated_radio_freq_hz = freq;
			}
		} // ..if recalibrate

		if (lr20xx_radio_common_set_rf_freq(&drv_ctx, freq) != LR20XX_STATUS_OK) {
			err = RADIO_ERROR_HARDWARE_ERROR;
			break;
		}
		if (drv_ctx.last.stat.bits.command_status == LR20XX_SYSTEM_CMD_STATUS_FAIL) {
			SID_PAL_LOG_ERROR("fail on set_rf_freq"); // the previous command failed
		}
		drv_ctx.radio_freq_hz = freq;

	} while(0);

	return err;
}

int32_t sid_pal_radio_get_max_tx_power(sid_pal_radio_data_rate_t data_rate, int8_t *tx_power)
{
	if (data_rate <= SID_PAL_RADIO_DATA_RATE_INVALID || data_rate > SID_PAL_RADIO_DATA_RATE_MAX_NUM) {
		return RADIO_ERROR_INVALID_PARAMS;
	}

	*tx_power = drv_ctx.regional_radio_param.max_tx_power[data_rate - 1];

	return RADIO_ERROR_NONE;
}

int32_t sid_pal_radio_set_rx_duty_cycle(uint32_t rx_time, uint32_t sleep_time)
{
	SID_PAL_LOG_ERROR("TODO sid_pal_radio_set_rx_duty_cycle");
	return RADIO_ERROR_HARDWARE_ERROR;
}

int16_t sid_pal_radio_rssi(void)
{
	uint8_t half_dbm_count;
	int16_t rssi_in_dbm;
	if (lr20xx_radio_common_get_rssi_inst(&drv_ctx, &rssi_in_dbm, &half_dbm_count ) != LR20XX_STATUS_OK) {
		SID_PAL_LOG_ERROR("fail lr20xx_radio_common_get_rssi_inst");
		return INT16_MAX;
	} else {
		return rssi_in_dbm - ( half_dbm_count * 0.5 ); //  subtract drv_ctx.config->lna_gain
	}
}

/* Nordic: Sidewalk 2.0 multi-sub-band CCA. Semtech's drop only has the single-frequency
 * signature; this follows the sweep logic used by the lr11xx PAL. */
int32_t sid_pal_radio_is_channel_free(const struct sid_phy_multi_channel_data *scan_data, bool *is_channel_free)
{
	int32_t err, irq_err;
	struct sid_timespec t_start, t_cur, t_threshold;
	bool busy = false;

	if (is_channel_free == NULL || scan_data == NULL || scan_data->freq == NULL || scan_data->scan_num == 0u) {
		return RADIO_ERROR_INVALID_PARAMS;
	}
	*is_channel_free = false;

	const int16_t threshold = scan_data->threshold;
	uint32_t delay_us = scan_data->delay_us; /* per-sub-band sense time */
	if (delay_us < LR20XX_MIN_CHANNEL_FREE_DELAY_US) {
		delay_us = LR20XX_MIN_CHANNEL_FREE_DELAY_US;
	}
	sid_us_to_timespec(delay_us, &t_threshold);

	/* Enter RX once, on the first sub-band; the rest only retune the PLL. */
	if ((err = sid_pal_radio_set_frequency(scan_data->freq[0])) != RADIO_ERROR_NONE) {
		return err;
	}

	drv_ctx.fsk_prepared.dont_care = true;
	if ((err = sid_pal_radio_start_continuous_rx()) != RADIO_ERROR_NONE) {
		goto stby;
	}
	sid_pal_delay_us(LR20XX_CCA_RX_ENTRY_SETTLE_US);
	(void)sid_pal_radio_rssi(); /* discard the first sample after RX entry */

	for (uint8_t s = 0; s < scan_data->scan_num && !busy; s++) {
		if (s > 0u) {
			if (lr20xx_radio_common_set_rf_freq(&drv_ctx, scan_data->freq[s]) != LR20XX_STATUS_OK) {
				err = RADIO_ERROR_HARDWARE_ERROR;
				goto stby;
			}
			drv_ctx.radio_freq_hz = scan_data->freq[s];
			sid_pal_delay_us(LR20XX_MIN_CHANNEL_FREE_DELAY_US);
		}

		if (sid_clock_now(SID_CLOCK_SOURCE_UPTIME, &t_start, NULL) != SID_ERROR_NONE) {
			err = RADIO_ERROR_GENERIC;
			goto stby;
		}

		do {
			sid_pal_delay_us(LR20XX_MIN_CHANNEL_FREE_DELAY_US);
			if (sid_pal_radio_rssi() > threshold) {
				busy = true;
				break;
			}
			if (sid_clock_now(SID_CLOCK_SOURCE_UPTIME, &t_cur, NULL) != SID_ERROR_NONE) {
				err = RADIO_ERROR_GENERIC;
				goto stby;
			}
			sid_time_sub(&t_cur, &t_start);
			/* min time between measurements is about 300 us */
		} while (sid_time_gt(&t_threshold, &t_cur));
	}

	*is_channel_free = !busy;

stby:
	if ((irq_err = sid_pal_radio_standby()) != RADIO_ERROR_NONE) {
		err = irq_err;
	}
	drv_ctx.fsk_prepared.dont_care = false;
	return err;
}

int32_t sid_pal_radio_random(uint32_t *random)
{
	SID_PAL_LOG_ERROR("TODO sid_pal_radio_random");
	return RADIO_ERROR_HARDWARE_ERROR;
}

int16_t sid_pal_radio_get_ant_dbi(void)
{
	return drv_ctx.regional_radio_param.ant_dbi;
}

int32_t sid_pal_radio_get_cca_level_adjust(sid_pal_radio_data_rate_t data_rate, int8_t *adj_level)
{
	if (data_rate <= SID_PAL_RADIO_DATA_RATE_INVALID || data_rate > SID_PAL_RADIO_DATA_RATE_MAX_NUM) {
		return RADIO_ERROR_INVALID_PARAMS;
	}

	*adj_level = drv_ctx.regional_radio_param.cca_level_adjust[data_rate - 1];
	return RADIO_ERROR_NONE;
}

int32_t get_radio_lr20xx_pa_config(lr20xx_radio_common_pa_cfg_t *cfg)
{
    if (!cfg) {
        return RADIO_ERROR_INVALID_PARAMS;
    }

    *cfg = drv_ctx.pa_cfg.pa_config;
    return RADIO_ERROR_NONE;
}

int32_t sid_pal_radio_set_tx_power(int8_t power)
{
	if (drv_ctx.radio_state != SID_PAL_RADIO_STANDBY) {
		return RADIO_ERROR_INVALID_STATE;
	}
	if (drv_ctx.config->pa_cfg_callback(power, &drv_ctx.pa_cfg) < 0) {
		SID_PAL_LOG_ERROR("fail pa_cfg_callback");
		return RADIO_ERROR_INVALID_PARAMS;
	}
	if (lr20xx_radio_common_set_pa_cfg(&drv_ctx, &drv_ctx.pa_cfg.pa_config) != LR20XX_STATUS_OK) {
		SID_PAL_LOG_ERROR("fail lr20xx_radio_common_set_pa_cfg");
		return RADIO_ERROR_HARDWARE_ERROR;
	}
	if (lr20xx_radio_common_set_tx_params(&drv_ctx, drv_ctx.pa_cfg.power, drv_ctx.config->pa_ramp_time) != LR20XX_STATUS_OK) {
		SID_PAL_LOG_ERROR("fail lr20xx_radio_common_set_tx_params");
		return RADIO_ERROR_HARDWARE_ERROR;
	}

	return RADIO_ERROR_NONE;
}

int32_t sid_pal_radio_set_tx_payload(const uint8_t *buffer, uint8_t size)
{
	if (buffer == NULL || size == 0) {
		return RADIO_ERROR_INVALID_PARAMS;
	}

	if (lr20xx_radio_fifo_write_tx( &drv_ctx, buffer, size ) != LR20XX_STATUS_OK) {
		SID_PAL_LOG_ERROR("fail lr20xx_radio_fifo_write_tx");
		return RADIO_ERROR_IO_ERROR;
	}
	return RADIO_ERROR_NONE;
}

int32_t sid_pal_radio_start_tx(uint32_t timeout)
{
	int32_t err;

	do {
		if (drv_ctx.modem == SID_PAL_RADIO_MODEM_MODE_FSK) {
			if (drv_ctx.fsk_prepared._for != FSK_PREPARED_FOR_TX || !drv_ctx.fsk_prepared.applied) {
				SID_PAL_LOG_ERROR("FSK TX without preparation");
				err = RADIO_ERROR_INVALID_PARAMS;
				break;
			}
		}
		if ((err = radio_subghz_set_radio_mode(true, true)) != RADIO_ERROR_NONE) {
			break;
		}
		if (lr20xx_radio_common_set_tx_with_timeout_in_rtc_step(&drv_ctx, us_to_rtc_ticks(timeout)) != LR20XX_STATUS_OK) {
			SID_PAL_LOG_ERROR("fail set_tx");
			err = RADIO_ERROR_HARDWARE_ERROR;
			break;
		}
		sid_pal_gpio_write(drv_ctx.config->gpios.led_tx, 1);
		drv_ctx.radio_state = SID_PAL_RADIO_TX;
	} while (0);

	return err;
}

int32_t sid_pal_radio_start_continuous_rx(void)
{
	int32_t err;
	do {
		if (!drv_ctx.fsk_prepared.dont_care && drv_ctx.modem == SID_PAL_RADIO_MODEM_MODE_FSK) {
			if (drv_ctx.fsk_prepared._for != FSK_PREPARED_FOR_RX || !drv_ctx.fsk_prepared.applied) {
				SID_PAL_LOG_ERROR("FSK contRX without preparation, for_rx=%d, applied=%d", drv_ctx.fsk_prepared._for == FSK_PREPARED_FOR_RX, drv_ctx.fsk_prepared.applied);
				err = RADIO_ERROR_INVALID_PARAMS;
				break;
			}
		}
		if ((err = radio_subghz_set_radio_mode(true, false)) != RADIO_ERROR_NONE) {
			break;
		}
		if (lr20xx_radio_common_set_rx_with_timeout_in_rtc_step(&drv_ctx, LR20XX_RX_CONTINUOUS_VAL) != LR20XX_STATUS_OK) {
			err = RADIO_ERROR_HARDWARE_ERROR;
			break;
		} else {
			sid_pal_gpio_write(drv_ctx.config->gpios.led_rx, 1);
			drv_ctx.radio_state = SID_PAL_RADIO_RX;
			err = RADIO_ERROR_NONE;
		}
	} while (0);

	return err;
}

int32_t sid_pal_radio_start_rx(uint32_t timeout)
{
	int32_t err;
	do {
		if ((err = radio_subghz_set_radio_mode(true, false)) != RADIO_ERROR_NONE) {
			break;
		}
		if (lr20xx_radio_common_set_rx_with_timeout_in_rtc_step(&drv_ctx, us_to_rtc_ticks(timeout)) != LR20XX_STATUS_OK) {
			err = RADIO_ERROR_HARDWARE_ERROR;
			break;
		} else {
			sid_pal_gpio_write(drv_ctx.config->gpios.led_rx, 1);
			drv_ctx.radio_state = SID_PAL_RADIO_RX;
			err = RADIO_ERROR_NONE;
		}
	} while (0);

	return err;
}

int32_t sid_pal_radio_set_tx_continuous_wave(uint32_t freq, int8_t power)
{
	SID_HAL_LOG_WARNING("TODO sid_pal_radio_set_tx_continuous_wave");
	return RADIO_ERROR_HARDWARE_ERROR;
}

int32_t sid_pal_radio_get_radio_state_transition_delays(sid_pal_radio_state_transition_timings_t *state_delay)
{
	*state_delay = drv_ctx.config->state_timings;
	if (user_sleep_to_full_power_us != 0) {
		state_delay->sleep_to_full_power_us = user_sleep_to_full_power_us;
	}
	if (drv_ctx.config->tcxo.has_tcxo) {
		state_delay->tcxo_delay_us = LR20XX_TUS_TO_US(drv_ctx.config->tcxo.startup_time_in_tick);
	}
	return RADIO_ERROR_NONE;

}

int32_t sid_pal_radio_deinit(void)
{
	return RADIO_ERROR_NONE;
}

static void _log_errors(lr20xx_system_errors_t errors)
{
	if (errors & LR20XX_SYSTEM_ERRORS_HF_XOSC_START_MASK)
		SID_PAL_LOG_ERROR("HF_XOSC_START");  //!< HF XOSC did not start correctly
	if (errors & LR20XX_SYSTEM_ERRORS_PLL_LOCK_MASK)
		SID_PAL_LOG_ERROR("PLL_LOCK");
	if (errors & LR20XX_SYSTEM_ERRORS_LF_RC_CALIB_MASK)
		SID_PAL_LOG_ERROR("LF_RC_CALIB");
	if (errors & LR20XX_SYSTEM_ERRORS_HF_RC_CALIB_MASK)
		SID_PAL_LOG_ERROR("HF_RC_CALIB");
	if (errors & LR20XX_SYSTEM_ERRORS_PLL_CALIB_MASK)
		SID_PAL_LOG_ERROR("PLL_CALIB");
	if (errors & LR20XX_SYSTEM_ERRORS_AAF_CALIB_MASK)
		SID_PAL_LOG_ERROR("AAF_CALIB");
	if (errors & LR20XX_SYSTEM_ERRORS_IMG_CALIB_MASK)
		SID_PAL_LOG_ERROR("IMG_CALIB");
	if (errors & LR20XX_SYSTEM_ERRORS_CHIP_BUSY_MASK)
		SID_PAL_LOG_ERROR("CHIP_BUSY");//!< DIO Tx or Rx trigger cannot be executed because chip was changing mode
	if (errors & LR20XX_SYSTEM_ERRORS_RXFREQ_NO_FRONT_END_CALIB_MASK)
		SID_PAL_LOG_ERROR("RXFREQ_NO_FRONT_END_CALIB diff_hz %d", drv_ctx.calibrated_radio_freq_hz - drv_ctx.radio_freq_hz);//!< Front end calibration not available (image rejection, Poly-Phase filter, ADC offset) for the configured RF frequency
	if (errors & LR20XX_SYSTEM_ERRORS_MEAS_UNIT_ADC_CALIB_MASK)
		SID_PAL_LOG_ERROR("MEAS_UNIT_ADC_CALIB");//!< Error during calibration of the measure unit ADC
	if (errors & LR20XX_SYSTEM_ERRORS_PA_OFFSET_CALIB_MASK )
		SID_PAL_LOG_ERROR("PA_OFFSET_CALIB");//!< Error during calibration of the Power Amplifier offset
	if (errors & LR20XX_SYSTEM_ERRORS_PPF_CALIB_MASK )
		SID_PAL_LOG_ERROR("PPF_CALIB");  //!< Error during calibration of the Poly-Phase Filter (PPF)
	if (errors & LR20XX_SYSTEM_ERRORS_SRC_CALIB_MASK)
		SID_PAL_LOG_ERROR("SRC_CALIB");  //!< Error during calibration of the Self Reception Cancellation (SRC)ncy
	if (errors & 0x4000)
		SID_PAL_LOG_ERROR("ERRORS_0x4000");
	if (errors & 0x8000)
		SID_PAL_LOG_ERROR("ERRORS_0x8000");
}

#ifdef IRQ_DIAG
char serviced_irqs[256];
#endif /* IRQ_DIAG */

int32_t sid_pal_radio_irq_process(void)
{
	char my_str[24];
	lr20xx_system_irq_mask_t irq;
	int32_t err = RADIO_ERROR_NONE;
	sid_pal_radio_events_t radio_event = SID_PAL_RADIO_EVENT_UNKNOWN;

	do {
		uint16_t saved_cmd = drv_ctx.last.command;
#ifdef IRQ_DIAG
		bool timeout_by_itself = false;
#endif /* IRQ_DIAG */
		uint8_t pinState;
		if (sid_pal_gpio_read(drv_ctx.config->gpios.int1, &pinState) == SID_ERROR_NONE) {
			if (pinState == 0) { // how did we get here if the pin is low?
				SID_HAL_LOG_WARNING("irq_process: int1 pin unasserted");
			}
		}
		if (lr20xx_system_get_and_clear_irq_status(&drv_ctx, &irq) != LR20XX_STATUS_OK) {
			SID_PAL_LOG_ERROR("fail get_and_clear_irq_status");
#ifdef IRQ_DIAG
			serviced_irqs[0] = 0;
#endif /* IRQ_DIAG */
			err = RADIO_ERROR_HARDWARE_ERROR;
			break;
		}
#ifdef IRQ_DIAG
		else {
			if (irq == LR20XX_SYSTEM_IRQ_TIMEOUT) {
				timeout_by_itself = true;
				serviced_irqs[0] = 0;	// timeout by itself will flood logs
			} else
				sprintf(serviced_irqs, "%lx ", irq);
		}
#endif /* IRQ_DIAG */

		if (drv_ctx.last.stat.bits.chip_mode == LR20XX_SYSTEM_CHIP_MODE_STBY_RC ||
			drv_ctx.last.stat.bits.chip_mode == LR20XX_SYSTEM_CHIP_MODE_STBY_XOSC)
		{	/* radio went to standby in its own volition */
			drv_ctx.radio_state = SID_PAL_RADIO_STANDBY;
		}

		if (irq & LR20XX_SYSTEM_IRQ_ERROR) {
			lr20xx_system_errors_t errs;
#ifdef IRQ_DIAG
			strcat(serviced_irqs, "ERROR ");
#endif /* IRQ_DIAG */
			if (lr20xx_system_get_errors(&drv_ctx, &errs) == LR20XX_STATUS_OK) {
				SID_PAL_LOG_ERROR("ERROR %x", errs);
				_log_errors(errs);
			} else
				SID_PAL_LOG_ERROR("fail lr20xx_system_get_errors");
			lr20xx_system_clear_errors(&drv_ctx);
			irq &= ~LR20XX_SYSTEM_IRQ_ERROR;
		}

		if (irq & LR20XX_SYSTEM_IRQ_CMD_ERROR) {
			SID_PAL_LOG_ERROR("CMD_ERROR %04x", saved_cmd);
#ifdef IRQ_DIAG
			strcat(serviced_irqs, "CMD_ERROR ");
#endif /* IRQ_DIAG */
			irq &= ~LR20XX_SYSTEM_IRQ_CMD_ERROR;
		}

		if (irq & LR20XX_SYSTEM_IRQ_PREAMBLE_DETECTED) {
#ifdef IRQ_DIAG
			strcat(serviced_irqs, "PREAMBLE_DETECTED ");
#endif /* IRQ_DIAG */
			irq &= ~LR20XX_SYSTEM_IRQ_PREAMBLE_DETECTED;
		}

		if (irq & LR20XX_SYSTEM_IRQ_FIFO_RX) {
#ifdef IRQ_DIAG
			strcat(serviced_irqs, "FIFO_RX ");
#endif /* IRQ_DIAG */
			irq &= ~LR20XX_SYSTEM_IRQ_FIFO_RX;
		}

		if (irq & LR20XX_SYSTEM_IRQ_RX_TIMESTAMP) {
#ifdef IRQ_DIAG
			strcat(serviced_irqs, "RX_TIMESTAMP ");
#endif /* IRQ_DIAG */
			irq &= ~LR20XX_SYSTEM_IRQ_RX_TIMESTAMP;
		}

		if (irq & LR20XX_SYSTEM_IRQ_LORA_HEADER_ERROR) {
			radio_event = SID_PAL_RADIO_EVENT_RX_TIMEOUT;
#ifdef IRQ_DIAG
			strcat(serviced_irqs, "LORA_HEADER_ERROR ");
#endif /* IRQ_DIAG */
			// is SID_PAL_RADIO_EVENT_HEADER_ERROR -> SID_RAA_PHY_EVENT_HEADER_ERROR taken by MAC?
			irq &= ~LR20XX_SYSTEM_IRQ_LORA_HEADER_ERROR;
			// TODO does receiver shut off? should RX_LED be turned off here?
		}

		if (irq & LR20XX_SYSTEM_IRQ_TIMEOUT) {
			sid_pal_gpio_write(drv_ctx.config->gpios.led_tx, 0);
			sid_pal_gpio_write(drv_ctx.config->gpios.led_rx, 0);
			radio_event = (drv_ctx.radio_state == SID_PAL_RADIO_TX) ?
				SID_PAL_RADIO_EVENT_TX_TIMEOUT :
				SID_PAL_RADIO_EVENT_RX_TIMEOUT;

#ifdef IRQ_DIAG
			if (radio_event == SID_PAL_RADIO_EVENT_TX_TIMEOUT)
				strcat(serviced_irqs, "TX_TIMEOUT");
			else if (radio_event == SID_PAL_RADIO_EVENT_RX_TIMEOUT)
				strcat(serviced_irqs, "RX_TIMEOUT ");
			else
				strcat(serviced_irqs, "?TIMEOUT ");
#endif /* IRQ_DIAG */

			if (drv_ctx.cad_exit_mode == SID_PAL_RADIO_CAD_EXIT_MODE_CS_LBT
					&& radio_event == SID_PAL_RADIO_EVENT_RX_TIMEOUT)
			{
				drv_ctx.cad_exit_mode = SID_PAL_RADIO_CAD_EXIT_MODE_NONE;
#if HALO_ENABLE_DIAGNOSTICS
				radio_event = SID_PAL_RADIO_EVENT_CS_TIMEOUT;
#else
				radio_event = SID_PAL_RADIO_EVENT_UNKNOWN;
				//??? carrier sense to load advanced commands for TX prior to carrier sense
				sid_pal_radio_start_tx(LR20XX_CAD_DEFAULT_TX_TIMEOUT);
#endif
			}

			irq &= ~LR20XX_SYSTEM_IRQ_TIMEOUT;
			if (drv_ctx.modem == SID_PAL_RADIO_MODEM_MODE_LORA) {
				irq &= ~LR20XX_SYSTEM_IRQ_LORA_RX_HEADER_TIMESTAMP;
			}
		}

		if (irq & 0x800) {
#ifdef IRQ_DIAG
			strcat(serviced_irqs, "PA_OCP_OVP ");
#endif /* IRQ_DIAG */
			/* sidewalk takes TX_TIMEOUT as a transmit failure */
			radio_event = SID_PAL_RADIO_EVENT_TX_TIMEOUT;
			irq &= ~0x800;
		}

		if (irq & LR20XX_SYSTEM_IRQ_TX_DONE) {
			sid_pal_gpio_write(drv_ctx.config->gpios.led_tx, 0);
			if (drv_ctx.modem == SID_PAL_RADIO_MODEM_MODE_FSK) {
				// prevent re-use upon next TX:
				drv_ctx.applied_params.sid_pp.payload_length = 0;
			}
#ifdef IRQ_DIAG
			strcat(serviced_irqs, "TX_DONE ");
#endif /* IRQ_DIAG */
			radio_event = SID_PAL_RADIO_EVENT_TX_DONE;
			irq &= ~(LR20XX_SYSTEM_IRQ_TX_DONE | LR20XX_SYSTEM_IRQ_TX_TIMESTAMP | LR20XX_SYSTEM_IRQ_FIFO_TX);
		}

		if (drv_ctx.modem == SID_PAL_RADIO_MODEM_MODE_LORA) {
			if (irq & LR20XX_SYSTEM_IRQ_RX_DONE) {
				sid_pal_gpio_write(drv_ctx.config->gpios.led_rx, 0);
				if (irq & LR20XX_SYSTEM_IRQ_CRC_ERROR) {
					SID_PAL_LOG_WARNING("CRC_ERROR"); // still take packet?
				}
				if (irq & LR20XX_SYSTEM_IRQ_LEN_ERROR) {
					SID_PAL_LOG_WARNING("LEN_ERROR"); // still take packet?
				}
				if ((err = radio_lora_process_rx_done(&drv_ctx)) == RADIO_ERROR_NONE) {
					memset(&drv_ctx.radio_rx_packet->fsk_rx_packet_status, 0, sizeof(sid_pal_radio_fsk_rx_packet_status_t));
					radio_event = SID_PAL_RADIO_EVENT_RX_DONE;
				}
				irq &= ~(LR20XX_SYSTEM_IRQ_RX_DONE | LR20XX_SYSTEM_IRQ_LORA_RX_HEADER_TIMESTAMP | LR20XX_SYSTEM_IRQ_SYNC_WORD_HEADER_VALID );
			}
		} else if (drv_ctx.modem == SID_PAL_RADIO_MODEM_MODE_FSK) {
			if (irq & LR20XX_SYSTEM_IRQ_RX_DONE) {
				radio_fsk_rx_done_status_t fsk_rx_done_status;
				sid_clock_now(SID_CLOCK_SOURCE_UPTIME, &drv_ctx.radio_rx_packet->rcv_tm, NULL);
				sid_pal_gpio_write(drv_ctx.config->gpios.led_rx, 0);
				if (irq & LR20XX_SYSTEM_IRQ_CRC_ERROR) {  /***** this was not in nov18_repos *****/
					SID_PAL_LOG_WARNING("CRC_ERROR"); // still take packet?
				}
				if (irq & LR20XX_SYSTEM_IRQ_LEN_ERROR) {
					SID_PAL_LOG_WARNING("LEN_ERROR"); // still take packet?
					irq &= ~LR20XX_SYSTEM_IRQ_LEN_ERROR; // Nov12-2025: take packet
				}
#ifdef IRQ_DIAG
				strcat(serviced_irqs, "RX_DONE ");
#endif /* IRQ_DIAG */
				if (!(irq & LR20XX_SYSTEM_IRQ_LEN_ERROR)) {
					if( ( err = radio_fsk_process_rx_done( &drv_ctx, &fsk_rx_done_status ) ) == RADIO_ERROR_NONE )
					{
						memset( &drv_ctx.radio_rx_packet->lora_rx_packet_status, 0,
								sizeof( sid_pal_radio_lora_rx_packet_status_t ) );
						radio_event = SID_PAL_RADIO_EVENT_RX_DONE;
					}
					else if( err == RADIO_ERROR_GENERIC )
					{
						// IF the same has to be done for all error rx done status.
						// check only err == RADIO_ERROR_GENERIC
						switch( fsk_rx_done_status )
						{
						case RADIO_FSK_RX_DONE_STATUS_SW_MARK_NOT_PRESENT:
							// TODO WHAT here?
							radio_event = SID_PAL_RADIO_EVENT_RX_ERROR;
							SID_PAL_LOG_WARNING( "fsk_rx SW_MARK_NOT_PRESENT" );
							break;
						case RADIO_FSK_RX_DONE_STATUS_UNKNOWN_ERROR:
							SID_PAL_LOG_WARNING( "fsk_rx UNKNOWN_ERROR" );
							// TODO WHAT here?
							radio_event = SID_PAL_RADIO_EVENT_RX_ERROR;
							break;
						case RADIO_FSK_RX_DONE_STATUS_BAD_CRC:
							SID_PAL_LOG_WARNING( "fsk_rx BAD_CRC" );
							radio_event = SID_PAL_RADIO_EVENT_RX_ERROR;
							break;
						default:
							SID_PAL_LOG_ERROR( "fsk_rx_done_status %d", fsk_rx_done_status );
							radio_event = SID_PAL_RADIO_EVENT_RX_ERROR;
							break;
						}
					}
				} else {
					radio_event = SID_PAL_RADIO_EVENT_RX_ERROR;
					SID_PAL_LOG_WARNING("IRQ_LEN_ERROR with RX_DONE");
					irq &= ~LR20XX_SYSTEM_IRQ_LEN_ERROR;
				}

				irq &= ~( LR20XX_SYSTEM_IRQ_RX_TIMESTAMP | /*LR20XX_SYSTEM_IRQ_PREAMBLE_DETECTED |*/
						LR20XX_SYSTEM_IRQ_SYNC_WORD_HEADER_VALID | LR20XX_SYSTEM_IRQ_RX_DONE);
			}
		} // else other than FSK or LORA

		if (irq & LR20XX_SYSTEM_IRQ_LEN_ERROR) {
			/* if length error ocurred by itself without RX_DONE */
			SID_PAL_LOG_WARNING("IRQ_LEN_ERROR");
			radio_event = SID_PAL_RADIO_EVENT_RX_ERROR;
			irq &= ~LR20XX_SYSTEM_IRQ_LEN_ERROR;
		}

#ifdef IRQ_DIAG
		if (!timeout_by_itself) {
			SID_PAL_LOG_INFO("svcd irqs %s", serviced_irqs);
		}
#endif /* IRQ_DIAG */
		if (irq != 0) {
			SID_PAL_LOG_WARNING("irq remaining %x", irq);
		}
	} while (0);

	if (SID_PAL_RADIO_EVENT_UNKNOWN != radio_event) {
		drv_ctx.report_radio_event(radio_event);
	}

	/*if (drv_ctx.inhibit_sleep) {
		drv_ctx.inhibit_sleep = false;
		SID_PAL_LOG_INFO("irq service done, sleep here? %u", drv_ctx.deferred_sleep_us);
		//sid_pal_radio_sleep(drv_ctx.deferred_sleep_us);
	}*/
	return err;
}

static int32_t radio_subghz_platform_init(void)
{
	int32_t err = RADIO_ERROR_INVALID_PARAMS;

	if (drv_ctx.config->bus_selector.client_selector != HALO_GPIO_NOT_CONNECTED) {
		if (sid_pal_gpio_set_direction(drv_ctx.config->bus_selector.client_selector,
			SID_PAL_GPIO_DIRECTION_OUTPUT) != SID_ERROR_NONE) {
			goto ret;
		}
		if (sid_pal_gpio_write(drv_ctx.config->bus_selector.client_selector, true) != SID_ERROR_NONE) {
			goto ret;
		}
	} else {
		SID_PAL_LOG_ERROR("no client_selector pin");
		goto ret;
	}

#ifdef BOARD_HAL_IO_EXPANDER_SUBG_BAND_PIN
		if (sid_pal_gpio_set_direction(BOARD_HAL_EXP_GPIO( BOARD_HAL_IO_EXPANDER_SUBG_BAND_PIN),
			SID_PAL_GPIO_DIRECTION_OUTPUT) != SID_ERROR_NONE) {
			goto ret;
		}

		if (sid_pal_gpio_write(BOARD_HAL_EXP_GPIO( BOARD_HAL_IO_EXPANDER_SUBG_BAND_PIN), 0) != SID_ERROR_NONE) {
			goto ret;
		}
#endif

	if (drv_ctx.config->gpios.radio_busy != HALO_GPIO_NOT_CONNECTED) {
		if (sid_pal_gpio_set_direction(drv_ctx.config->gpios.radio_busy,
			SID_PAL_GPIO_DIRECTION_INPUT) != SID_ERROR_NONE) {
			goto ret;
		}
	}

	if (drv_ctx.config->gpios.int1 != HALO_GPIO_NOT_CONNECTED) {
		if (sid_pal_gpio_set_direction(drv_ctx.config->gpios.int1,
			SID_PAL_GPIO_DIRECTION_INPUT) != SID_ERROR_NONE) {
			goto ret;
		}
	}

	if (drv_ctx.config->gpios.tx_bypass != HALO_GPIO_NOT_CONNECTED) {
		if (sid_pal_gpio_set_direction(drv_ctx.config->gpios.tx_bypass,
			SID_PAL_GPIO_DIRECTION_OUTPUT) != SID_ERROR_NONE) {
			goto ret;
		}
	}

	if (drv_ctx.config->gpios.led_tx != HALO_GPIO_NOT_CONNECTED) {
		if (sid_pal_gpio_set_direction(drv_ctx.config->gpios.led_tx,
			SID_PAL_GPIO_DIRECTION_OUTPUT) != SID_ERROR_NONE) {
			goto ret;
		}
	}

	if (drv_ctx.config->gpios.led_rx != HALO_GPIO_NOT_CONNECTED) {
		if (sid_pal_gpio_set_direction(drv_ctx.config->gpios.led_rx,
			SID_PAL_GPIO_DIRECTION_OUTPUT) != SID_ERROR_NONE) {
			goto ret;
		}
	}

	if (drv_ctx.config->gpios.rf_sw_ena != HALO_GPIO_NOT_CONNECTED) {
		if (sid_pal_gpio_set_direction(drv_ctx.config->gpios.rf_sw_ena,
			SID_PAL_GPIO_DIRECTION_OUTPUT) != SID_ERROR_NONE) {
			goto ret;
		}
	}

	if (drv_ctx.config->gpios.power != HALO_GPIO_NOT_CONNECTED) {
		if (sid_pal_gpio_set_direction(drv_ctx.config->gpios.power,
			SID_PAL_GPIO_DIRECTION_OUTPUT) != SID_ERROR_NONE) {
			goto ret;
		}
	}

	if (drv_ctx.config->pa_cfg_callback == NULL) {
		goto ret;
	}

	if (drv_ctx.config->bus_factory->create(&drv_ctx.bus_iface, drv_ctx.config->bus_factory->config) != SID_ERROR_NONE) {
		SID_PAL_LOG_ERROR("fail bus_factory->create");
		err = RADIO_ERROR_IO_ERROR;
		goto ret;
	}

	err = RADIO_ERROR_NONE;

ret:
	return err;
}


static void radio_irq(uint32_t pin, void * callback_arg)
{
	(void)callback_arg;

	uint8_t pinState;
	if (sid_pal_gpio_read(pin, &pinState) == SID_ERROR_NONE) {
		if (pinState) {
			sid_clock_now(SID_CLOCK_SOURCE_UPTIME, &drv_ctx.radio_rx_packet->rcv_tm, NULL);
			//nov13 -- drv_ctx.inhibit_sleep = true;
			drv_ctx.irq_handler();
		} /*else {
		 	// is interrupt also firing on falling edge?
			SID_HAL_LOG_INFO("radio irq low");
		}*/
	} else {
		SID_PAL_LOG_ERROR("gpio_read fail");
	}
}

static bool is_interrupt_asserted(const char *txt)
{
	uint8_t pinState;
	if (sid_pal_gpio_read(drv_ctx.config->gpios.int1, &pinState) != SID_ERROR_NONE) {
		SID_PAL_LOG_ERROR("gpio_read int1 fail");
		return false;
	}
	SID_PAL_LOG_INFO("%s, stat int %u, pin %u", txt, drv_ctx.last.stat.bits.interrupt_status, pinState);
	
	return drv_ctx.last.stat.bits.interrupt_status || pinState;
}

int32_t sid_pal_radio_init(sid_pal_radio_event_notify_t notify, sid_pal_radio_irq_handler_t dio_irq_handler, sid_pal_radio_rx_packet_t *rx_packet)
{
	int32_t err;

	do {
#ifdef ENABLE_PATCH
		lr20xx_patch_version_t pv;
#endif /* ENABLE_PATCH */
		if (notify == NULL || dio_irq_handler == NULL || rx_packet == NULL) {
			err = RADIO_ERROR_INVALID_PARAMS;
			break;
		}

		drv_ctx.radio_rx_packet = rx_packet;
		drv_ctx.report_radio_event = notify;
		drv_ctx.irq_handler = dio_irq_handler;
		drv_ctx.modem = 0x7f; // not in any mode until sid_pal_radio_set_modem_mode()

		sid_pal_radio_set_region(drv_ctx.config->regional_config.radio_region);

		if ((err = radio_subghz_platform_init()) != RADIO_ERROR_NONE) {
			SID_PAL_LOG_ERROR("platform_init fail");
			break;
		}

		if ((err = radio_subghz_set_radio_mode(false, false)) != RADIO_ERROR_NONE) {
			break;
		}
		if (lr20xx_system_reset(&drv_ctx) != LR20XX_STATUS_OK) {
			SID_PAL_LOG_ERROR("system_reset fail");
			err = RADIO_ERROR_IO_ERROR;
			break;
		}
		drv_ctx.sleeping = false;	// the radio is in standby mode after hardware reset
		drv_ctx.calibrated_radio_freq_hz = UINT_MAX;	// uncalibrated

		if (lr20xx_system_set_reg_mode(&drv_ctx, drv_ctx.config->regulator_mode) != LR20XX_STATUS_OK) {
			SID_PAL_LOG_ERROR("fail set_reg_mode");
			err = RADIO_ERROR_IO_ERROR;
			break;
		}

		lr20xx_system_version_t version = {0};
		if (lr20xx_system_get_version( &drv_ctx, &version ) != LR20XX_STATUS_OK) {
			SID_PAL_LOG_ERROR("fail get_version");
			return RADIO_ERROR_IO_ERROR;
		}
		SID_HAL_LOG_INFO("LR20xx v%u.%u", version.major, version.minor);

		if (drv_ctx.config->tcxo.has_tcxo) {
			SID_HAL_LOG_INFO("has_tcxo");
			if (lr20xx_system_set_tcxo_mode(&drv_ctx, drv_ctx.config->tcxo.supply, drv_ctx.config->tcxo.startup_time_in_tick) != LR20XX_STATUS_OK) {
				SID_PAL_LOG_ERROR("fail set_tcxo_mode");
				err = RADIO_ERROR_IO_ERROR;
				break;
			}
		}

		SID_HAL_LOG_INFO("lfclk_cfg %u", drv_ctx.config->lfclk_cfg);
		if (lr20xx_system_cfg_lfclk(&drv_ctx, drv_ctx.config->lfclk_cfg) != LR20XX_STATUS_OK) {
			SID_PAL_LOG_ERROR("fail cfg_lfclk");
			err = RADIO_ERROR_IO_ERROR;
			break;
		}

		if (lr20xx_system_clear_errors(&drv_ctx) != LR20XX_STATUS_OK) {
			SID_PAL_LOG_ERROR("fail clear_errors");
			err = RADIO_ERROR_IO_ERROR;
			break;
		}

#ifdef ENABLE_PATCH
		if (lr20xx_workaround_load_pram(&drv_ctx) != LR20XX_STATUS_OK) {
			SID_PAL_LOG_ERROR("fail load_pram");
			err = RADIO_ERROR_IO_ERROR;
			break;
		}
		if (lr20xx_patch_get_version(&drv_ctx, &pv) != LR20XX_STATUS_OK) {
			SID_PAL_LOG_ERROR("fail patch_version");
			err = RADIO_ERROR_IO_ERROR;
			break;
		}
		if (pv.is_pram_loaded) {
			SID_PAL_LOG_INFO("pram type %x, pram version %x", pv.pram_type, pv.pram_version);
		} else
			SID_PAL_LOG_INFO("pram not loaded");
#endif /* ENABLE_PATCH */

		if (lr20xx_system_clear_irq_status(&drv_ctx, LR20XX_SYSTEM_IRQ_ALL_MASK) != LR20XX_STATUS_OK) {
			SID_PAL_LOG_ERROR("fail clear_irq");
			err = RADIO_ERROR_IO_ERROR;
			break;
		}
	
		drv_ctx.irq_dio = 0;
		uint8_t dio_count = lr20xx_system_dio_get_count( );
		for( uint8_t dio_nth = 0; dio_nth < dio_count; dio_nth++ ) {   
			lr20xx_system_dio_t dio;
			/* Nordic: DIO routing comes from the shield getters (shields/), the const
			 * array in radio_lr20xx_device_config_t cannot be filled from a static
			 * initializer in the app config. */
			lr20xx_system_dio_func_t dio_function;
			lr20xx_system_dio_drive_t dio_drive;
			if( !lr20xx_system_dio_get_nth( dio_nth, &dio ) ) {
				SID_HAL_LOG_WARNING("!lr20xx_system_dio_get_nth()");
				break; // TODO does it return false for last dio?
			}

			dio_function = smtc_shield_lr20xx_get_dio_function( dio );
			dio_drive = smtc_shield_lr20xx_get_dio_sleep_drive( dio );

			if( dio_function == LR20XX_SYSTEM_DIO_FUNC_HF_CLK_OUT ) {   
				lr20xx_system_cfg_clk_output( &drv_ctx, LR20XX_SYSTEM_HF_CLK_SCALING_31250_HZ );
			}

			lr20xx_system_set_dio_function( &drv_ctx, dio, dio_function, dio_drive );

			if( dio_function == LR20XX_SYSTEM_DIO_FUNC_RF_SWITCH ) {   
				lr20xx_system_dio_rf_switch_cfg_t rf_switch_cfg = smtc_shield_lr20xx_get_rf_switch_cfg( dio );
				lr20xx_system_set_dio_rf_switch_cfg( &drv_ctx, dio, rf_switch_cfg );
			} else if( dio_function == LR20XX_SYSTEM_DIO_FUNC_IRQ) {
				SID_HAL_LOG_INFO("DIO_FUNC_IRQ dio=%u", dio);
				drv_ctx.irq_dio = dio;
			}
		} // for (dio_nth)

		if (sid_pal_gpio_set_irq(drv_ctx.config->gpios.int1,
			SID_PAL_GPIO_IRQ_TRIGGER_RISING, radio_irq, NULL) != SID_ERROR_NONE) {
			err = RADIO_ERROR_IO_ERROR;
			SID_PAL_LOG_ERROR("sid_pal_gpio_set_irq fail");
			break;
		} // SID_PAL_GPIO_IRQ_TRIGGER_EDGE
		if ((err = sid_pal_gpio_input_mode(drv_ctx.config->gpios.int1, SID_PAL_GPIO_INPUT_CONNECT)) != SID_ERROR_NONE) {
			SID_PAL_LOG_ERROR("%d = sid_pal_gpio_input_mode(gpios.int1=%u)", err, drv_ctx.config->gpios.int1);
			break;
		}

		{ /* enable interrupt pin output for calibration error indication */
			// operating interrupts not known until sid_pal_radio_set_modem_mode()
			drv_ctx.irq_mask = LR20XX_SYSTEM_IRQ_CMD_ERROR | LR20XX_SYSTEM_IRQ_ERROR;
			if (drv_ctx.irq_dio == 0) {
				SID_PAL_LOG_ERROR("irq_dio not assigned to dio-pin");
				err =  RADIO_ERROR_NOT_SUPPORTED;
				break;
			}
			
			if (lr20xx_system_set_dio_irq_cfg(&drv_ctx, drv_ctx.irq_dio, drv_ctx.irq_mask) != LR20XX_STATUS_OK) {
				SID_PAL_LOG_ERROR("fail lr20xx_system_set_dio_irq_cfg");
				err = RADIO_ERROR_HARDWARE_ERROR;
				break;
			}
		}

		if (drv_ctx.config->regional_config.radio_region == RADIO_REGION_NA) {
			lr20xx_system_standby_mode_t standby_cfg = LR20XX_SYSTEM_STANDBY_MODE_XOSC;
			bool cal_fail = false;
			unsigned delay_step_us = 3000, total_wait_us = 90000;
			lr20xx_radio_common_front_end_calibration_value_t calibration = {
				.frequency_in_hertz = 915000000, /* NA band center */
				.rx_path = LR20XX_RX_PATH
			};
			is_interrupt_asserted("before set_pkt_type");
			if (lr20xx_radio_common_set_pkt_type(&drv_ctx, LR20XX_RADIO_COMMON_PKT_TYPE_FSK) != LR20XX_STATUS_OK) {
				SID_PAL_LOG_ERROR("fail lr20xx_radio_common_set_pkt_type");
				err = RADIO_ERROR_HARDWARE_ERROR;
				break;
			}
			lr20xx_radio_common_set_rf_freq(&drv_ctx, calibration.frequency_in_hertz);
			if (lr20xx_system_set_standby_mode(&drv_ctx, standby_cfg) != LR20XX_STATUS_OK) {
				SID_PAL_LOG_ERROR("fail set_standby");
				err = RADIO_ERROR_HARDWARE_ERROR;
				break;
			}
			do {
				cal_fail = false;
				SID_HAL_LOG_INFO("region NA %u, cal at %u", drv_ctx.config->regional_config.radio_region, calibration.frequency_in_hertz);
				if (lr20xx_radio_common_calibrate_front_end_helper( &drv_ctx, &calibration, 1 ) != LR20XX_STATUS_OK) {
					SID_PAL_LOG_ERROR("fail cal_fe");
					err = RADIO_ERROR_HARDWARE_ERROR;
					break;
				} else
					drv_ctx.calibrated_radio_freq_hz = calibration.frequency_in_hertz;

				for (unsigned n = 0; n < total_wait_us; n += delay_step_us) {
					uint8_t pinState;
					if (sid_pal_gpio_read(drv_ctx.config->gpios.int1, &pinState) == SID_ERROR_NONE) {
						if (pinState) {
							SID_HAL_LOG_WARNING("pin interrupt after cal, %u", n);
							sid_pal_radio_irq_process();
							n = total_wait_us; // end wait for loop
							cal_fail = true;
							calibration.frequency_in_hertz += 4000000;
							if (calibration.frequency_in_hertz > 920000000)
								calibration.frequency_in_hertz = 908000000;
							/*err = RADIO_ERROR_HARDWARE_ERROR;	// exit out upon first fail
							break;*/
						} else
							sid_pal_delay_us(delay_step_us);
					} else {
						SID_PAL_LOG_ERROR("fail gpio");
					}
				}
				SID_PAL_LOG_FLUSH();
			} while (cal_fail);
		} else {
			SID_HAL_LOG_WARNING("other region %u", drv_ctx.config->regional_config.radio_region);
		}	

		if (lr20xx_radio_common_set_rx_path( &drv_ctx, LR20XX_RX_PATH, drv_ctx.config->rx_boost_mode) != LR20XX_STATUS_OK) {

			SID_PAL_LOG_ERROR("fail set_rx_path");
			err = RADIO_ERROR_HARDWARE_ERROR;
			break;
		}

		//nov13 -- drv_ctx.inhibit_sleep = false;
		drv_ctx.radio_state = SID_PAL_RADIO_UNKNOWN; // init
		drv_ctx.cad_exit_mode = SID_PAL_RADIO_CAD_EXIT_MODE_NONE;
		memset(&drv_ctx.applied_params.mod_params, 0, sizeof(sid_pal_radio_fsk_modulation_params_t));
		memset(&drv_ctx.applied_params.syncword, 0, SID_PAL_RADIO_FSK_SYNC_WORD_LENGTH);
		drv_ctx.applied_params.syncword_nbits = 0;
		memset(&drv_ctx.applied_params.sid_pp, 0, sizeof(sid_pal_radio_fsk_packet_params_t));
		drv_ctx.applied_params.phy_header[0] = drv_ctx.applied_params.phy_header[1] = 0;
	} while (0);

	if (err == RADIO_ERROR_NONE)
		SID_HAL_LOG_INFO("sid_pal_radio_init done ok");
	else
		SID_HAL_LOG_WARNING("sid_pal_radio_init done %d", err);

	return err;
}

void set_radio_lr20xx_device_config(const radio_lr20xx_device_config_t *cfg)
{
	drv_ctx.config = cfg;
}

int32_t sid_pal_radio_set_region(sid_pal_radio_region_code_t region)
{
	int32_t err = RADIO_ERROR_NOT_SUPPORTED;

	if (region <= SID_PAL_RADIO_RC_NONE || region >= SID_PAL_RADIO_RC_MAX) {
		return RADIO_ERROR_INVALID_PARAMS;
	}

	for (uint8_t i = 0; i < drv_ctx.config->regional_config.reg_param_table_size; i++) {
		if (region == drv_ctx.config->regional_config.reg_param_table[i].param_region) {
			drv_ctx.regional_radio_param = drv_ctx.config->regional_config.reg_param_table[i];
			err = RADIO_ERROR_NONE;
			break;
		}
	}

	return err;
}

int32_t sid_pal_radio_get_chan_noise(uint32_t freq, int16_t *noise)
{
   int32_t err, irq_err;

    if ((err = sid_pal_radio_set_frequency(freq)) != RADIO_ERROR_NONE) {
        goto ret;
    }

    if ((err = sid_pal_radio_start_continuous_rx()) != RADIO_ERROR_NONE) {
        goto ret;
    }

    for (uint8_t i = 0; i < LR20XX_NOISE_SAMPLE_SIZE; i++) {
        sid_pal_delay_us(LR20XX_MIN_CHANNEL_NOISE_DELAY_US);
        *noise += sid_pal_radio_rssi();
    }

    *noise /= LR20XX_NOISE_SAMPLE_SIZE;

    if ((irq_err = sid_pal_radio_standby()) != RADIO_ERROR_NONE) {
        err = irq_err;
    }

ret:
    return err;
}

int32_t sid_pal_radio_set_tx_continuous_preamble( uint32_t freq, int8_t power )
{
    int32_t err;

    do
    {
        if( ( err = sid_pal_radio_set_frequency( freq ) != RADIO_ERROR_NONE ) )
        {
            break;
        }

        if( ( err = sid_pal_radio_set_tx_power( power ) != RADIO_ERROR_NONE ) )
        {
            break;
        }

        if( lr20xx_system_set_standby_mode( &drv_ctx, LR20XX_SYSTEM_STANDBY_MODE_XOSC) != LR20XX_STATUS_OK )
        {
            err = RADIO_ERROR_HARDWARE_ERROR;
            break;
        }

        if( ( err = radio_subghz_set_radio_mode( true, true/*, drv_ctx.pa_cfg.enable_ext_pa*/ ) ) != RADIO_ERROR_NONE )
        {
            break;
        }

		if (lr20xx_system_clear_irq_status(&drv_ctx, LR20XX_SYSTEM_IRQ_ALL_MASK) != LR20XX_STATUS_OK) {
			break;
		}

		
        if( lr20xx_radio_common_set_tx_test_mode( &drv_ctx, LR20XX_RADIO_COMMON_TX_TEST_MODE_INFINITE_PREAMBLE) != LR20XX_STATUS_OK )
        {
            err = RADIO_ERROR_HARDWARE_ERROR;
            break;
        }
        drv_ctx.radio_state = SID_PAL_RADIO_TX;
    } while( 0 );

    return err;
}

halo_drv_semtech_ctx_t* lr20xx_get_drv_ctx()
{
	return &drv_ctx;
}


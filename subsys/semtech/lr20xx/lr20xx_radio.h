/*
 * Copyright (c) 2019-2020 Amazon.com, Inc. or its affiliates. All Rights Reserved.
 *
 * This file has private functions needed by the driver
 */

#ifndef LR20XX_RADIO_H
#define LR20XX_RADIO_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include <stdlib.h>

#include <lr20xx_config.h>
#include <lr20xx_radio_fsk_types.h>
#include <lr20xx_radio_advanced.h>

#include <sid_pal_radio_ifc.h>
#include <sid_pal_gpio_ifc.h>

typedef enum {
	RADIO_FSK_RX_DONE_STATUS_OK = 0,
	RADIO_FSK_RX_DONE_STATUS_INVALID_PARAMETER,
	RADIO_FSK_RX_DONE_STATUS_INVALID_LENGTH,
	RADIO_FSK_RX_DONE_STATUS_BAD_CRC,
	RADIO_FSK_RX_DONE_STATUS_TIMEOUT,
	RADIO_FSK_RX_DONE_STATUS_UNKNOWN_ERROR,
	RADIO_FSK_RX_DONE_STATUS_SW_MARK_NOT_PRESENT,
} radio_fsk_rx_done_status_t;

typedef enum {
	FSK_PREPARED_FOR_NONE = 0,
	FSK_PREPARED_FOR_RX,
	FSK_PREPARED_FOR_TX
} fsk_prepared_t;

typedef union {
	struct {
		uint16_t chip_mode:			3; // 0,1,2
		uint16_t rfu:				1; // 3
		uint16_t reset_source:		4; // 4,5,6,7
		uint16_t interrupt_status:	1; // 8
		uint16_t command_status:	3; // 9,10.11
		uint16_t unused:			4; // 12,13,14,15
	} bits;
	uint16_t word;
} lr20xx_stat_t;

typedef struct {
	const radio_lr20xx_device_config_t *config;
	smtc_shield_lr20xx_pa_pwr_cfg_t pa_cfg;
	radio_lr20xx_regional_param_t regional_radio_param;
	const struct sid_pal_serial_bus_iface *bus_iface;
	sid_pal_radio_modem_mode_t modem;
	uint8_t radio_state;
	sid_pal_radio_rx_packet_t *radio_rx_packet;
	sid_pal_radio_event_notify_t report_radio_event;
	sid_pal_radio_irq_handler_t irq_handler;
	int radio_freq_hz;	// signed to permit subtraction math
	int calibrated_radio_freq_hz;	// signed to permit subtraction math
	sid_pal_radio_cad_param_exit_mode_t cad_exit_mode;
	lr20xx_system_irq_mask_t irq_mask;  // bits enabled out to irq pin
	lr20xx_system_dio_t irq_dio;  // the pin used for radio irq
	bool sleeping;
	/*bool inhibit_sleep; // prevent sleeping during a not-yet-serviced radio interrupt
	uint32_t deferred_sleep_us;*/
	uint16_t sid_whitening_seed;
	//volatile fsk_prepared_t _fsk_prepared_for;
	struct {
		fsk_prepared_t _for;
		bool applied;
		bool dont_care;
	} fsk_prepared;
	struct {
		lr20xx_radio_advanced_crc_cfg_t crc_cfg;
		bool enable_whitening;
		uint8_t phy_header[2];
	} fsk_adv;

	struct {
		sid_pal_radio_fsk_modulation_params_t mod_params;
		uint8_t syncword_nbits;
		uint8_t syncword[SID_PAL_RADIO_FSK_SYNC_WORD_LENGTH];
		uint8_t phy_header[2];
		sid_pal_radio_fsk_packet_params_t sid_pp;
	} applied_params;

	struct {
		lr20xx_stat_t stat;
		uint16_t command;
		uint16_t failedCommand;
	} last;

} halo_drv_semtech_ctx_t;

halo_drv_semtech_ctx_t* lr20xx_get_drv_ctx(void);

int32_t radio_fsk_process_rx_done(halo_drv_semtech_ctx_t *drv_ctx, radio_fsk_rx_done_status_t *rx_done_status);

const char *for_to_str(fsk_prepared_t p);

const char *chip_mode_to_str(lr20xx_system_chip_modes_t chipMode);

int32_t radio_lora_process_rx_done(halo_drv_semtech_ctx_t *drv_ctx);

int32_t get_radio_lr20xx_pa_config(lr20xx_radio_common_pa_cfg_t *cfg);
#ifdef __cplusplus
}
#endif

#endif //LR20XX_RADIO_H

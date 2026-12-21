#ifndef LR20XX_CONFIG_H
#define LR20XX_CONFIG_H

#ifdef __cplusplus
extern "C" {
#endif

#include <semtech_radio_ifc.h>
#include <sid_pal_radio_ifc.h>
#include <sid_pal_serial_bus_ifc.h>
#include <smtc_shield_lr20xx_interface.h>
#include <lr20xx_radio_fsk_common_types.h>

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

#define HALO_GPIO_NOT_CONNECTED				 128

#define RADIO_REGION_NA			SID_PAL_RADIO_RC_NA
#define RADIO_REGION_EU			SID_PAL_RADIO_RC_EU
#define RADIO_REGION_NONE		SID_PAL_RADIO_RC_NONE

#define SMTC_SHIELD_LR20XX_SUPPORTED_DIO_NUM		7

typedef int32_t (*radio_lr20xx_get_pa_cfg_t)(int8_t tx_power, smtc_shield_lr20xx_pa_pwr_cfg_t *pa_cfg);

typedef struct smtc_shield_lr20xx_dio_cfg_s
{
	lr20xx_system_dio_func_t		  dio_function;
	lr20xx_system_dio_drive_t		 dio_drive_sleep;
	lr20xx_system_dio_rf_switch_cfg_t rf_switch_cfg;
	lr20xx_system_irq_mask_t		  irq_mask;
} smtc_shield_lr20xx_dio_cfg_t;

typedef struct radio_lr20xx_regional_param {
	uint8_t param_region;
	int8_t max_tx_power[SID_PAL_RADIO_DATA_RATE_MAX_NUM];

	int8_t cca_level_adjust[SID_PAL_RADIO_DATA_RATE_MAX_NUM];
	int16_t ant_dbi;
} radio_lr20xx_regional_param_t;

typedef struct radio_lr20xx_regional_config {
   uint8_t radio_region;
   uint8_t reg_param_table_size;
   const radio_lr20xx_regional_param_t *reg_param_table;
} radio_lr20xx_regional_config_t;

typedef struct radio_lr20xx_tcxo {
	bool								has_tcxo;
	lr20xx_system_tcxo_supply_voltage_t supply;
	uint32_t							startup_time_in_tick;
} radio_lr20xx_tcxo_t;

typedef struct {
	const struct sid_pal_serial_bus_factory *bus_factory;

	/*uint32_t gpio_power;
	uint32_t gpio_int1;
	uint32_t gpio_radio_busy;
	uint32_t gpio_rf_sw_ena;
	uint32_t gpio_tx_bypass;
	uint32_t gpio_led_tx;
	uint32_t gpio_led_rx;*/
	struct {
		uint32_t power;
		uint32_t int1;
		uint32_t radio_busy;
		uint32_t rf_sw_ena;
		uint32_t led_tx;
		uint32_t led_rx;
		uint32_t tx_bypass;
	} gpios;

	struct sid_pal_serial_bus_client bus_selector;
	const radio_lr20xx_get_pa_cfg_t pa_cfg_callback;
	const lr20xx_radio_common_ramp_time_t pa_ramp_time;
	lr20xx_radio_common_rx_path_boost_mode_t rx_boost_mode;
	lr20xx_radio_fsk_common_bw_t fsk_rx_bw_for_150KHz;
	const smtc_shield_lr20xx_dio_cfg_t transceiver_dio_cfg[SMTC_SHIELD_LR20XX_SUPPORTED_DIO_NUM];
	lr20xx_system_lfclk_cfg_t lfclk_cfg;
	lr20xx_system_reg_mode_t regulator_mode;
	radio_lr20xx_tcxo_t tcxo;
	uint16_t wakeup_delay_us;
	int8_t lna_gain;

	struct {
		uint8_t *p;
		size_t   size;
	} internal_buffer;

	sid_pal_radio_state_transition_timings_t state_timings;
	radio_lr20xx_regional_config_t regional_config;
} radio_lr20xx_device_config_t;

/** @brief Set Semtech radio config parameters
 *
 *  @param pointer to lr20xx radio device config
 */
void set_radio_lr20xx_device_config(const radio_lr20xx_device_config_t *cfg);

#ifdef __cplusplus
}
#endif

#endif /* HALO_DEV_RADIO_LR20XX_INCLUDE_EXPORT_DEV_RADIO_LR20XX_CONFIG_H */


#include <lr20xx_radio.h>
#include <lr20xx_radio_lora.h>
#include <lr20xx_radio_fifo.h>
#include <assert.h>
#include <sid_pal_log_ifc.h>

/*
* This function returns the tx processing delay of LoRa.
* (refer to https://issues.labcollab.net/browse/HALO-9632)
* Tx processing delay is defined as the time difference between the time
* when mac schedules to send tx and the first bit of tx.
* The measured value of tx processing delay is around 336 us.(refer to the
* value of "t0" in the JIRA).
*/
#define SX126X_TX_PROCESS_DELAY_US 336 // TODO for LR20xx

// Radio Rx process time = 286 us
// HALO-9631: Compensate the rx process time
#define SX126X_RX_PROCESS_DELAY_US 286 // TODO for LR20xx

static const uint32_t radio_lora_symb_time[3][8] = {{32768, 16384, 8192, 4096, 2048, 1024, 512, 256}, // 125 KHz
											{16384, 8192, 4096, 2048, 1024, 512, 256, 128}, // 250 KHz
											{8192, 4096, 2048, 1024, 512, 256, 128, 64}}; // 500 KHz


static bool lora_low_data_rate_optimize(lr20xx_radio_lora_sf_t sf, lr20xx_radio_lora_bw_t bw)
{
	if (((bw == LR20XX_RADIO_LORA_BW_125) && ((sf == LR20XX_RADIO_LORA_SF11) || (sf == LR20XX_RADIO_LORA_SF12)))
		|| ((bw == LR20XX_RADIO_LORA_BW_250) && (sf == LR20XX_RADIO_LORA_SF12))) {
		return true;
	}
	return false;
}

static void radio_to_lr20xx_lora_modulation_params(lr20xx_radio_lora_mod_params_t *sx_m, const sid_pal_radio_lora_modulation_params_t *rd_m)
{
	_Static_assert(LR20XX_RADIO_LORA_SF5 == SID_PAL_RADIO_LORA_SF5, "Invalid convertion");
	_Static_assert(LR20XX_RADIO_LORA_SF6 == SID_PAL_RADIO_LORA_SF6, "Invalid convertion");
	_Static_assert(LR20XX_RADIO_LORA_SF7 == SID_PAL_RADIO_LORA_SF7, "Invalid convertion");
	_Static_assert(LR20XX_RADIO_LORA_SF8 == SID_PAL_RADIO_LORA_SF8, "Invalid convertion");
	_Static_assert(LR20XX_RADIO_LORA_SF9 == SID_PAL_RADIO_LORA_SF9, "Invalid convertion");
	_Static_assert(LR20XX_RADIO_LORA_SF10 == SID_PAL_RADIO_LORA_SF10, "Invalid convertion");
	_Static_assert(LR20XX_RADIO_LORA_SF11 == SID_PAL_RADIO_LORA_SF11, "Invalid convertion");
	_Static_assert(LR20XX_RADIO_LORA_SF12 == SID_PAL_RADIO_LORA_SF12, "Invalid convertion");
	sx_m->sf = (lr20xx_radio_lora_sf_t)rd_m->spreading_factor;

	_Static_assert(LR20XX_RADIO_LORA_BW_10 == SID_PAL_RADIO_LORA_BW_10KHZ, "Invalid convertion"); // 8
	_Static_assert(LR20XX_RADIO_LORA_BW_15 == SID_PAL_RADIO_LORA_BW_15KHZ, "Invalid convertion"); // 1
	_Static_assert(LR20XX_RADIO_LORA_BW_20 == SID_PAL_RADIO_LORA_BW_20KHZ, "Invalid convertion"); // 9
	_Static_assert(LR20XX_RADIO_LORA_BW_31 == SID_PAL_RADIO_LORA_BW_31KHZ, "Invalid convertion"); // 2
	_Static_assert(LR20XX_RADIO_LORA_BW_41 == SID_PAL_RADIO_LORA_BW_41KHZ, "Invalid convertion"); // a
	_Static_assert(LR20XX_RADIO_LORA_BW_62 == SID_PAL_RADIO_LORA_BW_62KHZ, "Invalid convertion"); // 3
	_Static_assert(LR20XX_RADIO_LORA_BW_125 == SID_PAL_RADIO_LORA_BW_125KHZ, "Invalid convertion"); // 4
	_Static_assert(LR20XX_RADIO_LORA_BW_250 == SID_PAL_RADIO_LORA_BW_250KHZ, "Invalid convertion"); // 5
	_Static_assert(LR20XX_RADIO_LORA_BW_500 == SID_PAL_RADIO_LORA_BW_500KHZ, "Invalid convertion"); // 6
	assert(rd_m->bandwidth != SID_PAL_RADIO_LORA_BW_7KHZ); // Not supported
	sx_m->bw = (lr20xx_radio_lora_bw_t)rd_m->bandwidth;

	_Static_assert(LR20XX_RADIO_LORA_CR_4_5 == SID_PAL_RADIO_LORA_CODING_RATE_4_5, "Invalid convertion"); // 1
	_Static_assert(LR20XX_RADIO_LORA_CR_4_6 == SID_PAL_RADIO_LORA_CODING_RATE_4_6, "Invalid convertion"); // 2
	_Static_assert(LR20XX_RADIO_LORA_CR_4_7 == SID_PAL_RADIO_LORA_CODING_RATE_4_7, "Invalid convertion"); // 3
	_Static_assert(LR20XX_RADIO_LORA_CR_4_8 == SID_PAL_RADIO_LORA_CODING_RATE_4_8, "Invalid convertion"); // 4
	_Static_assert(LR20XX_RADIO_LORA_CR_LI_4_5 == SID_PAL_RADIO_LORA_CODING_RATE_4_5_LI, "Invalid convertion"); // 5
	_Static_assert(LR20XX_RADIO_LORA_CR_LI_4_6 == SID_PAL_RADIO_LORA_CODING_RATE_4_6_LI, "Invalid convertion"); // 6
	_Static_assert(LR20XX_RADIO_LORA_CR_LI_4_8 == SID_PAL_RADIO_LORA_CODING_RATE_4_8_LI, "Invalid convertion"); // 7

	sx_m->cr = (lr20xx_radio_lora_cr_t)rd_m->coding_rate;

	sx_m->ppm = lora_low_data_rate_optimize(rd_m->spreading_factor, rd_m->bandwidth);
}

static void radio_to_lr20xx_lora_packet_params(lr20xx_radio_lora_pkt_params_t *sx_p, const sid_pal_radio_lora_packet_params_t *rd_p)
{
	sx_p->preamble_len_in_symb = rd_p->preamble_length;

	_Static_assert(LR20XX_RADIO_LORA_PKT_EXPLICIT == SID_PAL_RADIO_LORA_HEADER_TYPE_VARIABLE_LENGTH, "Invalid convertion"); // 0
	_Static_assert(LR20XX_RADIO_LORA_PKT_IMPLICIT == SID_PAL_RADIO_LORA_HEADER_TYPE_FIXED_LENGTH, "Invalid convertion"); // 1
	sx_p->pkt_mode = (lr20xx_radio_lora_pkt_mode_t)rd_p->header_type;
	sx_p->pld_len_in_bytes = rd_p->payload_length;

	_Static_assert(LR20XX_RADIO_LORA_CRC_DISABLED == SID_PAL_RADIO_LORA_CRC_OFF, "Invalid convertion"); // 0
	_Static_assert(LR20XX_RADIO_LORA_CRC_ENABLED == SID_PAL_RADIO_LORA_CRC_ON , "Invalid convertion"); // 1
	sx_p->crc = (lr20xx_radio_lora_crc_t)rd_p->crc_mode;

	_Static_assert(LR20XX_RADIO_LORA_IQ_STANDARD == SID_PAL_RADIO_LORA_IQ_NORMAL,	"Invalid convertion"); // 0
	_Static_assert(LR20XX_RADIO_LORA_IQ_INVERTED == SID_PAL_RADIO_LORA_IQ_INVERTED , "Invalid convertion"); // 1
	sx_p->iq = rd_p->invert_IQ;
}

static int32_t get_payload(halo_drv_semtech_ctx_t *drv_ctx, uint8_t *buffer, uint8_t *size, uint8_t max_size)
{
	int32_t err;
	uint16_t rx_len;
	if (lr20xx_radio_common_get_rx_packet_length(drv_ctx, &rx_len) != LR20XX_STATUS_OK) {
		err = RADIO_ERROR_IO_ERROR;
	} else if (rx_len > max_size) {
		err = RADIO_ERROR_NOMEM;
	} else if (lr20xx_radio_fifo_read_rx(drv_ctx, buffer, rx_len) != LR20XX_STATUS_OK) {
		err = RADIO_ERROR_IO_ERROR;
	} else {
		*size = rx_len;
		err = RADIO_ERROR_NONE;
		//SID_PAL_LOG_HEXDUMP_INFO(buffer, rx_len);
	}
	return err;
}

int32_t radio_lora_process_rx_done(halo_drv_semtech_ctx_t *drv_ctx)
{
	int32_t err;
	sid_pal_radio_rx_packet_t *radio_rx_packet = drv_ctx->radio_rx_packet;

	do {

		if ((err = get_payload(drv_ctx, radio_rx_packet->rcv_payload, &radio_rx_packet->payload_len,
							 SID_PAL_RADIO_RX_PAYLOAD_MAX_SIZE)) != RADIO_ERROR_NONE) {
			break;
		}

		lr20xx_radio_lora_packet_status_t lora_pkt_status;
		if (lr20xx_radio_lora_get_packet_status(drv_ctx, &lora_pkt_status) != LR20XX_STATUS_OK) {
			err = RADIO_ERROR_IO_ERROR;
			break;
		}

		sid_pal_radio_lora_rx_packet_status_t *lora_rx_packet_status = &radio_rx_packet->lora_rx_packet_status;
		lora_rx_packet_status->rssi = lora_pkt_status.rssi_pkt_in_dbm - drv_ctx->config->lna_gain;
		lora_rx_packet_status->snr = lora_pkt_status.snr_pkt_raw;
		lora_rx_packet_status->signal_rssi = lora_pkt_status.rssi_pkt_in_dbm - drv_ctx->config->lna_gain; // or use rssi_signal_pkt_in_dbm?
		/*
		 * NOTE: By default sx126x radio chip's rssi saturates at -106 dBm (or some cases -107 dBm)
		 * After that the signal deterioration is reflected on the snr change.
		 * to make the rssi carry more significance to the upper layer consumers, we need to figure out
		 * a derived rssi value combining the rssi and snr in a meaningful way.
		 *
		 * Based on the empirical data, the formula is: <adjusted rssi = raw rssi + snr (when snr is negative)>.
		 * This adjusted value is reported and used in all the ring products.
		 */
		 if(lora_rx_packet_status->snr < 0) {
			 lora_rx_packet_status->rssi += lora_rx_packet_status->snr;
		 }

		if (lora_pkt_status.crc == LR20XX_RADIO_LORA_CRC_DISABLED)
			lora_rx_packet_status->is_crc_present = SID_PAL_RADIO_CRC_PRESENT_OFF;
		else
			lora_rx_packet_status->is_crc_present = SID_PAL_RADIO_CRC_PRESENT_ON;

	} while(0);

	return err;
}

uint32_t sid_pal_radio_lora_time_on_air(const sid_pal_radio_lora_modulation_params_t *mod_params,
								const sid_pal_radio_lora_packet_params_t *packet_params, uint8_t packet_len)
{
	uint32_t toa;
	lr20xx_radio_lora_pkt_params_t lora_packet_params;
	lr20xx_radio_lora_mod_params_t lora_mod_params;
	radio_to_lr20xx_lora_modulation_params(&lora_mod_params, mod_params);
	radio_to_lr20xx_lora_packet_params(&lora_packet_params, packet_params);
	lora_packet_params.pld_len_in_bytes = packet_len;

	return lr20xx_radio_lora_get_time_on_air_in_ms(&lora_packet_params, &lora_mod_params);
}

uint32_t sid_pal_radio_lora_get_lora_number_of_symbols(const sid_pal_radio_lora_modulation_params_t *mod_params,
											 uint32_t delay_micro_sec)
{
	uint32_t numsymbols = 0;
	if (mod_params) {
		uint32_t ts = radio_lora_symb_time[mod_params->bandwidth - 4][12 - mod_params->spreading_factor];
		numsymbols = delay_micro_sec / ts;
		if (delay_micro_sec > ts * numsymbols) {
			++numsymbols;
		}
	}
	return numsymbols;
}

/**
 * @brief Calculates the lora symbol timeout in us.
 *
 * In the case of an error, 0 is returned.
 *
 * @param[in] mod_params Current modulation parameters that phy uses. If null, zero will be returned.
 * @param[in] number_of_symbol Input number of symbol .
 * @return lora symbol timeout in us
 *
 */
uint32_t sid_pal_radio_get_lora_symbol_timeout_us(sid_pal_radio_lora_modulation_params_t *mod_params, uint8_t number_of_symbol)
{
	if (mod_params) {
		return radio_lora_symb_time[mod_params->bandwidth - 4][12 - mod_params->spreading_factor] * number_of_symbol;
	}
	return 0;
}

uint32_t sid_pal_radio_get_lora_rx_done_delay(const sid_pal_radio_lora_modulation_params_t* mod_params,
											const sid_pal_radio_lora_packet_params_t* pkt_params)
{
	SID_HAL_LOG_WARNING("TODO sid_pal_radio_get_lora_rx_done_delay");
	return 0;
}

uint32_t sid_pal_radio_get_lora_tx_process_delay(void)
{
	return SX126X_TX_PROCESS_DELAY_US;
}

uint32_t sid_pal_radio_get_lora_rx_process_delay(void)
{
	return SX126X_RX_PROCESS_DELAY_US;
}

int32_t sid_pal_radio_set_lora_symbol_timeout(uint8_t num_of_symbols)
{
	if (lr20xx_radio_lora_configure_timeout_by_number_of_symbols(lr20xx_get_drv_ctx(), num_of_symbols) != LR20XX_STATUS_OK) {
		return RADIO_ERROR_HARDWARE_ERROR;
	}
	return RADIO_ERROR_NONE;
}

int32_t sid_pal_radio_set_lora_packet_params(const sid_pal_radio_lora_packet_params_t *packet_params)
{
	lr20xx_radio_lora_pkt_params_t lora_packet_params;
	radio_to_lr20xx_lora_packet_params(&lora_packet_params, packet_params);
	if (lr20xx_radio_lora_set_packet_params(lr20xx_get_drv_ctx(), &lora_packet_params) != LR20XX_STATUS_OK) {
		return RADIO_ERROR_HARDWARE_ERROR;
	}

	return RADIO_ERROR_NONE;
}

int32_t sid_pal_radio_set_lora_sync_word(uint16_t sync_word)
{
	uint8_t syncword;
	if (sync_word == 0x1424) {
		syncword = 0x12;
	} else {
		syncword = 0x34;
	}

	if (lr20xx_radio_lora_set_syncword(lr20xx_get_drv_ctx(), syncword) != LR20XX_STATUS_OK) {
		return RADIO_ERROR_HARDWARE_ERROR;
	}
	return RADIO_ERROR_NONE;
}

int32_t sid_pal_radio_set_lora_modulation_params(const sid_pal_radio_lora_modulation_params_t *mod_params)
{
	lr20xx_radio_lora_mod_params_t lora_mod_params;
	
	radio_to_lr20xx_lora_modulation_params(&lora_mod_params, mod_params);
	if (lr20xx_radio_lora_set_modulation_params(lr20xx_get_drv_ctx(), &lora_mod_params) != LR20XX_STATUS_OK) {
		return RADIO_ERROR_HARDWARE_ERROR;
	}

	return RADIO_ERROR_NONE;
}

/* used only by older MAC?
sid_pal_radio_data_rate_t
sid_pal_radio_lora_mod_params_to_data_rate(const sid_pal_radio_lora_modulation_params_t *mod_params)
{
    if (SID_PAL_RADIO_LORA_SF7 == mod_params->spreading_factor
        && SID_PAL_RADIO_LORA_BW_500KHZ == mod_params->bandwidth
        && SID_PAL_RADIO_LORA_CODING_RATE_4_6 == mod_params->coding_rate) {
        return SID_PAL_RADIO_DATA_RATE_22KBPS;
    }
    if (SID_PAL_RADIO_LORA_SF8 == mod_params->spreading_factor
        && SID_PAL_RADIO_LORA_BW_500KHZ == mod_params->bandwidth
        && SID_PAL_RADIO_LORA_CODING_RATE_4_5_LI == mod_params->coding_rate) {
        return SID_PAL_RADIO_DATA_RATE_12_5KBPS;
    }
    if (SID_PAL_RADIO_LORA_SF11 == mod_params->spreading_factor
        && SID_PAL_RADIO_LORA_BW_500KHZ == mod_params->bandwidth
        && ((SID_PAL_RADIO_LORA_CODING_RATE_4_5 == mod_params->coding_rate) || (SID_PAL_RADIO_LORA_CODING_RATE_4_5_LI == mod_params->coding_rate))) {
        return SID_PAL_RADIO_DATA_RATE_2KBPS;
    }

    return SID_PAL_RADIO_DATA_RATE_INVALID;
}*/

/* 
typedef struct sx126x_lora_cad_param_s
{
    sx126x_lora_cad_symbs_t      cad_symb_nb;    //!< CAD number of symbols
    uint8_t                      cad_det_peak;   //!< CAD peak detection
    uint8_t                      cad_det_min;    //!< CAD minimum detection
    sx126x_lora_cad_exit_modes_t cad_exit_mode;  //!< CAD exit mode
    uint32_t                     cad_timeout;    //!< CAD timeout value
} sx126x_lora_cad_params_t;

typedef struct lr20xx_radio_lora_cad_params_s
{
    uint8_t cad_symb_nb;  //!< Number of symbols to search for CAD operation
    uint8_t pnr_delta;  //!< Peak to Noise Ration: if set to 0 then the exact number of requested symbols @p cad_symb_nb
                        //!< is used to determine the activity detection. Non-zero value activate best-effort CAD.
                        //!< Possible values in [0:15]. Recommended value for best-effort CAD is 8.
    lr20xx_radio_lora_cad_exit_mode_t cad_exit_mode;  //!< Action taken automatically at the end of CAD operation
    uint32_t cad_timeout_in_pll_step;  //!< Timeout in PLL steps used while in exit mode, if applicable. Max value is
                                       //!< 0x00FFFFFF PLL steps
    uint8_t cad_detect_peak;  //!< Ratio for CAD between correlator peak and average to identify a peak as a detection
                              //!< (default: 0x32)
} lr20xx_radio_lora_cad_params_t;

typedef struct sid_pal_radio_lora_cad_params {
    uint8_t cad_symbol_num;
    uint8_t cad_detect_peak;
    uint8_t cad_detect_min;
    uint8_t cad_exit_mode;
    uint32_t cad_timeout;
} sid_pal_radio_lora_cad_params_t;
 */

int32_t sid_pal_radio_set_lora_cad_params(const sid_pal_radio_lora_cad_params_t *cad_params)
{
	halo_drv_semtech_ctx_t *drv = lr20xx_get_drv_ctx();
    lr20xx_radio_lora_cad_params_t lora_cad_params;

	/* TODO:
	 * 1) convert cad_symbol_num to timeout in 32MHz step.  use  cad_params->cad_timeout ?
	 * 1a) or timeout is in 32Khz step for tx_rx_timeout *
	 * 2) dirive YYY from cad_detect_peak and cad_detect_min */
    /*lora_cad_params.cad_symb_nb = (sx126x_lora_cad_symbs_t)cad_params->cad_symbol_num;
    lora_cad_params.cad_det_peak = cad_params->cad_detect_peak;
    lora_cad_params.cad_det_min = cad_params->cad_detect_min;*/
	/*yyy SID_PAL_LOG_ERROR("TODO cad_params num:%u peak:%u min:%u exit:%u timeout:%u",
		cad_params->cad_symbol_num,
		cad_params->cad_detect_peak,
		cad_params->cad_detect_min,
		cad_params->cad_exit_mode,
		cad_params->cad_timeout
	);*/

	lora_cad_params.cad_symb_nb = cad_params->cad_symbol_num;
	lora_cad_params.pnr_delta = /*8*/0;
	lora_cad_params.cad_timeout_in_pll_step = cad_params->cad_timeout; // TODO ???
	lora_cad_params.cad_detect_peak = cad_params->cad_detect_peak;

    switch (cad_params->cad_exit_mode) {
        case SID_PAL_RADIO_CAD_EXIT_MODE_CS_ONLY:
            lora_cad_params.cad_exit_mode = LR20XX_RADIO_LORA_CAD_EXIT_MODE_STANDBYRC;
            break;
        case SID_PAL_RADIO_CAD_EXIT_MODE_CS_RX:
            lora_cad_params.cad_exit_mode = LR20XX_RADIO_LORA_CAD_EXIT_MODE_RX;
            break;
        case SID_PAL_RADIO_CAD_EXIT_MODE_CS_LBT:
            lora_cad_params.cad_exit_mode = LR20XX_RADIO_LORA_CAD_EXIT_MODE_TX;
            break;
        default:
            return RADIO_ERROR_INVALID_PARAMS;
    }

	drv->cad_exit_mode = cad_params->cad_exit_mode;
    //TODO convert to .tx_rx_timeout? or .timeout? -->lora_cad_params.cad_timeout = cad_params->cad_timeout;

    if (lr20xx_radio_lora_configure_cad_params(drv, &lora_cad_params) != LR20XX_STATUS_OK) {
        return RADIO_ERROR_HARDWARE_ERROR;
    }

    return RADIO_ERROR_NONE;
}
/*int32_t sid_pal_radio_lora_start_cad(void)
{
	SID_HAL_LOG_WARNING("TODO sid_pal_radio_lora_start_cad");
	return RADIO_ERROR_HARDWARE_ERROR;
}*/

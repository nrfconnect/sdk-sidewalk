
#include <lr20xx_radio.h>
#include <lr20xx_radio_fsk.h>
#include <lr20xx_radio_fifo.h>
#include <lr20xx_hal.h>
#include <lr20xx_regmem.h>
#include <sid_pal_log_ifc.h>
#include <sid_clock_ifc.h>
#include <sid_time_ops.h>
#include <sid_pal_delay_ifc.h>	

//#define SX126X_FSK_TX_PROCESS_DELAY_US 1000
//#define SX126X_FSK_RX_PROCESS_DELAY_US 1000
unsigned user_fsk_tx_process_delay_us = 1000;
unsigned user_fsk_rx_process_delay_us = 1000;

#define RADIO_FSK_BR_50KBPS                     50000
#define RADIO_FSK_BR_150KBPS                    150000
#define RADIO_FSK_BR_250KBPS                    250000

#define RADIO_FSK_FDEV_19KHZ                    19000
#define RADIO_FSK_FDEV_25KHZ                    25000
#define RADIO_FSK_FDEV_37_5KHZ                  37500
#define RADIO_FSK_FDEV_62_5KHZ                  62500

#define LR20XX_US_IN_SEC ( 1000000UL )
#define LR20XX_US_TO_SYMBOLS( time_in_us, bit_rate ) \
	( ( uint64_t )( ( uint64_t ) time_in_us * ( uint64_t ) bit_rate ) / LR20XX_US_IN_SEC )

#define LR20XX_FSK_MAX_PAYLOAD_LENGTH		255
#define MAX_PAYLOAD_LENGTH_WITH_FCS_TYPE_0	251
#define MAX_PAYLOAD_LENGTH_WITH_FCS_TYPE_1	253

int32_t radio_fsk_process_rx_done(halo_drv_semtech_ctx_t *drv_ctx, radio_fsk_rx_done_status_t *rx_done_status)
{
	uint16_t rx_len;
	sid_pal_radio_rx_packet_t *radio_rx_packet = drv_ctx->radio_rx_packet;
	sid_pal_radio_fsk_rx_packet_status_t *fsk_rx_packet_status = &radio_rx_packet->fsk_rx_packet_status;
	lr20xx_radio_fsk_packet_status_t pkt_status;
	int32_t err = RADIO_ERROR_NONE;
	uint8_t *buffer = radio_rx_packet->rcv_payload;

	do {
		if (lr20xx_radio_common_get_rx_packet_length(drv_ctx, &rx_len) != LR20XX_STATUS_OK) {
			err = RADIO_ERROR_IO_ERROR;
			*rx_done_status = RADIO_FSK_RX_DONE_STATUS_UNKNOWN_ERROR;
			break;
		}
		// rx_len is 16bit, but sid_pal_radio_rx_packet_t has 8bit payload_len
		radio_rx_packet->payload_len = rx_len;

		if (lr20xx_radio_fifo_read_rx(drv_ctx, buffer, rx_len) != LR20XX_STATUS_OK) {
			err = RADIO_ERROR_IO_ERROR;
			*rx_done_status = RADIO_FSK_RX_DONE_STATUS_UNKNOWN_ERROR;
			break;
		}
		//SID_PAL_LOG_INFO("%u rx_done hdr %02x %02x", rx_len, buffer[0], buffer[1]); // Nov18_2025 yyy test

		if (lr20xx_radio_fsk_get_packet_status(drv_ctx, &pkt_status) != LR20XX_STATUS_OK) {
			err = RADIO_ERROR_IO_ERROR;
			*rx_done_status = RADIO_FSK_RX_DONE_STATUS_UNKNOWN_ERROR;
			break;
		}

		fsk_rx_packet_status->rssi_sync = pkt_status.rssi_sync_in_dbm - drv_ctx->config->lna_gain;
		fsk_rx_packet_status->rssi_avg = pkt_status.rssi_avg_in_dbm - drv_ctx->config->lna_gain;
		fsk_rx_packet_status->snr = 0;

		*rx_done_status = RADIO_FSK_RX_DONE_STATUS_OK;
	} while(0);

	if (err != RADIO_ERROR_NONE) {
		SID_PAL_LOG_WARNING("fsk rx_done NOT ok");
	}

	return err;
}

const char *for_to_str(fsk_prepared_t p)
{
	if (p == FSK_PREPARED_FOR_NONE)
		return "NONE";
	else if (p == FSK_PREPARED_FOR_RX)
		return "RX";
	else if (p == FSK_PREPARED_FOR_TX)
		return "TX";
	else
		return "??";
}

static lr20xx_status_t radio_mp_to_lr20xx_mp(const radio_lr20xx_device_config_t *config, lr20xx_radio_fsk_mod_params_t *smtc_mp, const sid_pal_radio_fsk_modulation_params_t *sid_mp)
{
	/* is enum sid_pal_radio_fsk_header_type header_type in modulation paramters, but is also in sid_pal_radio_fsk_packet_params_t */
	smtc_mp->br			= sid_mp->bit_rate;
	smtc_mp->fdev_in_hz	= sid_mp->freq_dev;

	/* see SID_PAL_RADIO_FSK_BW_* in sid_pal_radio_fsk_defs.h */
	switch (sid_mp->bandwidth) {
		case SID_PAL_RADIO_FSK_BW_100KHZ: smtc_mp->bw = LR20XX_RADIO_FSK_COMMON_RX_BW_96_000_HZ; break;
		case SID_PAL_RADIO_FSK_BW_117KHZ: smtc_mp->bw = LR20XX_RADIO_FSK_COMMON_RX_BW_111_000_HZ; break;
		case SID_PAL_RADIO_FSK_BW_150KHZ: // both 125KHz and 250KHz are same in sid_pal_radio_fsk_defs.h
			smtc_mp->bw = config->fsk_rx_bw_for_150KHz;
			break;
		case SID_PAL_RADIO_FSK_BW_250KHZ: smtc_mp->bw = LR20XX_RADIO_FSK_COMMON_RX_BW_238_000_HZ; break;
		case SID_PAL_RADIO_FSK_BW_500KHZ: smtc_mp->bw = LR20XX_RADIO_FSK_COMMON_RX_BW_476_000_HZ; break;
		default:
			SID_PAL_LOG_ERROR("unknown SID_PAL_RADIO_FSK_BW_*: %02x", sid_mp->bandwidth);
			return LR20XX_STATUS_ERROR;
	}

	switch (sid_mp->mod_shaping) {
		case SID_PAL_RADIO_FSK_MOD_SHAPING_OFF: smtc_mp->pulse_shape = LR20XX_RADIO_FSK_PULSE_SHAPE_DISABLED; break;
		case SID_PAL_RADIO_FSK_MOD_SHAPING_G_BT_03: smtc_mp->pulse_shape = LR20XX_RADIO_FSK_PULSE_SHAPE_GAUSSIAN_BT_0_3; break;
		case SID_PAL_RADIO_FSK_MOD_SHAPING_G_BT_05: smtc_mp->pulse_shape = LR20XX_RADIO_FSK_PULSE_SHAPE_GAUSSIAN_BT_0_5; break;
		case SID_PAL_RADIO_FSK_MOD_SHAPING_G_BT_07: smtc_mp->pulse_shape = LR20XX_RADIO_FSK_PULSE_SHAPE_GAUSSIAN_BT_0_7; break;
		case SID_PAL_RADIO_FSK_MOD_SHAPING_G_BT_1: smtc_mp->pulse_shape = LR20XX_RADIO_FSK_PULSE_SHAPE_GAUSSIAN_BT_1_0; break;
		default:
			SID_PAL_LOG_ERROR("unknown SID_PAL_RADIO_FSK_MOD_SHAPING_*: %02x", sid_mp->mod_shaping);
			return LR20XX_STATUS_ERROR;
	}

	return LR20XX_STATUS_OK;
}

static lr20xx_status_t radio_pp_to_lr20xx_pp(lr20xx_radio_fsk_pkt_params_t *smtc_pp, const sid_pal_radio_fsk_packet_params_t *sid_pp)
{
	if(sid_pp->preamble_length > 1) {
		smtc_pp->pbl_length_in_bit = (sid_pp->preamble_length - 1) << 3;
		if (smtc_pp->pbl_length_in_bit >= 2000)
			smtc_pp->long_preamble_enabled = true;
	} else {
		smtc_pp->pbl_length_in_bit = 0;
	}

	switch (sid_pp->preamble_min_detect) {
		case SID_PAL_RADIO_FSK_PREAMBLE_DETECTOR_OFF: smtc_pp->preamble_detector = LR20XX_RADIO_FSK_PREAMBLE_DETECTOR_DISABLED; break;
		case SID_PAL_RADIO_FSK_PREAMBLE_DETECTOR_08_BITS: smtc_pp->preamble_detector = LR20XX_RADIO_FSK_PREAMBLE_DETECTOR_8_BITS; break;
		case SID_PAL_RADIO_FSK_PREAMBLE_DETECTOR_16_BITS: smtc_pp->preamble_detector = LR20XX_RADIO_FSK_PREAMBLE_DETECTOR_16_BITS; break;
		case SID_PAL_RADIO_FSK_PREAMBLE_DETECTOR_24_BITS: smtc_pp->preamble_detector = LR20XX_RADIO_FSK_PREAMBLE_DETECTOR_24_BITS; break;
		case SID_PAL_RADIO_FSK_PREAMBLE_DETECTOR_32_BITS: smtc_pp->preamble_detector = LR20XX_RADIO_FSK_PREAMBLE_DETECTOR_32_BITS; break;
		default:
			SID_PAL_LOG_ERROR("unknown preamble_min_detect 0x%02x", sid_pp->preamble_min_detect);
			return LR20XX_STATUS_ERROR;
	}

	_Static_assert(LR20XX_RADIO_FSK_ADDRESS_FILTERING_DISABLED			== SID_PAL_RADIO_FSK_ADDRESSCOMP_FILT_OFF, "Invalid convertion"); // 0x00 ok
	_Static_assert(LR20XX_RADIO_FSK_ADDRESS_FILTERING_NODE				== SID_PAL_RADIO_FSK_ADDRESSCOMP_FILT_NODE, "Invalid convertion"); // 0x01 ok
	_Static_assert(LR20XX_RADIO_FSK_ADDRESS_FILTERING_NODE_BROADCAST	== SID_PAL_RADIO_FSK_ADDRESSCOMP_FILT_NODE_BROAD, "Invalid convertion"); // 0x02 ok
	smtc_pp->address_filtering = (lr20xx_radio_fsk_address_filtering_t)sid_pp->addr_comp;

	if (sid_pp->header_type == SID_PAL_RADIO_FSK_RADIO_PACKET_FIXED_LENGTH) {
		smtc_pp->header_mode = LR20XX_RADIO_FSK_HEADER_IMPLICIT;
	} else {
		smtc_pp->header_mode = LR20XX_RADIO_FSK_HEADER_16BITS;
	}

	// smtc payload_length is uint16_t, sidewalk payload_length is uint8_t
	smtc_pp->payload_length = sid_pp->payload_length;

	switch (sid_pp->crc_type) {
		case SID_PAL_RADIO_FSK_CRC_OFF: smtc_pp->crc = LR20XX_RADIO_FSK_CRC_OFF; break;
		case SID_PAL_RADIO_FSK_CRC_1_BYTES: smtc_pp->crc = LR20XX_RADIO_FSK_CRC_1_BYTE; break;
		case SID_PAL_RADIO_FSK_CRC_2_BYTES: smtc_pp->crc = LR20XX_RADIO_FSK_CRC_2_BYTES; break;
		case SID_PAL_RADIO_FSK_CRC_1_BYTES_INV: smtc_pp->crc = LR20XX_RADIO_FSK_CRC_1_BYTE_INVERTED; break;
		case SID_PAL_RADIO_FSK_CRC_2_BYTES_INV: smtc_pp->crc = LR20XX_RADIO_FSK_CRC_2_BYTES_INVERTED; break;
		default:
			SID_PAL_LOG_ERROR("unknown sid crc %02x", sid_pp->crc_type);
			return LR20XX_STATUS_ERROR;
	}

	_Static_assert(LR20XX_RADIO_FSK_WHITENING_OFF	== SID_PAL_RADIO_FSK_DC_FREE_OFF,		"Invalid convertion");
	_Static_assert(LR20XX_RADIO_FSK_WHITENING_ON	== SID_PAL_RADIO_FSK_DC_FREEWHITENING, "Invalid convertion");
	smtc_pp->whitening = (lr20xx_radio_fsk_whitening_t)sid_pp->radio_whitening_mode;

	return LR20XX_STATUS_OK;
}

int32_t sid_pal_radio_set_fsk_whitening_seed(uint16_t seed)
{
	halo_drv_semtech_ctx_t *drv = lr20xx_get_drv_ctx();
	drv->sid_whitening_seed = seed;
	return RADIO_ERROR_NONE;
}

int32_t sid_pal_radio_set_fsk_sync_word(const uint8_t *sync_word, uint8_t sync_word_length)
{
	int cmp;
	halo_drv_semtech_ctx_t *drv = lr20xx_get_drv_ctx();
	cmp = memcmp(sync_word, drv->applied_params.syncword, SID_PAL_RADIO_FSK_SYNC_WORD_LENGTH);
	if ((cmp == 0) && (sync_word_length == drv->applied_params.syncword_nbits)) {
		return RADIO_ERROR_NONE;	/* sync word already in the radio chip */
	}

	if (lr20xx_radio_fsk_set_syncword(drv, sync_word, sync_word_length, LR20XX_RADIO_FSK_SYNCWORD_MSBF)
		!= LR20XX_STATUS_OK) {
		return RADIO_ERROR_HARDWARE_ERROR;
	}

	drv->applied_params.syncword_nbits = sync_word_length;
	memcpy(drv->applied_params.syncword, sync_word, SID_PAL_RADIO_FSK_SYNC_WORD_LENGTH);

	return RADIO_ERROR_NONE;
}

int32_t sid_pal_radio_set_fsk_modulation_params(const sid_pal_radio_fsk_modulation_params_t *mod_params)
{
	halo_drv_semtech_ctx_t *drv = lr20xx_get_drv_ctx();
	if (mod_params == NULL) {
		return RADIO_ERROR_INVALID_PARAMS;
	}
	if (memcmp(&drv->applied_params.mod_params, mod_params, sizeof(sid_pal_radio_fsk_modulation_params_t)) == 0)
		return RADIO_ERROR_NONE; // dont send the same again

	lr20xx_radio_fsk_mod_params_t lr_mp;
	if (radio_mp_to_lr20xx_mp(drv->config, &lr_mp, mod_params) != LR20XX_STATUS_OK) {
		SID_PAL_LOG_ERROR("set_mp conv fail");
		return RADIO_ERROR_INVALID_PARAMS;
	}

	if (lr20xx_radio_fsk_set_modulation_params(drv, &lr_mp) != LR20XX_STATUS_OK) {
		return RADIO_ERROR_HARDWARE_ERROR;
	}
	memcpy(&drv->applied_params.mod_params, mod_params, sizeof(sid_pal_radio_fsk_modulation_params_t));

	return RADIO_ERROR_NONE;
}

int32_t sid_pal_radio_prepare_fsk_for_tx(sid_pal_radio_fsk_pkt_cfg_t *tx_pkt_cfg)
{
	int32_t err = RADIO_ERROR_INVALID_PARAMS;

	do {
		int cmp;
		halo_drv_semtech_ctx_t *drv;
		if (tx_pkt_cfg == NULL || tx_pkt_cfg->phy_hdr == NULL || tx_pkt_cfg->packet_params == NULL || tx_pkt_cfg->sync_word == NULL) {
			break;
		}

		sid_pal_radio_fsk_packet_params_t *sid_pp = tx_pkt_cfg->packet_params;
		if (sid_pp->payload_length == 0 || sid_pp->preamble_length == 0) {
			break;
		}

		sid_pal_radio_fsk_phy_hdr_t *phr = tx_pkt_cfg->phy_hdr;
		if (((phr->fcs_type == RADIO_FSK_FCS_TYPE_0) &&
				(sid_pp->payload_length > MAX_PAYLOAD_LENGTH_WITH_FCS_TYPE_0)) ||
			((phr->fcs_type == RADIO_FSK_FCS_TYPE_1) &&
				(sid_pp->payload_length > MAX_PAYLOAD_LENGTH_WITH_FCS_TYPE_1)))
		{
			SID_PAL_LOG_ERROR("payload_length to large %u", sid_pp->payload_length);
			break;
		}

		drv = lr20xx_get_drv_ctx();

		sid_pp->sync_word_length = 24; // passed as nb_bits to lr20xx_radio_fsk_set_syncword()
		tx_pkt_cfg->sync_word[5] = 0x55;
		tx_pkt_cfg->sync_word[6] = phr->is_fec_enabled ? 0x6F : 0x90;
		tx_pkt_cfg->sync_word[7] = 0x4E;
		cmp = memcmp(tx_pkt_cfg->sync_word, drv->applied_params.syncword, SID_PAL_RADIO_FSK_SYNC_WORD_LENGTH);
		if ((cmp != 0) || (sid_pp->sync_word_length != drv->applied_params.syncword_nbits)) {
			if (lr20xx_radio_fsk_set_syncword(drv, tx_pkt_cfg->sync_word, sid_pp->sync_word_length, LR20XX_RADIO_FSK_SYNCWORD_MSBF) != LR20XX_STATUS_OK)
			{
				SID_PAL_LOG_ERROR("set_syncword fail");
				break;
			} else {
				drv->applied_params.syncword_nbits = sid_pp->sync_word_length;
				memcpy(drv->applied_params.syncword, tx_pkt_cfg->sync_word, SID_PAL_RADIO_FSK_SYNC_WORD_LENGTH);
			}
		}

		drv->fsk_adv.phy_header[0] = 0;
		if (phr->fcs_type == RADIO_FSK_FCS_TYPE_0) {
			/* 32bit CRC */
			drv->fsk_adv.crc_cfg.length = LR20XX_RADIO_ADVANCED_CRC_LENGTH_4_BYTES;
			drv->fsk_adv.crc_cfg.polynomial = 0x4704DD7B;
			drv->fsk_adv.crc_cfg.init = 0xFFFFFFFF;
			drv->fsk_adv.phy_header[0] &= ~0x10;
			SID_PAL_LOG_WARNING("32bit TX CRC");
		} else if (phr->fcs_type == RADIO_FSK_FCS_TYPE_1) {
			/* 16bit CRC */
			drv->fsk_adv.crc_cfg.length = LR20XX_RADIO_ADVANCED_CRC_LENGTH_2_BYTES;
			drv->fsk_adv.crc_cfg.polynomial = 0x1021;
			drv->fsk_adv.crc_cfg.init = 0;	// or 0x1D0F
			drv->fsk_adv.phy_header[0] |= 0x10;
		} else {
			SID_PAL_LOG_ERROR("unknown fcs type %u", phr->fcs_type);
			err = RADIO_ERROR_NOT_SUPPORTED;
			break;
		}
		drv->fsk_adv.crc_cfg.crc							= LR20XX_RADIO_ADVANCED_CRC_MAIN;
		drv->fsk_adv.crc_cfg.is_crc_skipped_from_rx_bit_stream = true;
		drv->fsk_adv.crc_cfg.is_crc_inverted				= false;
		drv->fsk_adv.crc_cfg.bit_order						 = LR20XX_RADIO_ADVANCED_BIT_ORDER_MSBF;
		drv->fsk_adv.crc_cfg.field							 = LR20XX_RADIO_ADVANCED_CRC_FIELD_PAYLOAD;


		sid_pp->addr_comp		= SID_PAL_RADIO_FSK_ADDRESSCOMP_FILT_OFF;
		sid_pp->header_type		= SID_PAL_RADIO_FSK_RADIO_PACKET_FIXED_LENGTH;
		//already set: sid_pp->payload_length
		sid_pp->crc_type			 = SID_PAL_RADIO_FSK_CRC_OFF; // advanced command configs CRC
		sid_pp->radio_whitening_mode = SID_PAL_RADIO_FSK_DC_FREE_OFF; // advanced command configs whitening

		if (phr->is_data_whitening_enabled == true) {
			drv->fsk_adv.enable_whitening = true;
			drv->fsk_adv.phy_header[0] |= 0x08;
		} else {
			drv->fsk_adv.enable_whitening = false;
			SID_PAL_LOG_WARNING("TX white OFF");
		}

		// length in phy header also has CRC length
		drv->fsk_adv.phy_header[1] = sid_pp->payload_length + (drv->fsk_adv.crc_cfg.length + 1);

		err = RADIO_ERROR_NONE;
		drv->fsk_prepared._for = FSK_PREPARED_FOR_TX; // sid_pal_radio_prepare_fsk_for_tx()
		drv->fsk_prepared.applied = false;
	} while (0);

	return err;
}


int32_t sid_pal_radio_prepare_fsk_for_rx(sid_pal_radio_fsk_pkt_cfg_t *rx_pkt_cfg)
{
	int32_t err = RADIO_ERROR_INVALID_PARAMS;

	do {
		halo_drv_semtech_ctx_t *drv = lr20xx_get_drv_ctx();
		if (rx_pkt_cfg == NULL) {
			break;
		}

		if (rx_pkt_cfg->phy_hdr == NULL || rx_pkt_cfg->packet_params == NULL ||
			rx_pkt_cfg->sync_word == NULL) {
			break;
		}

		sid_pal_radio_fsk_packet_params_t *sid_pp = rx_pkt_cfg->packet_params;
		sid_pal_radio_fsk_phy_hdr_t	*phr = rx_pkt_cfg->phy_hdr;

		sid_pp->preamble_min_detect	= SID_PAL_RADIO_FSK_PREAMBLE_DETECTOR_24_BITS; // TODO try 32bit detector
		sid_pp->addr_comp			= SID_PAL_RADIO_FSK_ADDRESSCOMP_FILT_OFF;
		sid_pp->header_type			= SID_PAL_RADIO_FSK_RADIO_PACKET_VARIABLE_LENGTH;
		sid_pp->payload_length		= LR20XX_FSK_MAX_PAYLOAD_LENGTH;
		sid_pp->crc_type			= SID_PAL_RADIO_FSK_CRC_2_BYTES; // CRC for RX is specified in received header
		sid_pp->radio_whitening_mode= SID_PAL_RADIO_FSK_DC_FREE_OFF; // whitening for RX is specified in received header

		sid_pp->sync_word_length = 24; // passed as nb_bits to lr20xx_radio_fsk_set_syncword()
		rx_pkt_cfg->sync_word[5] = 0x55;
		rx_pkt_cfg->sync_word[6] = phr->is_fec_enabled ? 0x6F : 0x90;
		rx_pkt_cfg->sync_word[7] = 0x4E;

		// whitening eanbled is in PHY header bit, but requires preparation:
		drv->fsk_adv.enable_whitening = true;

		err = RADIO_ERROR_NONE;
		drv->fsk_prepared._for = FSK_PREPARED_FOR_RX; // sid_pal_radio_prepare_fsk_for_rx()
		drv->fsk_prepared.applied = false;
	
		// prevent re-use upon next TX:
		drv->applied_params.sid_pp.payload_length = 0;
	} while(0);

	return err;
}

int32_t sid_pal_radio_set_fsk_packet_params(const sid_pal_radio_fsk_packet_params_t *sid_pp)
{
	struct sid_timespec now;
	halo_drv_semtech_ctx_t *drv = lr20xx_get_drv_ctx();
	sid_clock_now(SID_CLOCK_SOURCE_UPTIME, &now, NULL);

	if (sid_pp == NULL) {
		return RADIO_ERROR_INVALID_PARAMS;
	}

	if (drv->fsk_prepared._for == FSK_PREPARED_FOR_NONE) {
		/* will set packet parameters later when its known if this is for RX or TX */
		SID_PAL_LOG_WARNING("set_pp without preparation");
		return RADIO_ERROR_NONE;
	}

	if (drv->fsk_prepared._for == FSK_PREPARED_FOR_TX) {
		/* mac_v2 is double setting packet parameters for CS_LBT */
		if (drv->applied_params.phy_header[0] == drv->fsk_adv.phy_header[0] && 
			drv->applied_params.phy_header[1] == drv->fsk_adv.phy_header[1] &&
			memcmp(&drv->applied_params.sid_pp, sid_pp, sizeof(sid_pal_radio_fsk_packet_params_t)) == 0)
		{
			return RADIO_ERROR_NONE;
		}
	}

	lr20xx_radio_fsk_pkt_params_t lr_pp = {0};
	if (radio_pp_to_lr20xx_pp(&lr_pp, sid_pp) != LR20XX_STATUS_OK) {
		SID_PAL_LOG_ERROR("pp_conv fail FOR_%s", for_to_str(drv->fsk_prepared._for));
		return RADIO_ERROR_INVALID_PARAMS;
	}

	if (drv->last.stat.bits.chip_mode != LR20XX_SYSTEM_CHIP_MODE_STBY_RC && drv->last.stat.bits.chip_mode != LR20XX_SYSTEM_CHIP_MODE_STBY_XOSC) {
		/* likely due to preamble detection without ensuing packet reception */
		SID_PAL_LOG_WARNING("set_pp for %s in mode %s", for_to_str(drv->fsk_prepared._for), chip_mode_to_str(drv->last.stat.bits.chip_mode));
		if (lr20xx_system_set_standby_mode(drv, LR20XX_SYSTEM_STANDBY_MODE_XOSC) != LR20XX_STATUS_OK) {
			SID_PAL_LOG_ERROR("set_standby fail");
			return RADIO_ERROR_HARDWARE_ERROR;
		}
		drv->radio_state = SID_PAL_RADIO_STANDBY;
	}

	if (lr20xx_radio_fsk_set_packet_params(drv, &lr_pp) != LR20XX_STATUS_OK) {
		SID_PAL_LOG_ERROR("set_pp fail");
		return RADIO_ERROR_HARDWARE_ERROR;
	}
	if (drv->last.stat.bits.chip_mode != LR20XX_SYSTEM_CHIP_MODE_STBY_RC && drv->last.stat.bits.chip_mode != LR20XX_SYSTEM_CHIP_MODE_STBY_XOSC) {
		SID_PAL_LOG_ERROR("fail, setting_packet_params in %s", chip_mode_to_str(drv->last.stat.bits.chip_mode));
		
		return RADIO_ERROR_INVALID_PARAMS;
	}

	if (drv->fsk_prepared._for == FSK_PREPARED_FOR_RX)
	{ // ieee_802_15_4:
		/* dut.set_advanced_header(rx_check_max = 1, rx_skip = 1, from_reg = 1, bit_order=1, fec=0, nb_bits=16, val=0,
							pld_len_pos=5, pld_len_nb_bits=11, pld_len_incl_hdr=0, pld_len_incl_crc=1, ble_channel=0,
							crc_sel_pos=3, crc_sel_en=1, whit_sel_pos=4, whit_sel_en=1) */
		const uint8_t command_802_15_4_header[] = { 0x02, 0x34,
			/* 2 */ 0xf0, // rx_check_max(7), rx_skip(6), from_reg(5) for TX, bit_order(4) 1=MSB_first, no FEC (3:0)
			/* 3 */ 0x10, // nb_bits(7:0) : header length in bits
			/* 4 */ 0x00, // header used for tx (31:24)
			/* 5 */ 0x00, // header used for tx (23:16)
			/* 6 */ 0x00, // header used for tx (15:8)
			/* 7 */ LR20XX_FSK_MAX_PAYLOAD_LENGTH, // header used for tx (7:0)
			/* 8 */ 0x05, // pld_len_pos(7:0) : Position of the payload length fields inside the header.
			/* 9 */ 0xB4, // pld_len_nb_bits(3:0), pld_len_incl_hdr, pld_len_incl_crc, ble_channel(1:0)
			/* 10*/ 0x07, // crc_sel_pos(6:0), crc_sel_en
			/* 11*/ 1 | (4 << 1) // white_sel_pos(6:0), white_sel_en
					// white_sel_pos is bit 3 of first byte of PHY header
		};
		lr20xx_hal_write( drv, &command_802_15_4_header[0], 2, &command_802_15_4_header[2],
						sizeof( command_802_15_4_header ) - 2 );
		drv->applied_params.phy_header[0] = 0;
		drv->applied_params.phy_header[1] = LR20XX_FSK_MAX_PAYLOAD_LENGTH;

		//dut.set_advanced_crc(crc_alt=1,rx_skip=1,inv=0,bit_order=1,enable=1,len=1,polynom=0x1021, init=0x0000)
		const lr20xx_radio_advanced_crc_cfg_t alt_crc_cfg = {
			.crc							= LR20XX_RADIO_ADVANCED_CRC_ALT, // _ALT is 1
			.is_crc_skipped_from_rx_bit_stream = true,
			.is_crc_inverted				= false,
			.bit_order						 = LR20XX_RADIO_ADVANCED_BIT_ORDER_MSBF,
			.field							 = LR20XX_RADIO_ADVANCED_CRC_FIELD_PAYLOAD,
			.length							= LR20XX_RADIO_ADVANCED_CRC_LENGTH_2_BYTES, // _LENGTH_2_BYTES is 1
			.polynomial						= 0x1021,
			.init							= 0 // or 0x1D0F
		};
		lr20xx_radio_advanced_set_crc( drv, &alt_crc_cfg );

		//dut.set_advanced_crc(crc_alt=0,rx_skip=1,inv=0,bit_order=1,enable=1,len=3,polynom=0x4704DD7B, init=0xFFFFFFFF )
		const lr20xx_radio_advanced_crc_cfg_t main_crc_cfg = {
			.crc = LR20XX_RADIO_ADVANCED_CRC_MAIN, // _MAIN is 0
			.is_crc_skipped_from_rx_bit_stream = true,
			.is_crc_inverted					= false,
			.bit_order = LR20XX_RADIO_ADVANCED_BIT_ORDER_MSBF, // _LSBF is 0, _MSBF is 1
			.field	= LR20XX_RADIO_ADVANCED_CRC_FIELD_PAYLOAD, // enable? _FIELD_PAYLOAD is 1
			.length	 = LR20XX_RADIO_ADVANCED_CRC_LENGTH_4_BYTES, // _LENGTH_4_BYTES is 3 (_LENGTH_2_BYTES is 1)
			.polynomial = 0x4704DD7B,
			.init		= 0xFFFFFFFF
		};
		lr20xx_radio_advanced_set_crc( drv, &main_crc_cfg );

	} else if (drv->fsk_prepared._for == FSK_PREPARED_FOR_TX) {
		/* whitening enable and FCS_TYPE are in phy_header[0] */

		const uint8_t command_802_15_4_header[] = { 0x02, 0x34,
			/* 2 */ 0xf0, // rx_check_max(7), rx_skip(6), from_reg(5) for TX, bit_order(4) 1=MSB_first, no FEC (3:0)
			/* 3 */ 0x10, // nb_bits(7:0) : header length in bits
			/* 4 */ 0x00, // header used for tx (31:24)
			/* 5 */ 0x00, // header used for tx (23:16)
			/* 6 */ drv->fsk_adv.phy_header[0], // header used for tx (15:8)
			/* 7 */ drv->fsk_adv.phy_header[1], // header used for tx (7:0)
			/* 8 */ 0x05, // pld_len_pos(7:0) : Position of the payload length fields inside the header.
			/* 9 */ 0xB4, // pld_len_nb_bits(3:0), pld_len_incl_hdr, pld_len_incl_crc, ble_channel(1:0)
			/* 10*/ 0x07, // crc_sel_pos(6:0), crc_sel_en
			/* 11*/ 1 | (4 << 1) // white_sel_pos(6:0), white_sel_en
				// white_sel_pos is bit 3 of first byte of PHY header
		};
		lr20xx_hal_write( drv, &command_802_15_4_header[0], 2, &command_802_15_4_header[2],
						sizeof( command_802_15_4_header ) - 2 );
		lr20xx_radio_advanced_set_crc(drv, &drv->fsk_adv.crc_cfg);

		drv->applied_params.phy_header[0] = drv->fsk_adv.phy_header[0];
		drv->applied_params.phy_header[1] = drv->fsk_adv.phy_header[1];
		memcpy(&drv->applied_params.sid_pp, sid_pp, sizeof(sid_pal_radio_fsk_packet_params_t));
	}

	if (drv->fsk_adv.enable_whitening) {
		//dut.set_advanced_whitening(position=2, enable=1, bit_idx=0, init=0x1fe, polynom=0x108)
		lr20xx_radio_advanced_whitening_cfg_t white_cfg = {
			// lr20xx_radio_advanced_whitening_step_t step;
			.step = LR20XX_RADIO_ADVANCED_WHITENING_STEP_AFTER_ENCODING, // afterEnc=2
			//lr20xx_radio_advanced_whitening_field_t
			.field = LR20XX_RADIO_ADVANCED_WHITENING_FIELD_PAYLOAD, // FIELD_PAYLOAD=1
			.lfsr_bit_index = 0, // uint8_t
			.init = 0x1fe, // uint16_t
			.polynomial = 0x108, // uint16_t
		};
		lr20xx_radio_advanced_set_whitening( drv, &white_cfg );
	}

	drv->fsk_prepared.applied = true;

	return RADIO_ERROR_NONE;
}

uint32_t sid_pal_radio_fsk_get_fsk_number_of_symbols(const sid_pal_radio_fsk_modulation_params_t *mod_params,
											 uint32_t delay_micro_secs)
{
	uint32_t num_symb = LR20XX_US_TO_SYMBOLS(delay_micro_secs, mod_params->bit_rate);
	return num_symb;
}


uint32_t sid_pal_radio_fsk_time_on_air(const sid_pal_radio_fsk_modulation_params_t *mod_params,
							const sid_pal_radio_fsk_packet_params_t *packet_params,
							uint8_t packetLen)
{
	const halo_drv_semtech_ctx_t *drv = lr20xx_get_drv_ctx();
	if (mod_params == NULL || packet_params == NULL) {
		return 0;
	}

	lr20xx_radio_fsk_pkt_params_t fsk_pp;
	lr20xx_radio_fsk_mod_params_t fsk_mp;

	if (radio_mp_to_lr20xx_mp(drv->config, &fsk_mp, mod_params) != LR20XX_STATUS_OK) {
		SID_PAL_LOG_ERROR("toa mp conv fail");
		return 0;
	}

	if (radio_pp_to_lr20xx_pp(&fsk_pp, packet_params) != LR20XX_STATUS_OK) {
		return 0;
	}
	fsk_pp.payload_length = packetLen;

	return lr20xx_radio_fsk_get_time_on_air_in_ms(&fsk_pp, &fsk_mp, packet_params->sync_word_length);
}

sid_pal_radio_data_rate_t sid_pal_radio_fsk_mod_params_to_data_rate(const sid_pal_radio_fsk_modulation_params_t *mp)
{
    uint8_t data_rate = SID_PAL_RADIO_DATA_RATE_INVALID;

    /* The modulation params are not yet finalized and is tracked in JIRA-5059.
     * These changes here will unblock the testing for GEN2 lights.
     */
    if (mp->bit_rate == RADIO_FSK_BR_50KBPS && mp->freq_dev == RADIO_FSK_FDEV_25KHZ /*&&
        mp->bandwidth == (uint8_t)SX126X_GFSK_BW_156200*/) {
        data_rate =  SID_PAL_RADIO_DATA_RATE_50KBPS;
    } else if (mp->bit_rate == RADIO_FSK_BR_150KBPS && mp->freq_dev == RADIO_FSK_FDEV_37_5KHZ /*&&
               mp->bandwidth == (uint8_t)SX126X_GFSK_BW_312000*/) {
        data_rate = SID_PAL_RADIO_DATA_RATE_150KBPS;
    } else if (mp->bit_rate == RADIO_FSK_BR_250KBPS && mp->freq_dev == RADIO_FSK_FDEV_62_5KHZ /*&&
               mp->bandwidth == (uint8_t)SX126X_GFSK_BW_467000*/) {
        data_rate = SID_PAL_RADIO_DATA_RATE_250KBPS;
    }

    return data_rate;
}

#if 0
sid_pal_radio_data_rate_t sid_pal_radio_fsk_mod_params_to_data_rate(const sid_pal_radio_fsk_modulation_params_t *mp)
{
	SID_PAL_LOG_ERROR("TODO sid_pal_radio_fsk_mod_params_to_data_rate");
	// at projects/sid/sal/common/public/sid_pal_ifc/radio/sid_pal_radio_ifc.h
	return SID_PAL_RADIO_DATA_RATE_INVALID;
}

int32_t sid_pal_radio_fsk_data_rate_to_mod_params(sid_pal_radio_fsk_modulation_params_t *mod_params,
										sid_pal_radio_data_rate_t data_rate)
{
	/* TODO ? used in mac_v2 ? */
	SID_PAL_LOG_ERROR("TODO sid_pal_radio_fsk_data_rate_to_mod_params");
	return RADIO_ERROR_INVALID_PARAMS;
}
#endif /* #if 0 */

uint32_t sid_pal_radio_get_fsk_tx_process_delay(void)
{
	return user_fsk_tx_process_delay_us;
	//return SX126X_FSK_TX_PROCESS_DELAY_US;
}

uint32_t sid_pal_radio_get_fsk_rx_process_delay(void)
{
	return user_fsk_rx_process_delay_us;
	//return SX126X_FSK_RX_PROCESS_DELAY_US;
}

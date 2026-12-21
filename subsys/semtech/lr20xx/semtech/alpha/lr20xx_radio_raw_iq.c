/*!
 * @file      lr20xx_radio_raw_iq.c
 *
 * @brief     Radio raw IQ driver implementation for LR20XX
 *
 * The Clear BSD License
 * Copyright Semtech Corporation 2024. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted (subject to the limitations in the disclaimer
 * below) provided that the following conditions are met:
 *     * Redistributions of source code must retain the above copyright
 *       notice, this list of conditions and the following disclaimer.
 *     * Redistributions in binary form must reproduce the above copyright
 *       notice, this list of conditions and the following disclaimer in the
 *       documentation and/or other materials provided with the distribution.
 *     * Neither the name of the Semtech corporation nor the
 *       names of its contributors may be used to endorse or promote products
 *       derived from this software without specific prior written permission.
 *
 * NO EXPRESS OR IMPLIED LICENSES TO ANY PARTY'S PATENT RIGHTS ARE GRANTED BY
 * THIS LICENSE. THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND
 * CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT
 * NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A
 * PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL SEMTECH CORPORATION BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

/*
 * -----------------------------------------------------------------------------
 * --- DEPENDENCIES ------------------------------------------------------------
 */

#include "lr20xx_radio_raw_iq.h"
#include "lr20xx_hal.h"
#include "lr20xx_radio_common.h"

/*
 * -----------------------------------------------------------------------------
 * --- PRIVATE MACROS-----------------------------------------------------------
 */

#define LR20XX_RADIO_RAW_IQ_CONFIGURE_CAPTURE_PARAMS_CMD_LENGTH ( 2 + 8 )
#define LR20XX_RADIO_RAW_IQ_CONFIGURE_TRIGGER_PARAMS_CMD_LENGTH ( 2 + 4 )
#define LR20XX_RADIO_RAW_IQ_CONFIGURE_TX_SAMPLES_CMD_LENGTH ( 2 + 7 )

#define LR20XX_RAW_IQ_PKT_TYPE ( 0x0B )

/*
 * -----------------------------------------------------------------------------
 * --- PRIVATE CONSTANTS -------------------------------------------------------
 */

/*
 * -----------------------------------------------------------------------------
 * --- PRIVATE TYPES -----------------------------------------------------------
 */

enum
{
    LR20XX_RADIO_RAW_IQ_CONFIGURE_CAPTURE_PARAMS_OC = 0x0290,
    LR20XX_RADIO_RAW_IQ_CONFIGURE_TRIGGER_PARAMS_OC = 0x0294,
    LR20XX_RADIO_RAW_IQ_CONFIGURE_TX_SAMPLES_OC     = 0x0293,
};

/*
 * -----------------------------------------------------------------------------
 * --- PRIVATE VARIABLES -------------------------------------------------------
 */

/*
 * -----------------------------------------------------------------------------
 * --- PRIVATE FUNCTIONS DECLARATION -------------------------------------------
 */

/*
 * -----------------------------------------------------------------------------
 * --- PUBLIC FUNCTIONS DEFINITION ---------------------------------------------
 */

lr20xx_status_t lr20xx_raw_iq_set_packet_type( const void* context )
{
    return lr20xx_radio_common_set_pkt_type( context, LR20XX_RAW_IQ_PKT_TYPE );
}

lr20xx_status_t lr20xx_raw_iq_configure_capture( const void*                                 context,
                                                 const lr20xx_radio_raw_iq_capture_params_t* capture_params )
{
    const uint8_t cbuffer[LR20XX_RADIO_RAW_IQ_CONFIGURE_CAPTURE_PARAMS_CMD_LENGTH] = {
        ( uint8_t )( LR20XX_RADIO_RAW_IQ_CONFIGURE_CAPTURE_PARAMS_OC >> 8 ),
        ( uint8_t )( LR20XX_RADIO_RAW_IQ_CONFIGURE_CAPTURE_PARAMS_OC >> 0 ),
        ( uint8_t ) capture_params->bw_rx,
        ( uint8_t )( capture_params->sample_rate >> 24 ),
        ( uint8_t )( capture_params->sample_rate >> 16 ),
        ( uint8_t )( capture_params->sample_rate >> 8 ),
        ( uint8_t ) capture_params->sample_rate,
        ( ( uint8_t ) capture_params->capture_mode << 3 ) | ( ( uint8_t ) capture_params->data_selection ),
        ( uint8_t )( capture_params->capture_delay_us >> 8 ),
        capture_params->capture_delay_us,
    };

    return ( lr20xx_status_t ) lr20xx_hal_write( context, cbuffer,
                                                 LR20XX_RADIO_RAW_IQ_CONFIGURE_CAPTURE_PARAMS_CMD_LENGTH, 0, 0 );
}

lr20xx_status_t lr20xx_raw_iq_configure_trigger( const void*                                 context,
                                                 const lr20xx_radio_raw_iq_trigger_params_t* trigger_params )
{
    const uint8_t cbuffer[LR20XX_RADIO_RAW_IQ_CONFIGURE_TRIGGER_PARAMS_CMD_LENGTH] = {
        ( uint8_t )( LR20XX_RADIO_RAW_IQ_CONFIGURE_TRIGGER_PARAMS_OC >> 8 ),
        ( uint8_t )( LR20XX_RADIO_RAW_IQ_CONFIGURE_TRIGGER_PARAMS_OC >> 0 ),
        ( ( uint8_t )( trigger_params->start_trigger ) << 4 ) | ( ( uint8_t ) trigger_params->stop_trigger ),
        ( uint8_t )( -( trigger_params->rssi_start_threshold_up_dbm ) ),
        ( uint8_t )( -( trigger_params->rssi_stop_threshold_down_dbm ) ),
        ( uint8_t )( ( trigger_params->rssi_start_half_dbm ? 0x01 : 0x00 ) |
                     ( trigger_params->rssi_stop_half_dbm ? 0x02 : 0x00 ) ),
    };

    return ( lr20xx_status_t ) lr20xx_hal_write( context, cbuffer,
                                                 LR20XX_RADIO_RAW_IQ_CONFIGURE_TRIGGER_PARAMS_CMD_LENGTH, 0, 0 );
}

lr20xx_status_t lr20xx_raw_iq_configure_tx_samples( const void* context, uint16_t n_tx_samples, uint32_t sample_rate,
                                                    lr20xx_radio_raw_iq_tx_sample_unit_t sample_unit )
{
    const uint8_t cbuffer[LR20XX_RADIO_RAW_IQ_CONFIGURE_TX_SAMPLES_CMD_LENGTH] = {
        ( uint8_t )( LR20XX_RADIO_RAW_IQ_CONFIGURE_TX_SAMPLES_OC >> 8 ),
        ( uint8_t )( LR20XX_RADIO_RAW_IQ_CONFIGURE_TX_SAMPLES_OC >> 0 ),
        ( uint8_t )( n_tx_samples >> 8 ),
        ( uint8_t ) n_tx_samples,
        ( uint8_t )( sample_rate >> 24 ),
        ( uint8_t )( sample_rate >> 16 ),
        ( uint8_t )( sample_rate >> 8 ),
        ( uint8_t ) sample_rate,
        ( uint8_t ) sample_unit,
    };

    return ( lr20xx_status_t ) lr20xx_hal_write( context, cbuffer, LR20XX_RADIO_RAW_IQ_CONFIGURE_TX_SAMPLES_CMD_LENGTH,
                                                 0, 0 );
}

/*
 * -----------------------------------------------------------------------------
 * --- PRIVATE FUNCTIONS DEFINITION --------------------------------------------
 */

/* --- EOF ------------------------------------------------------------------ */

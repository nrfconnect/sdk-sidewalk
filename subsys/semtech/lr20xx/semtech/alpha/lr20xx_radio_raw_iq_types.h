/*!
 * @file      lr20xx_radio_raw_iq_types.h
 *
 * @brief     Raw IQ radio types driver definition for LR20XX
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

#ifndef LR20XX_RADIO_RAW_IQ_TYPES_H
#define LR20XX_RADIO_RAW_IQ_TYPES_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include "lr20xx_radio_fsk_common_types.h"

/*
 * -----------------------------------------------------------------------------
 * --- DEPENDENCIES ------------------------------------------------------------
 */

/*
 * -----------------------------------------------------------------------------
 * --- PUBLIC MACROS -----------------------------------------------------------
 */

/*
 * -----------------------------------------------------------------------------
 * --- PUBLIC CONSTANTS --------------------------------------------------------
 */

/*
 * -----------------------------------------------------------------------------
 * --- PUBLIC TYPES ------------------------------------------------------------
 */

/**
 * @brief Mode of raw IQ capture
 */
typedef enum
{
    LR20XX_RADIO_RAW_IQ_CAPTURE_MODE_DISABLED = 0x00,  //!< Raw IQ capture is disabled
    LR20XX_RADIO_RAW_IQ_CAPTURE_MODE_FIFO     = 0x01,  //!< Raw IQ captured samples are written in FIFO
} lr20xx_radio_raw_iq_capture_mode_t;

/**
 * @brief Data selection
 */
typedef enum
{
    LR20XX_RADIO_RAW_IQ_CAPTURE_SELECTION_SAMPLE_RATE_CONVERTER      = 0x00,
    LR20XX_RADIO_RAW_IQ_CAPTURE_SELECTION_DAGC                       = 0x01,
    LR20XX_RADIO_RAW_IQ_CAPTURE_SELECTION_CHANNEL_FILTER             = 0x02,
    LR20XX_RADIO_RAW_IQ_CAPTURE_SELECTION_DECIMATION                 = 0x03,
    LR20XX_RADIO_RAW_IQ_CAPTURE_SELECTION_MIXER                      = 0x04,
    LR20XX_RADIO_RAW_IQ_CAPTURE_SELECTION_INPUT                      = 0x05,
    LR20XX_RADIO_RAW_IQ_CAPTURE_SELECTION_SAMPLE_RATE_CONVERTER_GAIN = 0x06,
} lr20xx_radio_raw_iq_capture_data_selection_t;

/**
 * @brief Parameters for raw IQ capture
 */
typedef struct
{
    lr20xx_radio_fsk_common_bw_t
             bw_rx;  //!< Rx bandwidth. @ref LR20XX_RADIO_FSK_COMMON_RX_BW_AUTO keep the already configured bandwidth
    uint32_t sample_rate;  //!< IQ sample rate in samples/s for @p data_selection set to @ref
                           //!< LR20XX_RADIO_RAW_IQ_CAPTURE_SELECTION_SAMPLE_RATE_CONVERTER. Otherwise this parameter
                           //!< has no effect and the native sample rate is used
    lr20xx_radio_raw_iq_capture_mode_t
        capture_mode;  //!< Mode of capture. If set to @ref LR20XX_RADIO_RAW_IQ_CAPTURE_MODE_FIFO, then the RX FIFO is
                       //!< populated with IQ samples (first I then Q). Format depends on @p data_selection
    lr20xx_radio_raw_iq_capture_data_selection_t data_selection;
    uint16_t
        capture_delay_us;  //!< Delay in microsecond from entering Rx state and start of capture. Only effective if @ref
                           //!< lr20xx_radio_common_set_pkt_type is called with @ref LR20XX_RADIO_COMMON_PKT_TYPE_RAW
} lr20xx_radio_raw_iq_capture_params_t;

/**
 * @brief Trigger source for capture start and stop
 */
typedef enum
{
    LR20XX_RADIO_RAW_IQ_CAPTURE_TRIGGER_START_STOP_SOFT = 0x00,
    LR20XX_RADIO_RAW_IQ_CAPTURE_TRIGGER_START_STOP_RSSI = 0x01,  //!< Trigger controlled by RSSI
    LR20XX_RADIO_RAW_IQ_CAPTURE_TRIGGER_START_STOP_PREAMBLE_DETECTION =
        0x03,  //!< Trigger source is preamble detection (need packet type to be set to a value different from @ref
               //!< LR20XX_RADIO_COMMON_PKT_TYPE_RAW)
    LR20XX_RADIO_RAW_IQ_CAPTURE_TRIGGER_START_STOP_RX_DONE =
        0x04,  //!< Trigger source is RX DONE (need packet type to be set to a value different from @ref
               //!< LR20XX_RADIO_COMMON_PKT_TYPE_RAW)
    LR20XX_RADIO_RAW_IQ_CAPTURE_TRIGGER_START_STOP_SYNCWORD_FOUND =
        0x05,  //!< Trigger source is syncword (need packet type to be set to a value different from @ref
               //!< LR20XX_RADIO_COMMON_PKT_TYPE_RAW)
    LR20XX_RADIO_RAW_IQ_CAPTURE_TRIGGER_START_STOP_HOST_INTERRUPT_CONTROLLER = 0x06,  //!< Trigger source is DIO
} lr20xx_radio_raw_iq_start_stop_capture_trigger_t;

/**
 * @brief Parameters for raw IQ capture trigger
 *
 * The RSSI thresholds for start and stop can be given with 0.5dBm accuracy.
 * To do so, the integer part is given in fields @p rssi_start_threshold_up_dbm and @p rssi_stop_threshold_down_dbm.
 * Then the half dBm part is given in @p rssi_start_half_dbm and @p rssi_stop_half_dbm.
 *
 * The value of the threshold is then obtained as:
 * - If the @p halp_dbm boolean is false: \f$ rssi\threshold\{dBm} = integer\_part \f$
 * - If the @p halp_dbm boolean is true: \f$ rssi\threshold\{dBm} = integer\_part - 0.5 \f$
 */
typedef struct
{
    lr20xx_radio_raw_iq_start_stop_capture_trigger_t start_trigger;  //!< Start capture trigger source
    lr20xx_radio_raw_iq_start_stop_capture_trigger_t stop_trigger;   //!< Stop capture trigger source
    int16_t rssi_start_threshold_up_dbm;   //!< Integer part of RSSI in dBm if @p start_trigger is @ref
                                           //!< LR20XX_RADIO_RAW_IQ_CAPTURE_TRIGGER_START_STOP_RSSI
    int16_t rssi_stop_threshold_down_dbm;  //!< Integer part of RSSI in dBm if @p stop_trigger is @ref
                                           //!< LR20XX_RADIO_RAW_IQ_CAPTURE_TRIGGER_START_STOP_RSSI
    bool rssi_start_half_dbm;              //!< Decimal part of RSSI if @p start_trigger is @ref
                                           //!< LR20XX_RADIO_RAW_IQ_CAPTURE_TRIGGER_START_STOP_RSSI
    bool rssi_stop_half_dbm;               //!< Decimal part of RSSI if @p stop_trigger is @ref
                                           //!< LR20XX_RADIO_RAW_IQ_CAPTURE_TRIGGER_START_STOP_RSSI
} lr20xx_radio_raw_iq_trigger_params_t;

/**
 * @brief Unit of samples for raw IQ transmission
 */
typedef enum
{
    LR20XX_RADIO_RAW_IQ_TX_SAMPLE_UNIT_IQ        = 0x00,
    LR20XX_RADIO_RAW_IQ_TX_SAMPLE_UNIT_FREQUENCY = 0x01,
    LR20XX_RADIO_RAW_IQ_TX_SAMPLE_UNIT_PHASE     = 0x02,
} lr20xx_radio_raw_iq_tx_sample_unit_t;

/*
 * -----------------------------------------------------------------------------
 * --- PUBLIC FUNCTIONS PROTOTYPES ---------------------------------------------
 */

#ifdef __cplusplus
}
#endif

#endif  // LR20XX_RADIO_RAW_IQ_TYPES_H

/* --- EOF ------------------------------------------------------------------ */

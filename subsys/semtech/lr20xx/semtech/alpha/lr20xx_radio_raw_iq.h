/*!
 * @file      lr20xx_radio_raw_iq.h
 *
 * @brief     Radio raw IQ driver definition for LR20XX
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

#ifndef LR20XX_RADIO_RAW_IQ_H
#define LR20XX_RADIO_RAW_IQ_H

#ifdef __cplusplus
extern "C" {
#endif

/*
 * -----------------------------------------------------------------------------
 * --- DEPENDENCIES ------------------------------------------------------------
 */

#include "lr20xx_status.h"
#include "lr20xx_radio_raw_iq_types.h"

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

/*
 * -----------------------------------------------------------------------------
 * --- PUBLIC FUNCTIONS PROTOTYPES ---------------------------------------------
 */

/**
 * @brief Set packet type to raw IQ
 *
 * This command has to be issued before any other raw IQ configuration commands.
 *
 * @param context Chip implementation context
 *
 * @returns Operation status
 */
lr20xx_status_t lr20xx_raw_iq_set_packet_type( const void* context );

/**
 * @brief Configure capture of raw IQ
 *
 * IQ capture can run alone by calling @ref lr20xx_radio_common_set_pkt_type @ref LR20XX_RADIO_COMMON_PKT_TYPE_RAW. It
 * can also run along the demodulation if other packet types are selected.
 *
 * @param[in] context Chip implementation context
 * @param[in] capture_params The structure of raw IQ capture parameters to set
 *
 * @returns Operation status
 */
lr20xx_status_t lr20xx_raw_iq_configure_capture( const void*                                 context,
                                                 const lr20xx_radio_raw_iq_capture_params_t* capture_params );

/**
 * @brief Configure trigger of raw IQ capture
 *
 * @param[in] context Chip implementation context
 * @param[in] trigger_params The structure of raw IQ trigger parameters to set
 *
 * @returns Operation status
 */
lr20xx_status_t lr20xx_raw_iq_configure_trigger( const void*                                 context,
                                                 const lr20xx_radio_raw_iq_trigger_params_t* trigger_params );

/**
 * @brief Configure the transmission sample parameters
 *
 * If @p sample_unit is @ref LR20XX_RADIO_RAW_IQ_TX_SAMPLE_UNIT_IQ, then, as @ref n_tx_samples is the number of IQ
 * pairs, the number of bytes to write in TX FIFO is \$ 2 \times n\_tx\_samples \f$
 *
 * @param context Chip implementation context
 * @param n_tx_samples Number of samples to transmit
 * @param sample_rate Sample rate to transmit in samples/s
 * @param sample_unit Unit of samples
 *
 * @return lr20xx_status_t Operation status
 */
lr20xx_status_t lr20xx_raw_iq_configure_tx_samples( const void* context, uint16_t n_tx_samples, uint32_t sample_rate,
                                                    lr20xx_radio_raw_iq_tx_sample_unit_t sample_unit );

#ifdef __cplusplus
}
#endif

#endif  // LR20XX_RADIO_RAW_IQ_H

/* --- EOF ------------------------------------------------------------------ */

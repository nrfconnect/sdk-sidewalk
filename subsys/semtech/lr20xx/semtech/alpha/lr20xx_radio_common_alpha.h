/*!
 * @file      lr20xx_radio_common_alpha.h
 *
 * @brief     Radio common alpha driver definition for LR20XX
 *
 * The Clear BSD License
 * Copyright Semtech Corporation 2025. All rights reserved.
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

#ifndef LR20XX_RADIO_COMMON_ALPHA_H
#define LR20XX_RADIO_COMMON_ALPHA_H

#ifdef __cplusplus
extern "C" {
#endif

/*
 * -----------------------------------------------------------------------------
 * --- DEPENDENCIES ------------------------------------------------------------
 */

#include <stdbool.h>

#include "lr20xx_radio_common_types.h"
#include "lr20xx_status.h"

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

/*!
 * @brief Configure and start a Rx Duty Cycle operation with timings in millisecond
 *
 * @remark This function computes timings in RTC step from values given in millisecond and then calls @ref
 * lr20xx_radio_common_set_rx_duty_cycle_with_timing_in_rtc_step_alpha
 *
 * @param [in] context Chip implementation context
 * @param [in] rx_period_in_ms Rx period in millisecond
 * @param [in] sleep_period_in_ms Sleep period in millisecond
 * @param [in] mode Operation mode used during Rx phase
 * @param [in] is_pram_retention_enabled Enables PRAM retention when entering sleep part of the duty cycle sequence
 *
 * @returns Operation status
 */
lr20xx_status_t lr20xx_radio_common_set_rx_duty_cycle_alpha( const void* context, const uint32_t rx_period_in_ms,
                                                             const uint32_t sleep_period_in_ms,
                                                             const lr20xx_radio_common_rx_duty_cycle_mode_t mode,
                                                             bool is_pram_retention_enabled );

/*!
 * @brief Configure and start a Rx Duty Cycle operation with timings in RTC step
 *
 * It executes the following steps:
 *     1. Reception - enters reception state for duration defined by @p rx_period_in_rtc_step:
 *         - @p mode = LR20XX_RADIO_COMMON_RX_DUTY_CYCLE_MODE_RX: regular Rx mode
 *         - @p mode = LR20XX_RADIO_COMMON_RX_DUTY_CYCLE_MODE_CAD (LoRa only) : CAD mode
 *     2. Depending on the over-the-air activity detection (either preamble detection or valid CAD):
 *         - In case of positive over-the-air detection, the Rx period timeout is restarted with the value
 *           \f$2 \times rx_period_in_rtc_step + sleep_period_in_rtc_step\f$
 *         - else, the transceiver goes into sleep mode with retention for a duration defined by @p
 * sleep_period_in_rtc_step
 *     3. On wake-up, the transceiver restarts the process to step 1
 *
 * The loop described above is terminated in the following cases:
 *     - a packet is received during a Rx window - the chip goes back to fallback mode configured with @ref
 * lr20xx_radio_common_set_rx_tx_fallback_mode
 *     - a call to @ref lr20xx_system_set_standby_mode is done during a Rx window
 *     - a call to @ref lr20xx_system_wakeup is done during a sleep phase - to prevent a possible race condition from
 * happening when the call is performed during the boot phase, it is recommended to call @ref
 * lr20xx_system_set_standby_mode when BUSY is going low
 *
 * @remark If @p mode is set to @ref LR20XX_RADIO_COMMON_RX_DUTY_CYCLE_MODE_CAD, CAD parameters have to be defined
 * before calling this function
 *
 * @param [in] context Chip implementation context
 * @param [in] rx_period_in_rtc_step Rx period in RTC step
 * @param [in] sleep_period_in_rtc_step Sleep period in RTC step
 * @param [in] mode Operation mode used during Rx phase
 * @param [in] is_pram_retention_enabled Enables PRAM retention when entering sleep part of the duty cycle sequence
 *
 * @returns Operation status
 */
lr20xx_status_t lr20xx_radio_common_set_rx_duty_cycle_with_timing_in_rtc_step_alpha(
    const void* context, const uint32_t rx_period_in_rtc_step, const uint32_t sleep_period_in_rtc_step,
    const lr20xx_radio_common_rx_duty_cycle_mode_t mode, bool is_pram_retention_enabled );

#ifdef __cplusplus
}
#endif

#endif  // LR20XX_RADIO_COMMON_ALPHA_H

/* --- EOF ------------------------------------------------------------------ */

/*!
 * @file      lr20xx_system.c
 *
 * @brief     System driver implementation for LR20XX
 *
 * The Clear BSD License
 * Copyright Semtech Corporation 2022. All rights reserved.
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

#include "lr20xx_radio_common_alpha.h"
#include "lr20xx_radio_common.h"  // for lr20xx_radio_common_convert_time_in_ms_to_rtc_step
#include "lr20xx_hal.h"

/*
 * -----------------------------------------------------------------------------
 * --- PRIVATE MACROS-----------------------------------------------------------
 */

#define LR20XX_RADIO_COMMON_SET_RX_DUTY_CYCLE_CMD_LENGTH ( 2 + 7 )

/*
 * -----------------------------------------------------------------------------
 * --- PRIVATE CONSTANTS -------------------------------------------------------
 */

/*!
 * @brief Operating codes for radio related operations
 */
enum
{
    LR20XX_RADIO_COMMON_SET_RX_DUTY_CYCLE_OC = 0x0210,
};

/*
 * -----------------------------------------------------------------------------
 * --- PRIVATE TYPES -----------------------------------------------------------
 */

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

lr20xx_status_t lr20xx_radio_common_set_rx_duty_cycle_alpha( const void* context, const uint32_t rx_period_in_ms,
                                                             const uint32_t sleep_period_in_ms,
                                                             const lr20xx_radio_common_rx_duty_cycle_mode_t mode,
                                                             bool is_pram_retention_enabled )
{
    return lr20xx_radio_common_set_rx_duty_cycle_with_timing_in_rtc_step_alpha(
        context, lr20xx_radio_common_convert_time_in_ms_to_rtc_step( rx_period_in_ms ),
        lr20xx_radio_common_convert_time_in_ms_to_rtc_step( sleep_period_in_ms ), mode, is_pram_retention_enabled );
}

lr20xx_status_t lr20xx_radio_common_set_rx_duty_cycle_with_timing_in_rtc_step_alpha(
    const void* context, const uint32_t rx_period_in_rtc_step, const uint32_t sleep_period_in_rtc_step,
    const lr20xx_radio_common_rx_duty_cycle_mode_t mode, bool is_pram_retention_enabled )
{
    const uint8_t cbuffer[LR20XX_RADIO_COMMON_SET_RX_DUTY_CYCLE_CMD_LENGTH] = {
        ( uint8_t ) ( LR20XX_RADIO_COMMON_SET_RX_DUTY_CYCLE_OC >> 8 ),
        ( uint8_t ) ( LR20XX_RADIO_COMMON_SET_RX_DUTY_CYCLE_OC >> 0 ),
        ( uint8_t ) ( rx_period_in_rtc_step >> 16 ),
        ( uint8_t ) ( rx_period_in_rtc_step >> 8 ),
        ( uint8_t ) ( rx_period_in_rtc_step >> 0 ),
        ( uint8_t ) ( sleep_period_in_rtc_step >> 16 ),
        ( uint8_t ) ( sleep_period_in_rtc_step >> 8 ),
        ( uint8_t ) ( sleep_period_in_rtc_step >> 0 ),
        ( uint8_t ) ( ( mode << 4 ) | ( is_pram_retention_enabled ? 0x01 : 0x00 ) ),
    };

    return ( lr20xx_status_t ) lr20xx_hal_write( context, cbuffer, LR20XX_RADIO_COMMON_SET_RX_DUTY_CYCLE_CMD_LENGTH, 0,
                                                 0 );
}

/*
 * -----------------------------------------------------------------------------
 * --- PRIVATE FUNCTIONS DEFINITION --------------------------------------------
 */

/* --- EOF ------------------------------------------------------------------ */

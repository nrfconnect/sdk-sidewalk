/*!
 * @file      lr20xx_radio_lora_alpha.c
 *
 * @brief     Radio LoRa driver implementation for LR20XX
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

/*
 * -----------------------------------------------------------------------------
 * --- DEPENDENCIES ------------------------------------------------------------
 */

#include "lr20xx_radio_lora_alpha.h"
#include "lr20xx_hal.h"
#include <stdbool.h>

/*
 * -----------------------------------------------------------------------------
 * --- PRIVATE MACROS-----------------------------------------------------------
 */

#define LR20XX_RADIO_LORA_CONFIGURE_SLEEP_ON_PREAMBLE_CMD_LENGTH ( 2 + 6 )
#define LR20XX_RADIO_LORA_SET_SYNCWORD_EXTENDED_CMD_LENGTH ( 2 + 2 )
#define LR20XX_RADIO_LORA_SET_SIDE_DETECTOR_SYNCWORD_EXTENDED_CMD_LENGTH ( 2 )

#define LR20XX_RADIO_LORA_SET_EXTENDED_SYNCWORD_TEMP_LENGTH ( 6 )

/*
 * -----------------------------------------------------------------------------
 * --- PRIVATE CONSTANTS -------------------------------------------------------
 */

/*
 * -----------------------------------------------------------------------------
 * --- PRIVATE TYPES -----------------------------------------------------------
 */

/*!
 * @brief Operating codes for radio related operations
 */
enum
{
    LR20XX_RADIO_LORA_CONFIGURE_SLEEP_ON_PREAMBLE_OC         = 0x0226,
    LR20XX_RADIO_LORA_SET_SYNCWORD_EXTENDED_OC               = 0x022D,
    LR20XX_RADIO_LORA_SET_SIDE_DETECTOR_SYNCWORD_EXTENDED_OC = 0x022E,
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

lr20xx_status_t lr20xx_radio_lora_configure_sleep_on_preamble( const void* context,
                                                               const lr20xx_radio_lora_preamble_modulation_cfg_t* cfg )
{
    const uint8_t cbuffer[LR20XX_RADIO_LORA_CONFIGURE_SLEEP_ON_PREAMBLE_CMD_LENGTH] = {
        ( uint8_t ) ( LR20XX_RADIO_LORA_CONFIGURE_SLEEP_ON_PREAMBLE_OC >> 8 ),
        ( uint8_t ) ( LR20XX_RADIO_LORA_CONFIGURE_SLEEP_ON_PREAMBLE_OC >> 0 ),
        ( ( cfg->is_preamble_modulation_enabled == true ) ? 0x80 : 0x00 ),
        ( uint8_t ) ( cfg->wakeup_time_in_rtc_step >> 8 ),
        ( uint8_t ) ( cfg->wakeup_time_in_rtc_step >> 0 ),
        ( uint8_t ) ( cfg->min_sleep_time_in_rtc_step >> 16 ),
        ( uint8_t ) ( cfg->min_sleep_time_in_rtc_step >> 8 ),
        ( uint8_t ) ( cfg->min_sleep_time_in_rtc_step >> 0 ),
    };

    return ( lr20xx_status_t ) lr20xx_hal_write( context, cbuffer,
                                                 LR20XX_RADIO_LORA_CONFIGURE_SLEEP_ON_PREAMBLE_CMD_LENGTH, 0, 0 );
}

lr20xx_status_t lr20xx_radio_lora_set_syncword_extended( const void* context, uint16_t syncword )
{
    const uint8_t cbuffer[LR20XX_RADIO_LORA_SET_SYNCWORD_EXTENDED_CMD_LENGTH] = {
        ( uint8_t ) ( LR20XX_RADIO_LORA_SET_SYNCWORD_EXTENDED_OC >> 8 ),
        ( uint8_t ) ( LR20XX_RADIO_LORA_SET_SYNCWORD_EXTENDED_OC >> 0 ),
        ( uint8_t ) ( syncword >> 8 ),
        ( uint8_t ) ( syncword >> 0 ),
    };

    return ( lr20xx_status_t ) lr20xx_hal_write( context, cbuffer, LR20XX_RADIO_LORA_SET_SYNCWORD_EXTENDED_CMD_LENGTH,
                                                 0, 0 );
}

lr20xx_status_t lr20xx_radio_lora_set_side_detector_syncwords_extended( const void* context, const uint16_t* syncword,
                                                                        uint8_t n_syncword )
{
    const uint8_t cbuffer[LR20XX_RADIO_LORA_SET_SIDE_DETECTOR_SYNCWORD_EXTENDED_CMD_LENGTH] = {
        ( uint8_t ) ( LR20XX_RADIO_LORA_SET_SIDE_DETECTOR_SYNCWORD_EXTENDED_OC >> 8 ),
        ( uint8_t ) ( LR20XX_RADIO_LORA_SET_SIDE_DETECTOR_SYNCWORD_EXTENDED_OC >> 0 ),
    };

    uint8_t syncword_temp[LR20XX_RADIO_LORA_SET_EXTENDED_SYNCWORD_TEMP_LENGTH] = { 0 };

    for( int i = 0; i < n_syncword; i++ )
    {
        syncword_temp[2 * i]     = ( uint8_t ) ( syncword[i] >> 8 );
        syncword_temp[2 * i + 1] = ( uint8_t ) ( syncword[i] >> 0 );
    }

    return ( lr20xx_status_t ) lr20xx_hal_write( context, cbuffer,
                                                 LR20XX_RADIO_LORA_SET_SIDE_DETECTOR_SYNCWORD_EXTENDED_CMD_LENGTH,
                                                 syncword_temp, ( uint16_t ) ( n_syncword * 2u ) );
}

/*
 * -----------------------------------------------------------------------------
 * --- PRIVATE FUNCTIONS DEFINITION --------------------------------------------
 */

/* --- EOF ------------------------------------------------------------------ */

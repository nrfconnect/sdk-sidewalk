/*!
 * @file      smtc_shield_lr20xx_common.c
 *
 * @brief     Implementation common to LR20xx shields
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

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include "smtc_shield_pinout.h"
#include "smtc_shield_lr20xx_types.h"
#include "smtc_shield_lr20xx_common.h"

/*
 * -----------------------------------------------------------------------------
 * --- PRIVATE MACROS-----------------------------------------------------------
 */

/*
 * -----------------------------------------------------------------------------
 * --- PRIVATE CONSTANTS -------------------------------------------------------
 */

const smtc_shield_lr20xx_pa_pwr_cfg_t smtc_shield_lr20xx_common_pa_lf_default_pwr_cfg = {
    .power     = 0,
    .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_LF,
                   .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                   .pa_lf_duty_cycle = 6,
                   .pa_lf_slices     = 7,
                   .pa_hf_duty_cycle = 16 }
};

static const lr20xx_radio_common_rssi_calibration_gain_table_t
    smtc_shield_lr20xx_common_rssi_calibration_table_below_600mhz = {

        .g1         = { .gain_value = 12, .noise_figure = 2 },
        .g2         = { .gain_value = 12, .noise_figure = 2 },
        .g3         = { .gain_value = 14, .noise_figure = 2 },
        .g4         = { .gain_value = 0, .noise_figure = 2 },
        .g5         = { .gain_value = 1, .noise_figure = 2 },
        .g6         = { .gain_value = 3, .noise_figure = 2 },
        .g7         = { .gain_value = 4, .noise_figure = 2 },
        .g8         = { .gain_value = 4, .noise_figure = 2 },
        .g9         = { .gain_value = 3, .noise_figure = 2 },
        .g10        = { .gain_value = 6, .noise_figure = 2 },
        .g11        = { .gain_value = 6, .noise_figure = 2 },
        .g12_boost0 = { .gain_value = 6, .noise_figure = 2 },
        .g12_boost1 = { .gain_value = 6, .noise_figure = 2 },
        .g12_boost2 = { .gain_value = 6, .noise_figure = 2 },
        .g12_boost3 = { .gain_value = 6, .noise_figure = 2 },
        .g12_boost4 = { .gain_value = 6, .noise_figure = 2 },
        .g12_boost5 = { .gain_value = 6, .noise_figure = 2 },
        .g12_boost6 = { .gain_value = 6, .noise_figure = 2 },
        .g12_boost7 = { .gain_value = 6, .noise_figure = 2 },
        .g13_boost0 = { .gain_value = 6, .noise_figure = 2 },
        .g13_boost1 = { .gain_value = 6, .noise_figure = 2 },
        .g13_boost2 = { .gain_value = 6, .noise_figure = 2 },
        .g13_boost3 = { .gain_value = 6, .noise_figure = 2 },
        .g13_boost4 = { .gain_value = 6, .noise_figure = 2 },
        .g13_boost5 = { .gain_value = 6, .noise_figure = 2 },
        .g13_boost6 = { .gain_value = 6, .noise_figure = 2 },
        .g13_boost7 = { .gain_value = 6, .noise_figure = 2 },

    };

static const lr20xx_radio_common_rssi_calibration_gain_table_t
    smtc_shield_lr20xx_common_rssi_calibration_table_from_600mhz_to_2ghz = {

        .g1         = { .gain_value = 12, .noise_figure = 2 },
        .g2         = { .gain_value = 12, .noise_figure = 2 },
        .g3         = { .gain_value = 14, .noise_figure = 2 },
        .g4         = { .gain_value = 0, .noise_figure = 2 },
        .g5         = { .gain_value = 1, .noise_figure = 2 },
        .g6         = { .gain_value = 3, .noise_figure = 2 },
        .g7         = { .gain_value = 4, .noise_figure = 2 },
        .g8         = { .gain_value = 4, .noise_figure = 2 },
        .g9         = { .gain_value = 3, .noise_figure = 2 },
        .g10        = { .gain_value = 6, .noise_figure = 2 },
        .g11        = { .gain_value = 6, .noise_figure = 2 },
        .g12_boost0 = { .gain_value = 6, .noise_figure = 2 },
        .g12_boost1 = { .gain_value = 6, .noise_figure = 2 },
        .g12_boost2 = { .gain_value = 6, .noise_figure = 2 },
        .g12_boost3 = { .gain_value = 6, .noise_figure = 2 },
        .g12_boost4 = { .gain_value = 6, .noise_figure = 2 },
        .g12_boost5 = { .gain_value = 6, .noise_figure = 2 },
        .g12_boost6 = { .gain_value = 6, .noise_figure = 2 },
        .g12_boost7 = { .gain_value = 6, .noise_figure = 2 },
        .g13_boost0 = { .gain_value = 6, .noise_figure = 2 },
        .g13_boost1 = { .gain_value = 6, .noise_figure = 2 },
        .g13_boost2 = { .gain_value = 6, .noise_figure = 2 },
        .g13_boost3 = { .gain_value = 6, .noise_figure = 2 },
        .g13_boost4 = { .gain_value = 6, .noise_figure = 2 },
        .g13_boost5 = { .gain_value = 6, .noise_figure = 2 },
        .g13_boost6 = { .gain_value = 6, .noise_figure = 2 },
        .g13_boost7 = { .gain_value = 6, .noise_figure = 2 },

    };

static const lr20xx_radio_common_rssi_calibration_gain_table_t
    smtc_shield_lr20xx_common_rssi_calibration_table_above_2ghz = {
        .g1         = { .gain_value = 12, .noise_figure = 2 },
        .g2         = { .gain_value = 12, .noise_figure = 2 },
        .g3         = { .gain_value = 14, .noise_figure = 2 },
        .g4         = { .gain_value = 0, .noise_figure = 2 },
        .g5         = { .gain_value = 1, .noise_figure = 2 },
        .g6         = { .gain_value = 3, .noise_figure = 2 },
        .g7         = { .gain_value = 4, .noise_figure = 2 },
        .g8         = { .gain_value = 4, .noise_figure = 2 },
        .g9         = { .gain_value = 3, .noise_figure = 2 },
        .g10        = { .gain_value = 6, .noise_figure = 2 },
        .g11        = { .gain_value = 6, .noise_figure = 2 },
        .g12_boost0 = { .gain_value = 6, .noise_figure = 2 },
        .g12_boost1 = { .gain_value = 6, .noise_figure = 2 },
        .g12_boost2 = { .gain_value = 6, .noise_figure = 2 },
        .g12_boost3 = { .gain_value = 6, .noise_figure = 2 },
        .g12_boost4 = { .gain_value = 6, .noise_figure = 2 },
        .g12_boost5 = { .gain_value = 6, .noise_figure = 2 },
        .g12_boost6 = { .gain_value = 6, .noise_figure = 2 },
        .g12_boost7 = { .gain_value = 6, .noise_figure = 2 },
        .g13_boost0 = { .gain_value = 6, .noise_figure = 2 },
        .g13_boost1 = { .gain_value = 6, .noise_figure = 2 },
        .g13_boost2 = { .gain_value = 6, .noise_figure = 2 },
        .g13_boost3 = { .gain_value = 6, .noise_figure = 2 },
        .g13_boost4 = { .gain_value = 6, .noise_figure = 2 },
        .g13_boost5 = { .gain_value = 6, .noise_figure = 2 },
        .g13_boost6 = { .gain_value = 6, .noise_figure = 2 },
        .g13_boost7 = { .gain_value = 6, .noise_figure = 2 },

    };

const lr20xx_system_dio_rf_switch_cfg_t smtc_shield_lr20xx_common_rf_switch_cfg =
    ( LR20XX_SYSTEM_DIO_RF_SWITCH_WHEN_RX_LF | LR20XX_SYSTEM_DIO_RF_SWITCH_WHEN_TX_LF );

const smtc_shield_lr20xx_pinout_t smtc_shield_lr20xx_common_pinout = {
    .busy     = SMTC_SHIELD_PINOUT_D3,
    .irq      = SMTC_SHIELD_PINOUT_D5,
    .nss      = SMTC_SHIELD_PINOUT_D7,
    .reset    = SMTC_SHIELD_PINOUT_A0,
    .lna      = SMTC_SHIELD_PINOUT_A3,
    .led_tx   = SMTC_SHIELD_PINOUT_A4,
    .led_rx   = SMTC_SHIELD_PINOUT_A5,
    .led_scan = SMTC_SHIELD_PINOUT_D4,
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
 * --- PUBLIC VARIABLES --------------------------------------------------------
 */

/*
 * -----------------------------------------------------------------------------
 * --- PUBLIC FUNCTIONS DEFINITION ---------------------------------------------
 */

const lr20xx_radio_common_rssi_calibration_gain_table_t* smtc_shield_lr20xx_common_get_rssi_calibration_table(
    const uint32_t rf_freq_in_hz )
{
    if( rf_freq_in_hz < 600000000 )
    {
        return &smtc_shield_lr20xx_common_rssi_calibration_table_below_600mhz;
    }
    else if( ( 600000000 <= rf_freq_in_hz ) && ( rf_freq_in_hz <= 2000000000 ) )
    {
        return &smtc_shield_lr20xx_common_rssi_calibration_table_from_600mhz_to_2ghz;
    }
    else
    {
        return &smtc_shield_lr20xx_common_rssi_calibration_table_above_2ghz;
    }
}

const smtc_shield_lr20xx_pinout_t* smtc_shield_lr20xx_common_get_pinout( void )
{
    return &smtc_shield_lr20xx_common_pinout;
}

/*
 * -----------------------------------------------------------------------------
 * --- PRIVATE FUNCTIONS DEFINITION --------------------------------------------
 */

/* --- EOF ------------------------------------------------------------------ */

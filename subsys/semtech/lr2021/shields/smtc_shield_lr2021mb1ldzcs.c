/*!
 * @file      smtc_shield_lr2021mb1ldzcs.c
 *
 * @brief     LR2021 mbed shield @868/915MHz for EU/US LoRa subGHz and @2.4GHz Frequency Bands – Switchless version for
 * each RF path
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
#include <stdint.h>
#include "lr20xx_system_types.h"
#include "lr20xx_radio_common_types.h"
#include "smtc_shield_lr20xx_types.h"
#include "smtc_shield_lr20xx_common.h"
#include "smtc_shield_lr20xx_interface.h"

//#include <zephyr/logging/log.h>

/*
 * -----------------------------------------------------------------------------
 * --- PRIVATE MACROS-----------------------------------------------------------
 */
//yyy LOG_MODULE_REGISTER(lr20xx_shield, CONFIG_SIDEWALK_LOG_LEVEL);

/*
 * -----------------------------------------------------------------------------
 * --- PRIVATE CONSTANTS -------------------------------------------------------
 */

#define SMTC_SHIELD_LR20XX_SUPPORTED_DIO_NUM ( 7 )

const smtc_shield_lr20xx_xosc_cfg_t smtc_shield_lr2021_xosc_cfg = {
    .has_tcxo             = false,
    .supply               = LR20XX_SYSTEM_TCXO_CTRL_3_0V,
    .startup_time_in_tick = 300,
};

/*
 * -----------------------------------------------------------------------------
 * --- PRIVATE TYPES -----------------------------------------------------------
 */

typedef struct smtc_shield_lr20xx_dio_cfg_s
{
    lr20xx_system_dio_func_t          dio_function;
    lr20xx_system_dio_drive_t         dio_drive_sleep;
    lr20xx_system_dio_rf_switch_cfg_t rf_switch_cfg;
    lr20xx_system_irq_mask_t          irq_mask;
} smtc_shield_lr20xx_dio_cfg_t;

/*
 * -----------------------------------------------------------------------------
 * --- PRIVATE VARIABLES -------------------------------------------------------
 */

const smtc_shield_lr20xx_pa_pwr_cfg_t
    smtc_shield_lr2021_pa_lf_pwr_cfg[SMTC_SHIELD_LR20XX_MAX_PWR - SMTC_SHIELD_LR20XX_MIN_PWR + 1] = {
        { // Expected output power = -10dBm
          .power     = 1,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_LF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 0,
                         .pa_lf_slices     = 0,
                         .pa_hf_duty_cycle = 16 } },
        { // Expected output power = -9dBm
          .power     = 3,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_LF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 0,
                         .pa_lf_slices     = 0,
                         .pa_hf_duty_cycle = 16 } },
        { // Expected output power = -8dBm
          .power     = 5,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_LF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 0,
                         .pa_lf_slices     = 0,
                         .pa_hf_duty_cycle = 16 } },
        { // Expected output power = -7dBm
          .power     = 7,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_LF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 0,
                         .pa_lf_slices     = 0,
                         .pa_hf_duty_cycle = 16 } },
        { // Expected output power = -6dBm
          .power     = 2,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_LF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 3,
                         .pa_lf_slices     = 0,
                         .pa_hf_duty_cycle = 16 } },
        { // Expected output power = -5dBm
          .power     = 6,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_LF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 3,
                         .pa_lf_slices     = 0,
                         .pa_hf_duty_cycle = 16 } },
        { // Expected output power = -4dBm
          .power     = 8,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_LF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 1,
                         .pa_lf_slices     = 1,
                         .pa_hf_duty_cycle = 16 } },
        { // Expected output power = -3dBm
          .power     = 13,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_LF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 1,
                         .pa_lf_slices     = 0,
                         .pa_hf_duty_cycle = 16 } },
        { // Expected output power = -2dBm
          .power     = 13,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_LF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 0,
                         .pa_lf_slices     = 2,
                         .pa_hf_duty_cycle = 16 } },
        { // Expected output power = -1dBm
          .power     = 13,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_LF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 3,
                         .pa_lf_slices     = 0,
                         .pa_hf_duty_cycle = 16 } },
        { // Expected output power = 0dBm
          .power     = 20,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_LF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 0,
                         .pa_lf_slices     = 0,
                         .pa_hf_duty_cycle = 16 } },
        { // Expected output power = 1dBm
          .power     = 22,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_LF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 0,
                         .pa_lf_slices     = 0,
                         .pa_hf_duty_cycle = 16 } },
        { // Expected output power = 2dBm
          .power     = 21,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_LF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 1,
                         .pa_lf_slices     = 0,
                         .pa_hf_duty_cycle = 16 } },
        { // Expected output power = 3dBm
          .power     = 21,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_LF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 2,
                         .pa_lf_slices     = 0,
                         .pa_hf_duty_cycle = 16 } },
        { // Expected output power = 4dBm
          .power     = 26,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_LF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 1,
                         .pa_lf_slices     = 0,
                         .pa_hf_duty_cycle = 16 } },
        { // Expected output power = 5dBm
          .power     = 26,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_LF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 2,
                         .pa_lf_slices     = 0,
                         .pa_hf_duty_cycle = 16 } },
        { // Expected output power = 6dBm
          .power     = 28,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_LF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 2,
                         .pa_lf_slices     = 0,
                         .pa_hf_duty_cycle = 16 } },
        { // Expected output power = 7dBm
          .power     = 31,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_LF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 2,
                         .pa_lf_slices     = 0,
                         .pa_hf_duty_cycle = 16 } },
        { // Expected output power = 8dBm
          .power     = 30,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_LF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 4,
                         .pa_lf_slices     = 0,
                         .pa_hf_duty_cycle = 16 } },
        { // Expected output power = 9dBm
          .power     = 32,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_LF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 2,
                         .pa_lf_slices     = 1,
                         .pa_hf_duty_cycle = 16 } },
        { // Expected output power = 10dBm
          .power     = 28,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_LF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 3,
                         .pa_lf_slices     = 2,
                         .pa_hf_duty_cycle = 16 } },
        { // Expected output power = 11dBm
          .power     = 30,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_LF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 3,
                         .pa_lf_slices     = 2,
                         .pa_hf_duty_cycle = 16 } },
        { // Expected output power = 12dBm
          .power     = 31,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_LF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 3,
                         .pa_lf_slices     = 3,
                         .pa_hf_duty_cycle = 16 } },
        { // Expected output power = 13dBm
          .power     = 31,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_LF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 4,
                         .pa_lf_slices     = 3,
                         .pa_hf_duty_cycle = 16 } },
        { // Expected output power = 14dBm
          .power     = 30,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_LF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 6,
                         .pa_lf_slices     = 3,
                         .pa_hf_duty_cycle = 16 } },
        { // Expected output power = 15dBm
          .power     = 31,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_LF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 7,
                         .pa_lf_slices     = 3,
                         .pa_hf_duty_cycle = 16 } },
        { // Expected output power = 16dBm
          .power     = 33,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_LF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 7,
                         .pa_lf_slices     = 3,
                         .pa_hf_duty_cycle = 16 } },
        { // Expected output power = 17dBm
          .power     = 36,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_LF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 5,
                         .pa_lf_slices     = 5,
                         .pa_hf_duty_cycle = 16 } },
        { // Expected output power = 18dBm
          .power     = 36,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_LF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 6,
                         .pa_lf_slices     = 6,
                         .pa_hf_duty_cycle = 16 } },
        { // Expected output power = 19dBm
          .power     = 38,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_LF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 6,
                         .pa_lf_slices     = 6,
                         .pa_hf_duty_cycle = 16 } },
        { // Expected output power = 20dBm
          .power     = 39,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_LF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 7,
                         .pa_lf_slices     = 6,
                         .pa_hf_duty_cycle = 16 } },
        { // Expected output power = 21dBm
          .power     = 41,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_LF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 7,
                         .pa_lf_slices     = 6,
                         .pa_hf_duty_cycle = 16 } },
        { // Expected output power = 22dBm
          .power     = 43,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_LF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 7,
                         .pa_lf_slices     = 6,
                         .pa_hf_duty_cycle = 16 } },
    };

const smtc_shield_lr20xx_pa_pwr_cfg_t smtc_shield_lr2021_pa_hf_default_pwr_cfg = {
    .power     = 0,
    .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_HF,
                   .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                   .pa_lf_duty_cycle = 7,
                   .pa_lf_slices     = 6,
                   .pa_hf_duty_cycle = 16 }
};

const smtc_shield_lr20xx_pa_pwr_cfg_t smtc_shield_lr2021_pa_lf_default_pwr_cfg = {
    .power     = 0,
    .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_LF,
                   .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                   .pa_lf_duty_cycle = 7,
                   .pa_lf_slices     = 6,
                   .pa_hf_duty_cycle = 16 }
};

const smtc_shield_lr20xx_pa_pwr_cfg_t
    smtc_shield_lr2021_pa_hf_pwr_cfg[SMTC_SHIELD_LR20XX_MAX_PWR_HF - SMTC_SHIELD_LR20XX_MIN_PWR_HF + 1] = {
        { .power     = 0,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_HF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 6,
                         .pa_lf_slices     = 7,
                         .pa_hf_duty_cycle = 6 } },
        { .power     = 0,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_HF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 6,
                         .pa_lf_slices     = 7,
                         .pa_hf_duty_cycle = 6 } },
        { .power     = 0,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_HF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 6,
                         .pa_lf_slices     = 7,
                         .pa_hf_duty_cycle = 6 } },
        { .power     = 0,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_HF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 6,
                         .pa_lf_slices     = 7,
                         .pa_hf_duty_cycle = 6 } },
        { .power     = 0,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_HF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 6,
                         .pa_lf_slices     = 7,
                         .pa_hf_duty_cycle = 6 } },
        { .power     = 0,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_HF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 6,
                         .pa_lf_slices     = 7,
                         .pa_hf_duty_cycle = 6 } },
        { .power     = 0,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_HF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 6,
                         .pa_lf_slices     = 7,
                         .pa_hf_duty_cycle = 6 } },
        { .power     = 0,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_HF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 6,
                         .pa_lf_slices     = 7,
                         .pa_hf_duty_cycle = 6 } },
        { .power     = 0,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_HF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 6,
                         .pa_lf_slices     = 7,
                         .pa_hf_duty_cycle = 6 } },
        { .power     = 0,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_HF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 6,
                         .pa_lf_slices     = 7,
                         .pa_hf_duty_cycle = 6 } },
        { .power     = 0,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_HF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 6,
                         .pa_lf_slices     = 7,
                         .pa_hf_duty_cycle = 6 } },
        { .power     = 0,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_HF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 6,
                         .pa_lf_slices     = 7,
                         .pa_hf_duty_cycle = 6 } },
        { .power     = 0,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_HF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 6,
                         .pa_lf_slices     = 7,
                         .pa_hf_duty_cycle = 6 } },
        { .power     = 0,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_HF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 6,
                         .pa_lf_slices     = 7,
                         .pa_hf_duty_cycle = 6 } },
        { .power     = 0,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_HF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 6,
                         .pa_lf_slices     = 7,
                         .pa_hf_duty_cycle = 6 } },
        { .power     = 0,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_HF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 6,
                         .pa_lf_slices     = 7,
                         .pa_hf_duty_cycle = 6 } },
        { .power     = 0,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_HF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 6,
                         .pa_lf_slices     = 7,
                         .pa_hf_duty_cycle = 6 } },
        { .power     = 0,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_HF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 6,
                         .pa_lf_slices     = 7,
                         .pa_hf_duty_cycle = 6 } },
        { .power     = 0,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_HF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 6,
                         .pa_lf_slices     = 7,
                         .pa_hf_duty_cycle = 6 } },
        { .power     = 0,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_HF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 6,
                         .pa_lf_slices     = 7,
                         .pa_hf_duty_cycle = 6 } },
        { .power     = 0,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_HF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 6,
                         .pa_lf_slices     = 7,
                         .pa_hf_duty_cycle = 6 } },
        { .power     = 0,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_HF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 6,
                         .pa_lf_slices     = 7,
                         .pa_hf_duty_cycle = 6 } },
        { .power     = 0,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_HF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 6,
                         .pa_lf_slices     = 7,
                         .pa_hf_duty_cycle = 6 } },
        { .power     = 0,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_HF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 6,
                         .pa_lf_slices     = 7,
                         .pa_hf_duty_cycle = 6 } },
        { .power     = 0,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_HF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 6,
                         .pa_lf_slices     = 7,
                         .pa_hf_duty_cycle = 6 } },
        { .power     = 0,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_HF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 6,
                         .pa_lf_slices     = 7,
                         .pa_hf_duty_cycle = 6 } },
        { .power     = 0,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_HF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 6,
                         .pa_lf_slices     = 7,
                         .pa_hf_duty_cycle = 6 } },
        { .power     = 0,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_HF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 6,
                         .pa_lf_slices     = 7,
                         .pa_hf_duty_cycle = 6 } },
        { .power     = 0,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_HF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 6,
                         .pa_lf_slices     = 7,
                         .pa_hf_duty_cycle = 6 } },
        { .power     = 0,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_HF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 6,
                         .pa_lf_slices     = 7,
                         .pa_hf_duty_cycle = 6 } },
        { .power     = 0,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_HF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 6,
                         .pa_lf_slices     = 7,
                         .pa_hf_duty_cycle = 6 } },
        { .power     = 0,
          .pa_config = { .pa_sel           = LR20XX_RADIO_COMMON_PA_SEL_HF,
                         .pa_lf_mode       = LR20XX_RADIO_COMMON_PA_LF_MODE_FSM,
                         .pa_lf_duty_cycle = 6,
                         .pa_lf_slices     = 7,
                         .pa_hf_duty_cycle = 6 } },
    };

const smtc_shield_lr20xx_dio_cfg_t transceiver_dio_cfg[SMTC_SHIELD_LR20XX_SUPPORTED_DIO_NUM] = {
    { // LR20XX_SYSTEM_DIO_5
      .dio_function    = LR20XX_SYSTEM_DIO_FUNC_NONE,
      .dio_drive_sleep = LR20XX_SYSTEM_DIO_DRIVE_NONE,
      .rf_switch_cfg   = 0,
      .irq_mask        = LR20XX_SYSTEM_IRQ_NONE },
    { // LR20XX_SYSTEM_DIO_6
      .dio_function    = LR20XX_SYSTEM_DIO_FUNC_NONE,
      .dio_drive_sleep = LR20XX_SYSTEM_DIO_DRIVE_NONE,
      .rf_switch_cfg   = 0,
      .irq_mask        = LR20XX_SYSTEM_IRQ_NONE },
    { // LR20XX_SYSTEM_DIO_7
      .dio_function    = LR20XX_SYSTEM_DIO_FUNC_NONE,
      .dio_drive_sleep = LR20XX_SYSTEM_DIO_DRIVE_NONE,
      .rf_switch_cfg   = 0,
      .irq_mask        = LR20XX_SYSTEM_IRQ_NONE },
    { // LR20XX_SYSTEM_DIO_8
      .dio_function    = LR20XX_SYSTEM_DIO_FUNC_NONE,
      .dio_drive_sleep = LR20XX_SYSTEM_DIO_DRIVE_NONE,
      .rf_switch_cfg   = 0,
      .irq_mask        = LR20XX_SYSTEM_IRQ_NONE },
    { // LR20XX_SYSTEM_DIO_9
      .dio_function    = LR20XX_SYSTEM_DIO_FUNC_IRQ,
      .dio_drive_sleep = LR20XX_SYSTEM_DIO_DRIVE_NONE,
      .rf_switch_cfg   = 0,
      .irq_mask        = LR20XX_SYSTEM_IRQ_ALL_MASK },
    { // LR20XX_SYSTEM_DIO_10
      .dio_function    = LR20XX_SYSTEM_DIO_FUNC_NONE,
      .dio_drive_sleep = LR20XX_SYSTEM_DIO_DRIVE_NONE,
      .rf_switch_cfg   = 0,
      .irq_mask        = LR20XX_SYSTEM_IRQ_NONE },
    { // LR20XX_SYSTEM_DIO_11
      .dio_function    = LR20XX_SYSTEM_DIO_FUNC_NONE,
      .dio_drive_sleep = LR20XX_SYSTEM_DIO_DRIVE_NONE,
      .rf_switch_cfg   = 0,
      .irq_mask        = LR20XX_SYSTEM_IRQ_NONE }
};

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

/*static void foo( const uint32_t rf_freq_in_hz, int8_t expected_output_pwr_in_dbm)
{
	unsigned stop = SMTC_SHIELD_LR20XX_MAX_PWR - SMTC_SHIELD_LR20XX_MIN_PWR + 1;
	for (unsigned n = 0; n < stop; n++) {
		LOG_INF("%u: power %u", n, smtc_shield_lr2021_pa_lf_pwr_cfg[n].power);
	}
}*/

const smtc_shield_lr20xx_pa_pwr_cfg_t* smtc_shield_lr20xx_get_pa_pwr_cfg( const uint32_t rf_freq_in_hz,
                                                                          int8_t         expected_output_pwr_in_dbm )
{
	//foo(rf_freq_in_hz, expected_output_pwr_in_dbm);
    if( rf_freq_in_hz < SMTC_SHIELD_LR20XX_LF_HF_FREQ_THRESHOLD )
    {
        // SubGHz frequencies
        if( ( SMTC_SHIELD_LR20XX_SUBGHZ_FREQ_MIN <= rf_freq_in_hz ) &&
            ( rf_freq_in_hz <= SMTC_SHIELD_LR20XX_SUBGHZ_FREQ_MAX ) )
        {
            int8_t index = expected_output_pwr_in_dbm - SMTC_SHIELD_LR20XX_MIN_PWR;
            if( ( index < 0 ) || ( index > ( SMTC_SHIELD_LR20XX_MAX_PWR - SMTC_SHIELD_LR20XX_MIN_PWR ) ) )
            {
                return &smtc_shield_lr2021_pa_lf_default_pwr_cfg;
            }
            else
            {
				/*yyy const smtc_shield_lr20xx_pa_pwr_cfg_t *p = &smtc_shield_lr2021_pa_lf_pwr_cfg[index];
				LOG_INF("subghz returning index %d, .power %d (%u %u %u)", index, p->power,
					p->pa_config.pa_lf_duty_cycle,
					p->pa_config.pa_lf_slices,
					p->pa_config.pa_hf_duty_cycle 
				);*/
                return &smtc_shield_lr2021_pa_lf_pwr_cfg[index];
            }
        }
    }
    else
    {
		//yyy LOG_INF("HF-ghz");
        if( ( ( SMTC_SHIELD_LR20XX_2GHZ_FREQ_MIN <= rf_freq_in_hz ) &&
              ( rf_freq_in_hz <= SMTC_SHIELD_LR20XX_2GHZ_FREQ_MAX ) ) ||
            ( ( SMTC_SHIELD_LR20XX_2_4GHZ_FREQ_MIN <= rf_freq_in_hz ) &&
              ( rf_freq_in_hz <= SMTC_SHIELD_LR20XX_2_4GHZ_FREQ_MAX ) ) )

        {
            int8_t index = expected_output_pwr_in_dbm - SMTC_SHIELD_LR20XX_MIN_PWR_HF;
            if( ( index < 0 ) || ( index >= ( SMTC_SHIELD_LR20XX_MAX_PWR_HF - SMTC_SHIELD_LR20XX_MIN_PWR_HF ) ) )
            {
                return &smtc_shield_lr2021_pa_hf_default_pwr_cfg;
            }
            else
            {
                return &smtc_shield_lr2021_pa_hf_pwr_cfg[expected_output_pwr_in_dbm - SMTC_SHIELD_LR20XX_MIN_PWR_HF];
            }
        }
    }
    return NULL;
}

const lr20xx_system_dio_rf_switch_cfg_t smtc_shield_lr20xx_get_rf_switch_cfg( lr20xx_system_dio_t dio )
{
    lr20xx_system_dio_rf_switch_cfg_t ret     = 0;
    uint8_t                           dio_num = ( uint8_t ) dio - ( uint8_t ) LR20XX_SYSTEM_DIO_5;

    if( dio_num < SMTC_SHIELD_LR20XX_SUPPORTED_DIO_NUM )
    {
        smtc_shield_lr20xx_dio_cfg_t dio_cfg = transceiver_dio_cfg[dio_num];
        if( dio_cfg.dio_function == LR20XX_SYSTEM_DIO_FUNC_RF_SWITCH )
        {
            ret = dio_cfg.rf_switch_cfg;
        }
    }

    return ret;
}

const lr20xx_system_dio_drive_t smtc_shield_lr20xx_get_dio_sleep_drive( lr20xx_system_dio_t dio )
{
    lr20xx_system_dio_drive_t ret     = 0;
    uint8_t                   dio_num = ( uint8_t ) dio - ( uint8_t ) LR20XX_SYSTEM_DIO_5;

    if( dio_num < SMTC_SHIELD_LR20XX_SUPPORTED_DIO_NUM )
    {
        smtc_shield_lr20xx_dio_cfg_t dio_cfg = transceiver_dio_cfg[dio_num];
        ret                                  = dio_cfg.dio_drive_sleep;
    }

    return ret;
}

const lr20xx_system_dio_func_t smtc_shield_lr20xx_get_dio_function( lr20xx_system_dio_t dio )
{
    lr20xx_system_dio_func_t ret     = 0;
    uint8_t                  dio_num = ( uint8_t ) dio - ( uint8_t ) LR20XX_SYSTEM_DIO_5;

    if( dio_num < SMTC_SHIELD_LR20XX_SUPPORTED_DIO_NUM )
    {
        smtc_shield_lr20xx_dio_cfg_t dio_cfg = transceiver_dio_cfg[dio_num];
        ret                                  = dio_cfg.dio_function;
    }

    return ret;
}

const lr20xx_system_irq_mask_t smtc_shield_lr20xx_get_dio_irq_mask( lr20xx_system_dio_t dio )
{
    lr20xx_system_irq_mask_t ret     = 0;
    uint8_t                  dio_num = ( uint8_t ) dio - ( uint8_t ) LR20XX_SYSTEM_DIO_5;

    if( dio_num < SMTC_SHIELD_LR20XX_SUPPORTED_DIO_NUM )
    {
        smtc_shield_lr20xx_dio_cfg_t dio_cfg = transceiver_dio_cfg[dio_num];
        if( dio_cfg.dio_function == LR20XX_SYSTEM_DIO_FUNC_IRQ )
        {
            ret = dio_cfg.irq_mask;
        }
    }

    return ret;
}

lr20xx_system_reg_mode_t smtc_shield_lr20xx_get_reg_mode( void )
{
    return LR20XX_SYSTEM_REG_MODE_DCDC;
}

const smtc_shield_lr20xx_xosc_cfg_t* smtc_shield_lr20xx_get_xosc_cfg( void )
{
    return &smtc_shield_lr2021_xosc_cfg;
}

const smtc_shield_lr20xx_pinout_t* smtc_shield_lr20xx_get_pinout( void )
{
    return smtc_shield_lr20xx_common_get_pinout( );
}

const lr20xx_system_lfclk_cfg_t smtc_shield_lr20xx_get_lfclk_cfg( void )
{
    return LR20XX_SYSTEM_LFCLK_RC;
}

const lr20xx_radio_common_rssi_calibration_gain_table_t* smtc_shield_lr20xx_get_rssi_calibration_table(
    const uint32_t rf_freq_in_hz )
{
    return smtc_shield_lr20xx_common_get_rssi_calibration_table( rf_freq_in_hz );
}

/*
 * -----------------------------------------------------------------------------
 * --- PRIVATE FUNCTIONS DEFINITION --------------------------------------------
 */

/* --- EOF ------------------------------------------------------------------ */

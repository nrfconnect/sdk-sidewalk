/*!
 * @file      lr20xx_radio_lora_alpha.h
 *
 * @brief     Radio LoRa driver definition for LR20XX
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

#ifndef LR20XX_RADIO_LORA_ALPHA_H
#define LR20XX_RADIO_LORA_ALPHA_H

#ifdef __cplusplus
extern "C" {
#endif

/*
 * -----------------------------------------------------------------------------
 * --- DEPENDENCIES ------------------------------------------------------------
 */

#include <stdint.h>
#include "lr20xx_status.h"
#include "lr20xx_radio_lora_types_alpha.h"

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
 * @brief Configure the LoRa sleep on preamble feature
 *
 * Configures the "LoRa phase modulation/demodulation during preamble" feature.
 *
 * The phase modulation is applied by transmitter on top of LoRa modulation when transmitting the preamble.
 * It is detected by receiver to determine the instant of preamble termination.
 *
 * Depending on the parameters, in RX, the device will automatically go to sleep with retention mode and wake up in
 * time to detect the end of the preamble.
 *
 * For this mode to work, the preamble length on TX and RX side have to be exactly the same.
 *
 * @param[in] context Chip implementation context
 * @param[in] cfg Pointer to a structure holding the preamble modulation configuration
 *
 * @return lr20xx_status_t Operation status
 */
lr20xx_status_t lr20xx_radio_lora_configure_sleep_on_preamble( const void* context,
                                                               const lr20xx_radio_lora_preamble_modulation_cfg_t* cfg );

/**
 * @brief Configure the LoRa syncword in extended format
 *
 * Default value is 0x0204.
 * Example of typical values:
 *   - LoRaWAN public network: 0x0608
 *   - LoRaWAN private network: 0x0204
 *
 * @remark This is an extension of @ref lr20xx_radio_lora_set_syncword
 *
 * The extended syncword used as argument of this function is the concatenation of two 5 bits syncword blocks @p
 * sync_block_1 and @p sync_block_2 so that:
 * @code{.c}
 * uint8_t sync_block_1 = BLOCK_1;
 * uint8_t sync_block_2 = BLOCK_2;
 * uint16_t extended_syncword = ((sync_block_1 & 0x1F) << 8) | (sync_block_2 & 0x1F)
 * @endcode
 *
 * Extended syncword can be derived from normal syncword by splitting it into two blocks, multiply each by 2, and
 * concatenate it following the pseudo code here above.
 * For instance LoRaWAN private network syncword 0x12 gives 0x0204, and LoRaWAN public network 0x34 gives 0x0608.
 *
 * Here are some recommendations for extended syncword selection:
 *   - @p sync1 blocks must not be 0. So that extended syncword 0x00xx must not be used;
 *   - avoid reusing a blocks value from another network
 *
 * Note that using different syncwords does not guarantee packet rejection. Receiver is just less likely to accept frame
 * of different syncword.
 *
 * The following table indicates the compatible blocks values with other chips. Note that the blocks values are to be
 * compared as signed integer when evaluating compatibility.
 * A line indicates a set of values that are compatible together depending on other chips.
 * The column <tt>LR20xx Extended syncword</tt> indicates blocks values used for @ref
 * lr20xx_radio_lora_set_syncword_extended function; columns with <tt>LR20xx syncword</tt> indicates block values used
 * with @ref lr20xx_radio_lora_set_syncword function; and column <tt>LR20xx syncword SX127x compatibility</tt> indicates
 * block values used with @ref lr20xx_radio_lora_set_syncword and with SX1276 LoRa compatibility enabled with @ref
 * lr20xx_workarounds_lora_enable_sx1276_compatibility_mode.
 *
 * | LR20xx Extended syncword | SX126x/LR11xx/LR20xx syncword | LR20xx syncword SX127x compatibility | SX127x          |
 * | ------------------------ | ----------------------------- | ------------------------------------ | --------------- |
 * | 5 bits signed            | 4 bits signed                 | 4 bits unsigned                      | 4 bits unsigned |
 * | -16                      | -8                            |                                      |                 |
 * | -15                      |                               |                                      |                 |
 * | -14                      | -7                            |                                      |                 |
 * | -13                      |                               |                                      |                 |
 * | -12                      | -6                            |                                      |                 |
 * | -11                      |                               |                                      |                 |
 * | -10                      | -5                            |                                      |                 |
 * | -9                       |                               |                                      |                 |
 * | -8                       | -4                            |                                      |                 |
 * | -7                       |                               |                                      |                 |
 * | -6                       | -3                            |                                      |                 |
 * | -5                       |                               |                                      |                 |
 * | -4                       | -2                            |                                      |                 |
 * | -3                       |                               |                                      |                 |
 * | -2                       | -1                            |                                      |                 |
 * | -1                       |                               |                                      |                 |
 * | 0                        | 0                             | 0                                    | 0               |
 * | 1                        |                               |                                      |                 |
 * | 2                        | 1                             | 1                                    | 1               |
 * | 3                        |                               |                                      |                 |
 * | 4                        | 2                             | 2                                    | 2               |
 * | 5                        |                               |                                      |                 |
 * | 6                        | 3                             | 3                                    | 3               |
 * | 7                        |                               |                                      |                 |
 * | 8                        | 4                             | 4                                    | 4               |
 * | 9                        |                               |                                      |                 |
 * | 10                       | 5                             | 5                                    | 5               |
 * | 11                       |                               |                                      |                 |
 * | 12                       | 6                             | 6                                    | 6               |
 * | 13                       |                               |                                      |                 |
 * | 14                       | 7                             | 7                                    | 7               |
 * | 15                       |                               |                                      |                 |
 *
 * @param[in] context Chip implementation context
 * @param[in] syncword The extended syncword to configure
 *
 * @return lr20xx_status_t Operation status
 *
 * @see lr20xx_radio_lora_set_syncword, LR20XX_RADIO_LORA_SYNCWORD_LORAWAN_PUBLIC_NETWORK_EXTENDED,
 * LR20XX_RADIO_LORA_SYNCWORD_LORAWAN_PRIVATE_NETWORK_EXTENDED
 */
lr20xx_status_t lr20xx_radio_lora_set_syncword_extended( const void* context, uint16_t syncword );

/**
 * @brief Configure the LoRa syncwords for side detectors in extended format
 *
 * @param[in] context Chip implementation context
 * @param[in] syncword Array of side detector syncword to set. It is up to the caller to ensure there are at least @p
 * n_syncword
 * @param[in] n_syncword Number of side detector syncword configure. Un-configured syncword are set to a default value.
 * Value must be in range [0:3] included.
 *
 * @return lr20xx_status_t Operation status
 */
lr20xx_status_t lr20xx_radio_lora_set_side_detector_syncwords_extended( const void* context, const uint16_t* syncword,
                                                                        uint8_t n_syncword );
#ifdef __cplusplus
}
#endif

#endif  // LR20XX_RADIO_LORA_ALPHA_H

/* --- EOF ------------------------------------------------------------------ */

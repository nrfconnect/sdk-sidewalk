/*!
 * @file      lr20xx_radio_advanced.h
 *
 * @brief     Radio advanced driver definition for LR20XX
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

#ifndef LR20XX_RADIO_ADVANCED_H
#define LR20XX_RADIO_ADVANCED_H

#ifdef __cplusplus
extern "C" {
#endif

/*
 * -----------------------------------------------------------------------------
 * --- DEPENDENCIES ------------------------------------------------------------
 */

#include "lr20xx_radio_advanced_types.h"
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

/**
 * @brief Set packet type to Advanced
 *
 * This command has to be issued before any other advanced configuration commands.
 *
 * @param context Chip implementation context
 *
 * @returns Operation status
 */
lr20xx_status_t lr20xx_radio_advanced_set_packet_type( const void* context );

/*!
 * @brief Set the preamble configuration
 *
 * @remark The pattern is defined by pattern argument, taking pattern_len LSBits.
 * @remark In Tx, the data sent over the air is defined by the pattern and nb_repeat repetitions.
 * @remark In Rx, the pattern to be detected is built from the pattern_len LSBits of pattern, repeated until the length
 * matches detect_len
 *
 * @param [in] context Chip implementation context
 * @param [in] preamble Structure holding the preamble configuration
 *
 * @returns Operation status
 */
lr20xx_status_t lr20xx_radio_advanced_set_preamble( const void*                             context,
                                                    const lr20xx_radio_advanced_preamble_t* preamble );

/*!
 * @brief Set the Start of Frame Delimiter (SFD)
 *
 * @remark The SFD, if any, is sent after the preamble.
 *
 * @param [in] context Chip implementation context
 * @param [in] pattern SFD pattern, sent MSB first over the air
 * @param [in] len_in_bit SFD length in bit. Possible values in [0:32]
 *
 * @returns Operation status
 */
lr20xx_status_t lr20xx_radio_advanced_set_sfd( const void* context, const uint32_t pattern, uint8_t len_in_bit );

/*!
 * @brief Set content and length of the sync word
 *
 * @param [in] context Chip implementation context
 * @param [in] syncword Syncword Array holding the syncword value. It is up to the caller that this array holds at least
 * LR20XX_RADIO_ADVANCED_SYNCWORD_LENGTH bytes, even if \p len_in_bit is not 64
 * @param [in] bit_order Syncword bit transmission order over the air - To be compatible with SX126x/SX128x/LR11xx: \p
 * bit_order = 1
 * @param [in] len_in_bit Syncword length in bit - 0 to disable, or in range [8:64]
 *
 * @returns Operation status
 */
lr20xx_status_t lr20xx_radio_advanced_set_syncword( const void*   context,
                                                    const uint8_t syncword[LR20XX_RADIO_ADVANCED_SYNCWORD_LENGTH],
                                                    lr20xx_radio_advanced_bit_order_t bit_order, uint8_t len_in_bit );

/*!
 * @brief Set the postamble configuration
 *
 * @param [in] context Chip implementation context
 * @param [in] postamble Structure holding the postamble configuration
 *
 * @returns Operation status
 */
lr20xx_status_t lr20xx_radio_advanced_set_postamble( const void*                              context,
                                                     const lr20xx_radio_advanced_postamble_t* postamble );

/*!
 * @brief Configure the CRC
 *
 * @param [in] context Chip implementation context
 * @param [in] cfg Structure holding the CRC configuration
 *
 * @returns Operation status
 */
lr20xx_status_t lr20xx_radio_advanced_set_crc( const void* context, const lr20xx_radio_advanced_crc_cfg_t* cfg );

/*!
 * @brief Set the data whitening configuration
 *
 * @param [in] context Chip implementation context
 * @param [in] cfg Structure holding the data whitening configuration
 *
 * @returns Operation status
 */
lr20xx_status_t lr20xx_radio_advanced_set_whitening( const void*                                  context,
                                                     const lr20xx_radio_advanced_whitening_cfg_t* cfg );

/*!
 * @brief Set the payload parameters
 *
 * @param [in] context Chip implementation context
 * @param [in] params Structure holding the parameters of the payload
 *
 * @returns Operation status
 */
lr20xx_status_t lr20xx_radio_advanced_set_payload_params( const void*                                   context,
                                                          const lr20xx_radio_advanced_payload_params_t* params );

/*!
 * @brief Set the spreading parameters
 *
 * @remark The spreading operation consists in replacing each bit by a sequence configured by this command.
 *
 * @param [in] context Chip implementation context
 * @param [in] params Structure holding the spreading parameters
 *
 * @returns Operation status
 */
lr20xx_status_t lr20xx_radio_advanced_set_spreading_params( const void*                                  context,
                                                            const lr20xx_radio_advanced_spreading_cfg_t* params );

/*!
 * @brief Set the address filtering parameters
 *
 * @param [in] context Chip implementation context
 * @param [in] params Structure holding the address filtering parameters
 *
 * @returns Operation status
 */
lr20xx_status_t lr20xx_radio_advanced_set_addr_filtering( const void*                                       context,
                                                          const lr20xx_radio_advanced_addr_filtering_cfg_t* params );

/*!
 * @brief Set the address filtering addresses
 *
 * @param [in] context Chip implementation context
 * @param [in] addr_node Node address used for filtering
 * @param [in] addr_broadcast Broadcast address used for filtering
 *
 * @returns Operation status
 */
lr20xx_status_t lr20xx_radio_advanced_set_addr( const void* context, const uint32_t addr_node,
                                                const uint32_t addr_broadcast );

/*!
 * @brief Set the modulation type
 *
 * @param [in] context Chip implementation context
 * @param [in] modulation Modulation type
 *
 * @returns Operation status
 */
lr20xx_status_t lr20xx_radio_advanced_set_modulation_type( const void*                             context,
                                                           lr20xx_radio_advanced_modulation_type_t modulation );

/*!
 * @brief Set the modulation parameters
 *
 * @param [in] context Chip implementation context
 * @param [in] mod_params Modulation parameters
 *
 * @returns Operation status
 */
lr20xx_status_t lr20xx_radio_advanced_set_mod_params( const void*                               context,
                                                      const lr20xx_radio_advanced_mod_params_t* mod_params );

/*!
 * @brief Set the protocol-dependent parameters
 *
 * @param [in] context Chip implementation context
 * @param [in] params Structure holding the packet controller parameters
 *
 * @returns Operation status
 */
lr20xx_status_t lr20xx_radio_advanced_set_pkt_ctrl( const void*                                 context,
                                                    const lr20xx_radio_advanced_pkt_ctrl_cfg_t* params );

/*!
 * @brief Get the Rx statistics
 *
 * @remark The statistics are reset on Power-On Reset (POR), when entering sleep mode without retention or when calling
 * @ref lr20xx_radio_common_reset_rx_stats
 *
 * @param [in] context Chip implementation context
 * @param [out] stats Rx statistics
 *
 * @returns Operation status
 */
lr20xx_status_t lr20xx_radio_advanced_get_rx_stats( const void* context, lr20xx_radio_advanced_rx_stats_t* stats );

/*!
 * @brief Get status of the last received packet
 *
 * @param [in] context Chip implementation context
 * @param [out] pkt_status Packet status
 *
 * @returns Operation status
 */
lr20xx_status_t lr20xx_radio_advanced_get_pkt_status( const void*                         context,
                                                      lr20xx_radio_advanced_pkt_status_t* pkt_status );

#ifdef __cplusplus
}
#endif

#endif  // LR20XX_RADIO_ADVANCED_H

/* --- EOF ------------------------------------------------------------------ */

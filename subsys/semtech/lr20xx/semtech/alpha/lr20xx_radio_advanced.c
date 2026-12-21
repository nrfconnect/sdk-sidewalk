/*!
 * @file      lr20xx_radio_advanced.c
 *
 * @brief     Radio advanced driver implementation for LR20XX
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

#include "lr20xx_radio_advanced.h"
#include "lr20xx_hal.h"
#include "lr20xx_radio_common.h"

/*
 * -----------------------------------------------------------------------------
 * --- PRIVATE MACROS-----------------------------------------------------------
 */

#define LR20XX_RADIO_ADVANCED_SET_PREAMBLE_CMD_LENGTH ( 2 + 5 )
#define LR20XX_RADIO_ADVANCED_SET_SFD_CMD_LENGTH ( 2 + 5 )
#define LR20XX_RADIO_ADVANCED_SET_SYNCWORD_CMD_LENGTH ( 2 + 9 )
#define LR20XX_RADIO_ADVANCED_SET_POSTAMBLE_CMD_LENGTH ( 2 + 3 )
#define LR20XX_RADIO_ADVANCED_SET_CRC_CMD_LENGTH ( 2 + 9 )
#define LR20XX_RADIO_ADVANCED_SET_WHITENING_CMD_LENGTH ( 2 + 4 )
#define LR20XX_RADIO_ADVANCED_SET_PAYLOAD_PARAMS_CMD_LENGTH ( 2 + 3 )
#define LR20XX_RADIO_ADVANCED_SET_SPREADING_PARAMS_CMD_LENGTH ( 2 + 4 )
#define LR20XX_RADIO_ADVANCED_SET_ADDR_FILTERING_CMD_LENGTH ( 2 + 3 )
#define LR20XX_RADIO_ADVANCED_SET_ADDR_CMD_LENGTH ( 2 + 8 )
#define LR20XX_RADIO_ADVANCED_SET_MOD_TYPE_CMD_LENGTH ( 2 + 1 )
#define LR20XX_RADIO_ADVANCED_SET_MOD_PARAMS_CMD_LENGTH ( 2 + 9 )
#define LR20XX_RADIO_ADVANCED_SET_PKT_CTRL_CMD_LENGTH ( 2 + 2 )
#define LR20XX_RADIO_ADVANCED_GET_RX_STATS_CMD_LENGTH ( 2 )
#define LR20XX_RADIO_ADVANCED_GET_PKT_STATUS_CMD_LENGTH ( 2 )

#define LR20XX_RADIO_ADVANCED_PKT_TYPE ( 0x01 )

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
    LR20XX_RADIO_ADVANCED_SET_PREAMBLE_OC          = 0x0230,
    LR20XX_RADIO_ADVANCED_SET_SFD_OC               = 0x0231,
    LR20XX_RADIO_ADVANCED_SET_SYNCWORD_OC          = 0x0232,
    LR20XX_RADIO_ADVANCED_SET_POSTAMBLE_OC         = 0x0233,
    LR20XX_RADIO_ADVANCED_SET_HEADER_OC            = 0x0234,
    LR20XX_RADIO_ADVANCED_SET_CRC_OC               = 0x0235,
    LR20XX_RADIO_ADVANCED_SET_WHITENING_OC         = 0x0236,
    LR20XX_RADIO_ADVANCED_SET_PAYLOAD_PARAMS_OC    = 0x0237,
    LR20XX_RADIO_ADVANCED_SET_SPREADING_OC         = 0x0238,
    LR20XX_RADIO_ADVANCED_SET_ADDRESS_FILTERING_OC = 0x0239,
    LR20XX_RADIO_ADVANCED_SET_ADDRESS_OC           = 0x023A,
    LR20XX_RADIO_ADVANCED_SET_MOD_TYPE_OC          = 0x023B,
    LR20XX_RADIO_ADVANCED_SET_MOD_PARAMS_OC        = 0x023C,
    LR20XX_RADIO_ADVANCED_SET_PKT_CTRL_OC          = 0x023D,
    LR20XX_RADIO_ADVANCED_GET_RX_STATS_OC          = 0x023E,
    LR20XX_RADIO_ADVANCED_GET_PKT_STATUS_OC        = 0x023F,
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

lr20xx_status_t lr20xx_radio_advanced_set_packet_type( const void* context )
{
    return lr20xx_radio_common_set_pkt_type( context, LR20XX_RADIO_ADVANCED_PKT_TYPE );
}

lr20xx_status_t lr20xx_radio_advanced_set_preamble( const void*                             context,
                                                    const lr20xx_radio_advanced_preamble_t* preamble )
{
    const uint8_t cbuffer[LR20XX_RADIO_ADVANCED_SET_PREAMBLE_CMD_LENGTH] = {
        ( uint8_t ) ( LR20XX_RADIO_ADVANCED_SET_PREAMBLE_OC >> 8 ),
        ( uint8_t ) ( LR20XX_RADIO_ADVANCED_SET_PREAMBLE_OC >> 0 ),
        preamble->pattern,
        ( preamble->pattern_length_in_bit << 4 ) +
            ( ( preamble->is_pattern_inverted_wrt_syncword == true ) ? 0x01 : 0x00 ),
        ( uint8_t ) ( preamble->nb_repeat >> 8 ) & 0x0F,
        ( uint8_t ) preamble->nb_repeat,
        preamble->detect_length,
    };

    return ( lr20xx_status_t ) lr20xx_hal_write( context, cbuffer, LR20XX_RADIO_ADVANCED_SET_PREAMBLE_CMD_LENGTH, 0,
                                                 0 );
}

lr20xx_status_t lr20xx_radio_advanced_set_sfd( const void* context, const uint32_t pattern, uint8_t len_in_bit )
{
    const uint8_t cbuffer[LR20XX_RADIO_ADVANCED_SET_SFD_CMD_LENGTH] = {
        ( uint8_t ) ( LR20XX_RADIO_ADVANCED_SET_SFD_OC >> 8 ),
        ( uint8_t ) ( LR20XX_RADIO_ADVANCED_SET_SFD_OC >> 0 ),
        ( uint8_t ) ( pattern >> 24 ),
        ( uint8_t ) ( pattern >> 16 ),
        ( uint8_t ) ( pattern >> 8 ),
        ( uint8_t ) ( pattern >> 0 ),
        len_in_bit,
    };

    return ( lr20xx_status_t ) lr20xx_hal_write( context, cbuffer, LR20XX_RADIO_ADVANCED_SET_SFD_CMD_LENGTH, 0, 0 );
}

lr20xx_status_t lr20xx_radio_advanced_set_syncword( const void*   context,
                                                    const uint8_t syncword[LR20XX_RADIO_ADVANCED_SYNCWORD_LENGTH],
                                                    lr20xx_radio_advanced_bit_order_t bit_order, uint8_t len_in_bit )
{
    const uint8_t cbuffer[LR20XX_RADIO_ADVANCED_SET_SYNCWORD_CMD_LENGTH] = {
        ( uint8_t ) ( LR20XX_RADIO_ADVANCED_SET_SYNCWORD_OC >> 8 ),
        ( uint8_t ) ( LR20XX_RADIO_ADVANCED_SET_SYNCWORD_OC >> 0 ),
        syncword[0],
        syncword[1],
        syncword[2],
        syncword[3],
        syncword[4],
        syncword[5],
        syncword[6],
        syncword[7],
        ( ( ( uint8_t ) bit_order ) << 7 ) + len_in_bit,
    };

    return ( lr20xx_status_t ) lr20xx_hal_write( context, cbuffer, LR20XX_RADIO_ADVANCED_SET_SYNCWORD_CMD_LENGTH, 0,
                                                 0 );
}

lr20xx_status_t lr20xx_radio_advanced_set_postamble( const void*                              context,
                                                     const lr20xx_radio_advanced_postamble_t* postamble )
{
    const uint8_t cbuffer[LR20XX_RADIO_ADVANCED_SET_POSTAMBLE_CMD_LENGTH] = {
        ( uint8_t ) ( LR20XX_RADIO_ADVANCED_SET_POSTAMBLE_OC >> 8 ),
        ( uint8_t ) ( LR20XX_RADIO_ADVANCED_SET_POSTAMBLE_OC >> 0 ),
        ( uint8_t ) postamble->nb_repeat,
        ( ( ( uint8_t ) postamble->position ) << 5 ) +
            ( ( postamble->is_pattern_inverted == true ) ? ( 0x01 << 4 ) : 0x00 ) + postamble->pattern_length_in_bit,
        postamble->pattern,
    };

    return ( lr20xx_status_t ) lr20xx_hal_write( context, cbuffer, LR20XX_RADIO_ADVANCED_SET_POSTAMBLE_CMD_LENGTH, 0,
                                                 0 );
}

lr20xx_status_t lr20xx_radio_advanced_set_crc( const void* context, const lr20xx_radio_advanced_crc_cfg_t* cfg )
{
    const uint8_t cbuffer[LR20XX_RADIO_ADVANCED_SET_CRC_CMD_LENGTH] = {
        ( uint8_t ) ( LR20XX_RADIO_ADVANCED_SET_CRC_OC >> 8 ),
        ( uint8_t ) ( LR20XX_RADIO_ADVANCED_SET_CRC_OC >> 0 ),
        ( ( ( uint8_t ) cfg->crc ) << 7 ) + ( ( cfg->is_crc_skipped_from_rx_bit_stream == true ) ? ( 0x01 << 6 ) : 0 ) +
            ( ( cfg->is_crc_inverted == true ) ? ( 0x01 << 5 ) : 0 ) + ( ( ( uint8_t ) cfg->bit_order ) << 4 ) +
            ( ( uint8_t ) cfg->field << 2 ) + ( uint8_t ) cfg->length,
        ( uint8_t ) ( cfg->polynomial >> 24 ),
        ( uint8_t ) ( cfg->polynomial >> 16 ),
        ( uint8_t ) ( cfg->polynomial >> 8 ),
        ( uint8_t ) ( cfg->polynomial >> 0 ),
        ( uint8_t ) ( cfg->init >> 24 ),
        ( uint8_t ) ( cfg->init >> 16 ),
        ( uint8_t ) ( cfg->init >> 8 ),
        ( uint8_t ) ( cfg->init >> 0 ),
    };

    return ( lr20xx_status_t ) lr20xx_hal_write( context, cbuffer, LR20XX_RADIO_ADVANCED_SET_CRC_CMD_LENGTH, 0, 0 );
}

lr20xx_status_t lr20xx_radio_advanced_set_whitening( const void*                                  context,
                                                     const lr20xx_radio_advanced_whitening_cfg_t* cfg )
{
    const uint8_t cbuffer[LR20XX_RADIO_ADVANCED_SET_WHITENING_CMD_LENGTH] = {
        ( uint8_t ) ( LR20XX_RADIO_ADVANCED_SET_WHITENING_OC >> 8 ),
        ( uint8_t ) ( LR20XX_RADIO_ADVANCED_SET_WHITENING_OC >> 0 ),
        ( ( uint8_t ) cfg->step << 6 ) + ( ( uint8_t ) cfg->field << 4 ) + cfg->lfsr_bit_index,
        ( uint8_t ) ( cfg->init >> 4 ),
        ( uint8_t ) ( cfg->init << 4 ) + ( uint8_t ) ( cfg->polynomial >> 8 ),
        ( uint8_t ) cfg->polynomial,
    };

    return ( lr20xx_status_t ) lr20xx_hal_write( context, cbuffer, LR20XX_RADIO_ADVANCED_SET_WHITENING_CMD_LENGTH, 0,
                                                 0 );
}

lr20xx_status_t lr20xx_radio_advanced_set_payload_params( const void*                                   context,
                                                          const lr20xx_radio_advanced_payload_params_t* params )
{
    const uint8_t cbuffer[LR20XX_RADIO_ADVANCED_SET_PAYLOAD_PARAMS_CMD_LENGTH] = {
        ( uint8_t ) ( LR20XX_RADIO_ADVANCED_SET_PAYLOAD_PARAMS_OC >> 8 ),
        ( uint8_t ) ( LR20XX_RADIO_ADVANCED_SET_PAYLOAD_PARAMS_OC >> 0 ),
        ( ( ( uint8_t ) params->data_encoding ) << 2 ) + ( ( ( uint8_t ) params->payload_length_unit ) << 1 ) +
            ( uint8_t ) params->bit_order,
        ( uint8_t ) ( params->payload_length >> 8 ),
        ( uint8_t ) ( params->payload_length >> 0 ),
    };

    return ( lr20xx_status_t ) lr20xx_hal_write( context, cbuffer, LR20XX_RADIO_ADVANCED_SET_PAYLOAD_PARAMS_CMD_LENGTH,
                                                 0, 0 );
}

lr20xx_status_t lr20xx_radio_advanced_set_spreading_params( const void*                                  context,
                                                            const lr20xx_radio_advanced_spreading_cfg_t* params )
{
    const uint8_t cbuffer[LR20XX_RADIO_ADVANCED_SET_SPREADING_PARAMS_CMD_LENGTH] = {
        ( uint8_t ) ( LR20XX_RADIO_ADVANCED_SET_SPREADING_OC >> 8 ),
        ( uint8_t ) ( LR20XX_RADIO_ADVANCED_SET_SPREADING_OC >> 0 ),
        ( ( ( uint8_t ) params->polarity ) << 5 ) + params->fields,
        ( params->pattern_len << 4 ) + ( uint8_t ) params->pattern,
        ( uint8_t ) ( params->custom_pattern >> 8 ),
        ( uint8_t ) ( params->custom_pattern >> 0 ),
    };

    return ( lr20xx_status_t ) lr20xx_hal_write( context, cbuffer,
                                                 LR20XX_RADIO_ADVANCED_SET_SPREADING_PARAMS_CMD_LENGTH, 0, 0 );
}

lr20xx_status_t lr20xx_radio_advanced_set_addr_filtering( const void*                                       context,
                                                          const lr20xx_radio_advanced_addr_filtering_cfg_t* params )
{
    const uint8_t cbuffer[LR20XX_RADIO_ADVANCED_SET_ADDR_FILTERING_CMD_LENGTH] = {
        ( uint8_t ) ( LR20XX_RADIO_ADVANCED_SET_ADDRESS_FILTERING_OC >> 8 ),
        ( uint8_t ) ( LR20XX_RADIO_ADVANCED_SET_ADDRESS_FILTERING_OC >> 0 ),
        ( ( params->abort_on_error == true ) ? ( 0x01 << 2 ) : 0x00 ) + ( uint8_t ) params->length,
        params->position,
        ( params->addr_broadcast_en << 4 ) + ( params->addr_node_en << 0 ),
    };

    return ( lr20xx_status_t ) lr20xx_hal_write( context, cbuffer, LR20XX_RADIO_ADVANCED_SET_ADDR_FILTERING_CMD_LENGTH,
                                                 0, 0 );
}

lr20xx_status_t lr20xx_radio_advanced_set_addr( const void* context, const uint32_t addr_node,
                                                const uint32_t addr_broadcast )
{
    const uint8_t cbuffer[LR20XX_RADIO_ADVANCED_SET_ADDR_CMD_LENGTH] = {
        ( uint8_t ) ( LR20XX_RADIO_ADVANCED_SET_ADDRESS_OC >> 8 ),
        ( uint8_t ) ( LR20XX_RADIO_ADVANCED_SET_ADDRESS_OC >> 0 ),
        ( uint8_t ) ( addr_node >> 24 ),
        ( uint8_t ) ( addr_node >> 16 ),
        ( uint8_t ) ( addr_node >> 8 ),
        ( uint8_t ) ( addr_node >> 0 ),
        ( uint8_t ) ( addr_broadcast >> 24 ),
        ( uint8_t ) ( addr_broadcast >> 16 ),
        ( uint8_t ) ( addr_broadcast >> 8 ),
        ( uint8_t ) ( addr_broadcast >> 0 ),
    };

    return ( lr20xx_status_t ) lr20xx_hal_write( context, cbuffer, LR20XX_RADIO_ADVANCED_SET_ADDR_CMD_LENGTH, 0, 0 );
}

lr20xx_status_t lr20xx_radio_advanced_set_modulation_type( const void*                             context,
                                                           lr20xx_radio_advanced_modulation_type_t modulation )
{
    const uint8_t cbuffer[LR20XX_RADIO_ADVANCED_SET_MOD_TYPE_CMD_LENGTH] = {
        ( uint8_t ) ( LR20XX_RADIO_ADVANCED_SET_MOD_TYPE_OC >> 8 ),
        ( uint8_t ) ( LR20XX_RADIO_ADVANCED_SET_MOD_TYPE_OC >> 0 ),
        ( uint8_t ) modulation,
    };

    return ( lr20xx_status_t ) lr20xx_hal_write( context, cbuffer, LR20XX_RADIO_ADVANCED_SET_MOD_TYPE_CMD_LENGTH, 0,
                                                 0 );
}

lr20xx_status_t lr20xx_radio_advanced_set_mod_params( const void*                               context,
                                                      const lr20xx_radio_advanced_mod_params_t* mod_params )
{
    const uint8_t cbuffer[LR20XX_RADIO_ADVANCED_SET_MOD_PARAMS_CMD_LENGTH] = {
        ( uint8_t ) ( LR20XX_RADIO_ADVANCED_SET_MOD_PARAMS_OC >> 8 ),
        ( uint8_t ) ( LR20XX_RADIO_ADVANCED_SET_MOD_PARAMS_OC >> 0 ),
        ( ( uint8_t ) mod_params->br_unit << 7 ) + ( uint8_t ) ( mod_params->bitrate >> 24 ),
        ( uint8_t ) ( mod_params->bitrate >> 16 ),
        ( uint8_t ) ( mod_params->bitrate >> 8 ),
        ( uint8_t ) ( mod_params->bitrate >> 0 ),
        ( uint8_t ) ( mod_params->fdev_in_hz >> 16 ),
        ( uint8_t ) ( mod_params->fdev_in_hz >> 8 ),
        ( uint8_t ) ( mod_params->fdev_in_hz >> 0 ),
        ( uint8_t ) mod_params->rx_bw,
        ( uint8_t ) mod_params->shape_filter,
    };

    return ( lr20xx_status_t ) lr20xx_hal_write( context, cbuffer, LR20XX_RADIO_ADVANCED_SET_MOD_PARAMS_CMD_LENGTH, 0,
                                                 0 );
}

lr20xx_status_t lr20xx_radio_advanced_set_pkt_ctrl( const void*                                 context,
                                                    const lr20xx_radio_advanced_pkt_ctrl_cfg_t* params )
{
    const uint8_t cbuffer[LR20XX_RADIO_ADVANCED_SET_PKT_CTRL_CMD_LENGTH] = {
        ( uint8_t ) ( LR20XX_RADIO_ADVANCED_SET_PKT_CTRL_OC >> 8 ),
        ( uint8_t ) ( LR20XX_RADIO_ADVANCED_SET_PKT_CTRL_OC >> 0 ),
        ( uint8_t ) params->standard,
        ( ( params->is_interleaver_en == true ) ? ( 0x01 << 5 ) : 0x00 ) +
            ( ( params->is_cc_bit_swapped == true ) ? ( 0x01 << 4 ) : 0x00 ) + ( params->diff_init << 2 ) +
            ( uint8_t ) params->diff_coding_mode,
    };

    return ( lr20xx_status_t ) lr20xx_hal_write( context, cbuffer, LR20XX_RADIO_ADVANCED_SET_PKT_CTRL_CMD_LENGTH, 0,
                                                 0 );
}

lr20xx_status_t lr20xx_radio_advanced_get_rx_stats( const void* context, lr20xx_radio_advanced_rx_stats_t* stats )
{
    uint8_t       rbuffer[6]                                             = { 0 };
    const uint8_t cbuffer[LR20XX_RADIO_ADVANCED_GET_RX_STATS_CMD_LENGTH] = {
        ( uint8_t ) ( LR20XX_RADIO_ADVANCED_GET_RX_STATS_OC >> 8 ),
        ( uint8_t ) ( LR20XX_RADIO_ADVANCED_GET_RX_STATS_OC >> 0 ),
    };

    const lr20xx_hal_status_t status =
        lr20xx_hal_read( context, cbuffer, LR20XX_RADIO_ADVANCED_GET_RX_STATS_CMD_LENGTH, rbuffer, 6 );

    if( status == LR20XX_HAL_STATUS_OK )
    {
        stats->pkt_rx    = ( ( uint16_t ) rbuffer[0] << 8 ) + ( ( uint16_t ) rbuffer[1] << 0 );
        stats->error_crc = ( ( uint16_t ) rbuffer[2] << 8 ) + ( ( uint16_t ) rbuffer[3] << 0 );
        stats->error_len = ( ( uint16_t ) rbuffer[4] << 8 ) + ( ( uint16_t ) rbuffer[5] << 0 );
    }

    return ( lr20xx_status_t ) status;
}

lr20xx_status_t lr20xx_radio_advanced_get_pkt_status( const void*                         context,
                                                      lr20xx_radio_advanced_pkt_status_t* pkt_status )
{
    uint8_t       rbuffer[14]                                              = { 0 };
    const uint8_t cbuffer[LR20XX_RADIO_ADVANCED_GET_PKT_STATUS_CMD_LENGTH] = {
        ( uint8_t ) ( LR20XX_RADIO_ADVANCED_GET_PKT_STATUS_OC >> 8 ),
        ( uint8_t ) ( LR20XX_RADIO_ADVANCED_GET_PKT_STATUS_OC >> 0 ),
    };

    const lr20xx_hal_status_t status =
        lr20xx_hal_read( context, cbuffer, LR20XX_RADIO_ADVANCED_GET_PKT_STATUS_CMD_LENGTH, rbuffer, 14 );

    if( status == LR20XX_HAL_STATUS_OK )
    {
        pkt_status->packet_length   = ( ( ( uint16_t ) rbuffer[0] ) << 8 ) + ( ( uint16_t ) rbuffer[1] );
        pkt_status->received_header = ( ( uint32_t ) rbuffer[2] << 24 ) + ( ( uint32_t ) rbuffer[3] << 16 ) +
                                      ( ( uint32_t ) rbuffer[4] << 8 ) + ( ( uint32_t ) rbuffer[5] << 0 );
        pkt_status->addr_match  = rbuffer[6];
        pkt_status->crc_cnt     = rbuffer[7] >> 3;
        pkt_status->syncword_id = ( rbuffer[7] >> 2 ) & 0x01;
        pkt_status->crc_error   = ( ( uint32_t ) ( rbuffer[7] & 0x01 ) << 16 ) + ( ( uint32_t ) rbuffer[8] << 8 ) +
                                ( ( uint32_t ) rbuffer[9] << 0 );
        pkt_status->rssi_avg_in_dbm          = -( ( int16_t ) rbuffer[10] );
        pkt_status->rssi_sync_in_dbm         = -( ( int16_t ) rbuffer[11] );
        pkt_status->rssi_avg_half_dbm_count  = ( rbuffer[12] >> 2 ) & 0x01;
        pkt_status->rssi_sync_half_dbm_count = ( rbuffer[12] >> 0 ) & 0x01;
        pkt_status->link_quality_indicator   = rbuffer[13];
    }

    return ( lr20xx_status_t ) status;
}

/*
 * -----------------------------------------------------------------------------
 * --- PRIVATE FUNCTIONS DEFINITION --------------------------------------------
 */

/* --- EOF ------------------------------------------------------------------ */

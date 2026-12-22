/*!
 * @file      lr20xx_radio_advanced_types.h
 *
 * @brief     Radio common driver types for LR20XX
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

#ifndef LR20XX_RADIO_ADVANCED_TYPES_H
#define LR20XX_RADIO_ADVANCED_TYPES_H

#ifdef __cplusplus
extern "C" {
#endif

/*
 * -----------------------------------------------------------------------------
 * --- DEPENDENCIES ------------------------------------------------------------
 */

#include <stdint.h>
#include <stdbool.h>
#include "lr20xx_radio_fsk_common_types.h"

/*
 * -----------------------------------------------------------------------------
 * --- PUBLIC MACROS -----------------------------------------------------------
 */

/*!
 * @brief Syncword length in byte
 */
#define LR20XX_RADIO_ADVANCED_SYNCWORD_LENGTH 8

/*
 * -----------------------------------------------------------------------------
 * --- PUBLIC CONSTANTS --------------------------------------------------------
 */

/*
 * -----------------------------------------------------------------------------
 * --- PUBLIC TYPES ------------------------------------------------------------
 */

/*!
 * @brief Bit order definition
 */
typedef enum lr20xx_radio_advanced_bit_order_e
{
    LR20XX_RADIO_ADVANCED_BIT_ORDER_LSBF = 0x00,
    LR20XX_RADIO_ADVANCED_BIT_ORDER_MSBF = 0x01,
} lr20xx_radio_advanced_bit_order_t;

/*!
 * @brief Length unit definition
 */
typedef enum lr20xx_radio_advanced_length_unit_e
{
    LR20XX_RADIO_ADVANCED_LENGTH_UNIT_BIT  = 0x00,
    LR20XX_RADIO_ADVANCED_LENGTH_UNIT_BYTE = 0x01,
} lr20xx_radio_advanced_length_unit_t;

/*!
 * @brief Postamble position
 */
typedef enum lr20xx_radio_advanced_postamble_position_e
{
    LR20XX_RADIO_ADVANCED_POSTAMBLE_POSITION_AFTER_SYNCWORD = 0x00,
    LR20XX_RADIO_ADVANCED_POSTAMBLE_POSITION_AFTER_EOF      = 0x01,
} lr20xx_radio_advanced_postamble_position_t;

/*!
 * @brief CRC selector
 */
typedef enum lr20xx_radio_advanced_crc_e
{
    LR20XX_RADIO_ADVANCED_CRC_MAIN = 0x00,  //!< CRC main
    LR20XX_RADIO_ADVANCED_CRC_ALT  = 0x01,  //!< CRC alternate
} lr20xx_radio_advanced_crc_t;

/*!
 * @brief CRC field computation
 */
typedef enum lr20xx_radio_advanced_crc_field_e
{
    LR20XX_RADIO_ADVANCED_CRC_FIELD_NONE           = 0x00,  //!< No CRC
    LR20XX_RADIO_ADVANCED_CRC_FIELD_PAYLOAD        = 0x01,  //!< CRC computed over the payload
    LR20XX_RADIO_ADVANCED_CRC_FIELD_HEADER_PAYLOAD = 0x02,  //!< CRC computed over the header & the payload
    LR20XX_RADIO_ADVANCED_CRC_FIELD_SYNCWORD_HEADER_PAYLOAD =
        0x03,  //!< CRC computed over the syncword, the header & the payload
} lr20xx_radio_advanced_crc_field_t;

/*!
 * @brief CRC field computation
 */
typedef enum lr20xx_radio_advanced_crc_length_e
{
    LR20XX_RADIO_ADVANCED_CRC_LENGTH_1_BYTE  = 0x00,
    LR20XX_RADIO_ADVANCED_CRC_LENGTH_2_BYTES = 0x01,
    LR20XX_RADIO_ADVANCED_CRC_LENGTH_3_BYTES = 0x02,
    LR20XX_RADIO_ADVANCED_CRC_LENGTH_4_BYTES = 0x03,
} lr20xx_radio_advanced_crc_length_t;

/*!
 * @brief Data whitening step selection
 */
typedef enum lr20xx_radio_advanced_whitening_step_e
{
    LR20XX_RADIO_ADVANCED_WHITENING_STEP_BEFORE_CRC_COMPUTATION =
        0x00,  //!< Data whitening applied before CRC computation
    LR20XX_RADIO_ADVANCED_WHITENING_STEP_AFTER_CRC_COMPUTATION =
        0x01,                                                    //!< Data whitening applied after CRC computation
    LR20XX_RADIO_ADVANCED_WHITENING_STEP_AFTER_ENCODING = 0x02,  //!< Data whitening applied after data encoding
} lr20xx_radio_advanced_whitening_step_t;

/*!
 * @brief Data whitening field selection
 */
typedef enum lr20xx_radio_advanced_whitening_field_e
{
    LR20XX_RADIO_ADVANCED_WHITENING_FIELD_NONE           = 0x00,  //!< No data whitening
    LR20XX_RADIO_ADVANCED_WHITENING_FIELD_PAYLOAD        = 0x01,  //!< Data whitening applied on payload
    LR20XX_RADIO_ADVANCED_WHITENING_FIELD_HEADER_PAYLOAD = 0x02,  //!< Data whitening applied on header and payload
} lr20xx_radio_advanced_whitening_field_t;

/*!
 * @brief Data encoding
 */
typedef enum lr20xx_radio_advanced_data_encoding_e
{
    LR20XX_RADIO_ADVANCED_ENCODING_NONE             = 0x00,  //!< No data encoding
    LR20XX_RADIO_ADVANCED_ENCODING_HAMMING_7_4      = 0x01,  //!< Hamming 7-4
    LR20XX_RADIO_ADVANCED_ENCODING_REP_BY_3         = 0x02,  //!< Repetition by 3
    LR20XX_RADIO_ADVANCED_ENCODING_BCH_CODE_15_10   = 0x03,  //!< BCH code 15-10
    LR20XX_RADIO_ADVANCED_ENCODING_CONV_CONST_LEN_4 = 0x04,  //!< Convolutional code with constraint length 4
    LR20XX_RADIO_ADVANCED_ENCODING_CONV_REC_CONST_LEN_4 =
        0x05,  //!< Convolutional code recursive with constraint length 4
    LR20XX_RADIO_ADVANCED_ENCODING_CONV_CONST_LEN_7_CR_1_2 =
        0x06,  //!< Convolutional code with constraint length 7, code rate 1/2
    LR20XX_RADIO_ADVANCED_ENCODING_CONV_CONST_LEN_7_CR_3_4 =
        0x07,  //!< Convolutional code with constraint length 7 with puncture for code rate 3/4
} lr20xx_radio_advanced_data_encoding_t;

/*!
 * @brief Spreading polarity
 */
typedef enum lr20xx_radio_advanced_spreading_polarity_e
{
    LR20XX_RADIO_ADVANCED_SPREADING_POLARITY_NOT_INVERTED = 0x00,  //!<
    LR20XX_RADIO_ADVANCED_SPREADING_POLARITY_INVERTED     = 0x01,  //!<
} lr20xx_radio_advanced_spreading_polarity_t;

/*!
 * @brief Spreading field flags
 */
enum lr20xx_radio_advanced_spreading_field_e
{
    LR20XX_RADIO_ADVANCED_SPREADING_FIELD_POSTAMBLE = 0x10,  //!< Enable spreading on postamble
    LR20XX_RADIO_ADVANCED_SPREADING_FIELD_PAYLOAD   = 0x08,  //!< Enable spreading on payload
    LR20XX_RADIO_ADVANCED_SPREADING_FIELD_HEADER    = 0x04,  //!< Enable spreading on header
    LR20XX_RADIO_ADVANCED_SPREADING_FIELD_SYNCWORD  = 0x02,  //!< Enable spreading on syncword
    LR20XX_RADIO_ADVANCED_SPREADING_FIELD_PREAMBLE  = 0x01,  //!< Enable spreading on preamble
};

/*!
 * @brief Spreading pattern
 */
typedef enum lr20xx_radio_advanced_spreading_pattern_e
{
    LR20XX_RADIO_ADVANCED_SPREADING_PATTERN_BASIC_REPETITION = 0x00,  //!< Basic repetition
    LR20XX_RADIO_ADVANCED_SPREADING_PATTERN_0011             = 0x01,  //!< Spreading 0011
    LR20XX_RADIO_ADVANCED_SPREADING_PATTERN_MANCHESTER_01    = 0x02,  //!< Manchester coding 01
    LR20XX_RADIO_ADVANCED_SPREADING_PATTERN_3_OUT_OF_6       = 0x04,  //!< Spreading 3 out of 6
    LR20XX_RADIO_ADVANCED_SPREADING_PATTERN_CUSTOM           = 0x05,  //!< Custom pattern
    LR20XX_RADIO_ADVANCED_SPREADING_PATTERN_PN16             = 0x06,  //!< Spreading by a PN16
    LR20XX_RADIO_ADVANCED_SPREADING_PATTERN_PN32             = 0x07,  //!< Spreading by a PN32
} lr20xx_radio_advanced_spreading_pattern_t;

/*!
 * @brief Address filtering length
 */
typedef enum lr20xx_radio_advanced_addr_filtering_length_e
{
    LR20XX_RADIO_ADVANCED_ADDR_FILTERING_LENGTH_8_BITS  = 0x00,  //!< Filtering up to 8 8-bit addresses
    LR20XX_RADIO_ADVANCED_ADDR_FILTERING_LENGTH_16_BITS = 0x01,  //!< Filtering up to 4 16-bit addresses
    LR20XX_RADIO_ADVANCED_ADDR_FILTERING_LENGTH_32_BITS = 0x02,  //!< Filtering up to 2 32-bit addresses
    LR20XX_RADIO_ADVANCED_ADDR_FILTERING_LENGTH_64_BITS = 0x03,  //!< Filtering up to 1 64-bit addresses
} lr20xx_radio_advanced_addr_filtering_length_t;

/*!
 * @brief ?
 */
enum lr20xx_radio_advanced_addr_filtering_enable_e
{
    LR20XX_RADIO_ADVANCED_ADDR_FILTERING_BYTE_0 = 0x01,  //!<
    LR20XX_RADIO_ADVANCED_ADDR_FILTERING_BYTE_1 = 0x02,  //!<
    LR20XX_RADIO_ADVANCED_ADDR_FILTERING_BYTE_2 = 0x04,  //!<
    LR20XX_RADIO_ADVANCED_ADDR_FILTERING_BYTE_3 = 0x08,  //!<
};

/*!
 * @brief Modulation type
 */
typedef enum lr20xx_radio_advanced_modulation_type_e
{
    LR20XX_RADIO_ADVANCED_MODULATION_TYPE_2FSK       = 0x00,  //!<
    LR20XX_RADIO_ADVANCED_MODULATION_TYPE_4FSK       = 0x01,  //!<
    LR20XX_RADIO_ADVANCED_MODULATION_TYPE_OQPSK_PN16 = 0x02,  //!<
    LR20XX_RADIO_ADVANCED_MODULATION_TYPE_OQPSK_PN32 = 0x03,  //!<
} lr20xx_radio_advanced_modulation_type_t;

/*!
 * @brief Bitrate unit
 */
typedef enum lr20xx_radio_advanced_mod_params_br_unit_e
{
    LR20XX_RADIO_ADVANCED_MOD_PARAMS_BR_IN_BPS         = 0x00,  //!<
    LR20XX_RADIO_ADVANCED_MOD_PARAMS_BR_IN_BPS_DIV_256 = 0x01,  //!<
} lr20xx_radio_advanced_mod_params_br_unit_t;

/*!
 * @brief Shape filter
 */
typedef enum lr20xx_radio_advanced_mod_params_shape_filter_e
{
    LR20XX_RADIO_ADVANCED_MOD_PARAMS_SHAPE_FILTER_NONE                   = 0x00,  //!< No filter
    LR20XX_RADIO_ADVANCED_MOD_PARAMS_SHAPE_FILTER_GAUSSIAN_BT_0_3        = 0x04,  //!< Gaussian - BT 0.3
    LR20XX_RADIO_ADVANCED_MOD_PARAMS_SHAPE_FILTER_GAUSSIAN_BT_0_5        = 0x05,  //!< Gaussian - BT 0.5
    LR20XX_RADIO_ADVANCED_MOD_PARAMS_SHAPE_FILTER_GAUSSIAN_BT_0_7        = 0x06,  //!< Gaussian - BT 0.7
    LR20XX_RADIO_ADVANCED_MOD_PARAMS_SHAPE_FILTER_GAUSSIAN_BT_1_0        = 0x07,  //!< Gaussian - BT 1.0
    LR20XX_RADIO_ADVANCED_MOD_PARAMS_SHAPE_FILTER_RAISED_COS_ROLLOFF_0_3 = 0x08,  //!< Raised-Cosine - Roll-Off 0.3
    LR20XX_RADIO_ADVANCED_MOD_PARAMS_SHAPE_FILTER_RAISED_COS_ROLLOFF_0_5 = 0x09,  //!< Raised-Cosine - Roll-Off 0.5
    LR20XX_RADIO_ADVANCED_MOD_PARAMS_SHAPE_FILTER_RAISED_COS_ROLLOFF_0_7 = 0x0A,  //!< Raised-Cosine - Roll-Off 0.7
    LR20XX_RADIO_ADVANCED_MOD_PARAMS_SHAPE_FILTER_RAISED_COS_ROLLOFF_1_0 = 0x0B,  //!< Raised-Cosine - Roll-Off 1.0
    LR20XX_RADIO_ADVANCED_MOD_PARAMS_SHAPE_FILTER_ROOT_RAISED_COS_ROLLOFF_0_3 =
        0x0C,  //!< Root Raised-Cosine - Roll-Off 0.3
    LR20XX_RADIO_ADVANCED_MOD_PARAMS_SHAPE_FILTER_ROOT_RAISED_COS_ROLLOFF_0_5 =
        0x0D,  //!< Root Raised-Cosine - Roll-Off 0.5
    LR20XX_RADIO_ADVANCED_MOD_PARAMS_SHAPE_FILTER_ROOT_RAISED_COS_ROLLOFF_0_7 =
        0x0E,  //!< Root Raised-Cosine - Roll-Off 0.7
    LR20XX_RADIO_ADVANCED_MOD_PARAMS_SHAPE_FILTER_ROOT_RAISED_COS_ROLLOFF_1_0 =
        0x0F,  //!< Root Raised-Cosine - Roll-Off 1.0
} lr20xx_radio_advanced_mod_params_shape_filter_t;

/*!
 * @brief Packet controller frame type
 */
typedef enum lr20xx_radio_advanced_pkt_ctrl_std_e
{
    LR20XX_RADIO_ADVANCED_PKT_CTRL_STD_NONE = 0x00,  //!< No special case
    LR20XX_RADIO_ADVANCED_PKT_CTRL_STD_BLE =
        0x01,  //!< Bluetooth_LE: When FEC is enabled , split in two block of convolutional code, first one on syncword
               //!< and header, second one on payload. Also support optional Constant Tone Extension Field in RX Header
    LR20XX_RADIO_ADVANCED_PKT_CTRL_STD_WM_BUS_FRAME_A =
        0x02,  //!< Wireless M-BUS Frame A: one block of 1 byte header + 9 bytes payload + 2 bytes CRC followed by N
               //!< blocks of 16 bytes and CRC
    LR20XX_RADIO_ADVANCED_PKT_CTRL_STD_WM_BUS_FRAME_B =
        0x03,  //!< Wireless M-BUS Frame B: one block of 1 byte header + 9 bytes payload (without CRC), another of up to
               //!< 116 bytes and CRC and an optional one with remaining bytes and CRC
    LR20XX_RADIO_ADVANCED_PKT_CTRL_STD_WI_SUN = 0x04,  //!< Wi-SUN: first bit of header indicates null payload
    LR20XX_RADIO_ADVANCED_PKT_CTRL_STD_Z_WAVE =
        0x05,  //!< Z-Wave: special filtering for Beam frame second byte of addr_bcast is also checked vs 0xFF
    LR20XX_RADIO_ADVANCED_PKT_CTRL_STD_IO_HOME_CONTROL =
        0x06,  //!< IO HomeControl: each byte has a start (0) and stop (1) bit on header and payload
} lr20xx_radio_advanced_pkt_ctrl_std_t;

/*!
 * @brief Differential coding mode
 */
typedef enum lr20xx_radio_advanced_pkt_diff_coding_mode_e
{
    LR20XX_RADIO_ADVANCED_PKT_CTRL_DIFF_CODING_MODE_NONE  = 0x00,  //!< No differential coding
    LR20XX_RADIO_ADVANCED_PKT_CTRL_DIFF_CODING_MODE_BASIC = 0x01,  //!< Basic differential coding
    LR20XX_RADIO_ADVANCED_PKT_CTRL_DIFF_CODING_MODE_OQPSK = 0x02,  //!< Differential coding for OQPSK
} lr20xx_radio_advanced_pkt_diff_coding_mode_t;

/*!
 * @brief Configuration of the preamble for the advanced packet type
 */
typedef struct lr20xx_radio_advanced_preamble_s
{
    uint8_t  pattern;                           //!< Preamble pattern. Sent MSB first over the air
    uint8_t  pattern_length_in_bit;             //!< Preamble pattern length in bit - from 0 to 8
    bool     is_pattern_inverted_wrt_syncword;  //!< Preamble pattern bitwise inversion based on syncword first bit
    uint16_t nb_repeat;                         //!< Number of pattern sent = nb_repeat + 1. Possible value in [0:4095]
    uint8_t  detect_length;  //!< Preamble pattern length for detection in number of bits in [0:32] - 0 means detection
                             //!< on syncword
} lr20xx_radio_advanced_preamble_t;

/*!
 * @brief Configuration of the postamble for the advanced packet type
 */
typedef struct lr20xx_radio_advanced_postamble_s
{
    uint8_t                                    nb_repeat;            //!< Number of pattern sent = nb_repeat + 1
    lr20xx_radio_advanced_postamble_position_t position;             //!< Postamble position
    bool                                       is_pattern_inverted;  //!< Postamble pattern bitwise inversion
    uint8_t pattern_length_in_bit;                                   //!< Postamble pattern length in bit - from 0 to 8
    uint8_t pattern;                                                 //!< Postamble pattern
} lr20xx_radio_advanced_postamble_t;

/*!
 * @brief Configuration of the CRC for the advanced packet type
 */
typedef struct lr20xx_radio_advanced_crc_cfg_s
{
    lr20xx_radio_advanced_crc_t        crc;                                //!< CRC selector
    bool                               is_crc_skipped_from_rx_bit_stream;  //!< Remove CRC from Rx bitstream
    bool                               is_crc_inverted;  //!< One complement the CRC before transmission
    lr20xx_radio_advanced_bit_order_t  bit_order;        //!< CRC over-the-air bit transmission order
    lr20xx_radio_advanced_crc_field_t  field;            //!< Fields on which the CRC is computed
    lr20xx_radio_advanced_crc_length_t length;           //!< CRC length in byte
    uint32_t                           polynomial;       //!< CRC polynomial
    uint32_t                           init;             //!< CRC initial value
} lr20xx_radio_advanced_crc_cfg_t;

/*!
 * @brief Configuration of the data whitening for the advanced packet type
 */
typedef struct lr20xx_radio_advanced_whitening_cfg_s
{
    lr20xx_radio_advanced_whitening_step_t  step;   //!< Select when the whitening happens
    lr20xx_radio_advanced_whitening_field_t field;  //!< Control on which part of the packet the whitening is applied
    uint8_t                                 lfsr_bit_index;  //!< Index of the LFSR bit used to whitened data
    uint16_t                                init;            //!< Whitening initial value - value in [0:4095]
    uint16_t                                polynomial;      //!< Whitening polynomial - value in [0:4095]
} lr20xx_radio_advanced_whitening_cfg_t;

/*!
 * @brief Configuration of the payload parameters for the advanced packet type
 */
typedef struct lr20xx_radio_advanced_payload_params_s
{
    lr20xx_radio_advanced_data_encoding_t data_encoding;        //!< Data encoding mode
    lr20xx_radio_advanced_length_unit_t   payload_length_unit;  //!< Payload length unit
    lr20xx_radio_advanced_bit_order_t     bit_order;            //!< Payload bit transmission order
    uint16_t                              payload_length;       //!< Payload length in payload_length_unit
} lr20xx_radio_advanced_payload_params_t;

/*!
 * @brief Configuration of the spreading parameters for the advanced packet type
 */
typedef struct lr20xx_radio_advanced_spreading_cfg_s
{
    lr20xx_radio_advanced_spreading_polarity_t polarity;  //!< Spreading polarity
    uint8_t                                    fields;  //!< Fields on which spreading is applied. Mask with values from
                                                        //!< lr20xx_radio_advanced_spreading_field_e
    uint8_t pattern_len;                                //!< Number of repetition - 1 when pattern is set to
                                                        //!< LR20XX_RADIO_ADVANCED_SPREADING_PATTERN_BASIC_REPETITION
    lr20xx_radio_advanced_spreading_pattern_t pattern;  //!< Spreading type
    uint16_t                                  custom_pattern;  //!< Custom spreading pattern when pattern is set to
                                                               //!< LR20XX_RADIO_ADVANCED_SPREADING_PATTERN_CUSTOM
} lr20xx_radio_advanced_spreading_cfg_t;

/*!
 * @brief Configuration of the address filtering parameters for the advanced packet type
 */
typedef struct lr20xx_radio_advanced_addr_filtering_cfg_s
{
    bool                                          abort_on_error;  //!< Abort reception on address filtering error
    lr20xx_radio_advanced_addr_filtering_length_t length;          //!< Address length
    uint8_t position;           //!< Address field position in byte in the frame, including header
    uint8_t addr_broadcast_en;  //!< ?
    uint8_t addr_node_en;       //!< ?
} lr20xx_radio_advanced_addr_filtering_cfg_t;

/*!
 * @brief Configuration of the modulation parameters for the advanced packet type
 */
typedef struct lr20xx_radio_advanced_mod_params_s
{
    lr20xx_radio_advanced_mod_params_br_unit_t br_unit;  //!< Bitrate unit
    uint32_t                     bitrate;     //!< Bitrate in br_unit unit - 100bps min in Tx / 500bps min in Rx
    uint32_t                     fdev_in_hz;  //!< Frequency deviation in Hz - value in [0:16777215]
    lr20xx_radio_fsk_common_bw_t rx_bw;       //!< Rx bandwidth
    lr20xx_radio_advanced_mod_params_shape_filter_t shape_filter;  //!< Shape filter
} lr20xx_radio_advanced_mod_params_t;

/*!
 * @brief Configuration of the packet controller parameters for the advanced packet type
 */
typedef struct lr20xx_radio_advanced_pkt_ctrl_cfg_s
{
    lr20xx_radio_advanced_pkt_ctrl_std_t         standard;           //!< Packet controller mode
    bool                                         is_interleaver_en;  //!< Enable interleaver 4x4
    bool                                         is_cc_bit_swapped;  //!< Swap the bit order of the FEC CC
    uint8_t                                      diff_init;          //!< Initialization value for differential encoding
    lr20xx_radio_advanced_pkt_diff_coding_mode_t diff_coding_mode;   //!< Differential coding mode
} lr20xx_radio_advanced_pkt_ctrl_cfg_t;

/*!
 * @brief Rx statistics for the advanced packet type
 */
typedef struct lr20xx_radio_advanced_rx_stats_s
{
    uint16_t pkt_rx;     //!< Number of received packets
    uint16_t error_crc;  //!< Number of received packets with a CRC error
    uint16_t error_len;  //!< Number of received packets with a length error
} lr20xx_radio_advanced_rx_stats_t;

/*!
 * @brief Status of the last received packet
 */
typedef struct lr20xx_radio_advanced_pkt_status_s
{
    uint16_t packet_length;             //!< Length of last received packet in byte
    uint32_t received_header;           //!< Received header - if any
    uint8_t  addr_match;                //!< Pattern showing which address matched
    uint8_t  crc_cnt;                   //!< Number of CRC fields in the frame
    uint8_t  syncword_id;               //!< Index of received syncword
    uint32_t crc_error;                 //!< Bit pattern showing which CRC field had an error - if any
    int16_t  rssi_avg_in_dbm;           //!< RSSI in dBm - averaged over the last received packet
    uint8_t  rssi_avg_half_dbm_count;   //!< Count of 0.5 dBm to subtract to rssi_pkt_in_dbm value in dBm
    int16_t  rssi_sync_in_dbm;          //!< RSSI in dBm - value after syncword detection
    uint8_t  rssi_sync_half_dbm_count;  //!< Count of 0.5 dBm to subtract to rssi_pkt_in_dbm value in dBm
    uint8_t  link_quality_indicator;    //!< Margin to the detection level, in 0.25dB
} lr20xx_radio_advanced_pkt_status_t;

/*
 * -----------------------------------------------------------------------------
 * --- PUBLIC FUNCTIONS PROTOTYPES ---------------------------------------------
 */

#ifdef __cplusplus
}
#endif

#endif  // LR20XX_RADIO_ADVANCED_TYPES_H

/* --- EOF ------------------------------------------------------------------ */

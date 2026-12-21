/*!
 * @file      lr20xx_patch_alpha.h
 *
 * @brief     Alpha patching commands for Lr20xx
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

#ifndef LR20XX_PATCH_ALPHA_H
#define LR20XX_PATCH_ALPHA_H

#ifdef __cplusplus
extern "C" {
#endif

/*
 * -----------------------------------------------------------------------------
 * --- DEPENDENCIES ------------------------------------------------------------
 */

#include <stdint.h>
#include "lr20xx_patch_types_alpha.h"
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
 * @brief Transfer a Patch RAM (PRAM) into the chip
 *
 * This function is a helper function that execute several calls to @ref lr20xx_regmem_write_regmem32 in order to
 * transfer the complete PRAM.
 *
 * @param context Chip implementation context
 * @param address The base address in the chip memory where the PRAM is to be written
 * @param buffer Pointer to the buffer being the PRAM data to transfer. It is up to the caller to ensure it contains at
 * least @p length elements
 * @param length Number of elements fro @p buffer array to write
 *
 * @return lr20xx_status_t Operation status
 *
 * @see lr20xx_regmem_write_regmem32, lr20xx_patch_get_version
 */
lr20xx_status_t lr20xx_patch_load_pram( const void* context, const uint32_t address, const uint32_t* buffer,
                                        const uint32_t length );

/**
 * @brief Get Patch RAM (PRAM) version information
 *
 * This function can be called after @ref lr20xx_patch_load_pram to check that PRAM has been correctly loaded.
 *
 * @param context Chip implementation context
 * @param pram_version The version information of the PRAM. Only valid if function returned with status @ref
 * LR20XX_STATUS_OK
 *
 * @return lr20xx_status_t Operation status
 *
 * @see lr20xx_patch_load_pram
 */
lr20xx_status_t lr20xx_patch_get_version( const void* context, lr20xx_patch_version_t* pram_version );

/**
 * @brief Execute a spare command from PRAM
 *
 * For this function to behave correctly, a PRAM must have been successfully loaded in the chip prior to calling it.
 *
 * @param context Chip implementation context
 * @param command_index Index of the command in PRAM to execute
 * @param command_arguments Arguments of the command to call as byte array. It is up to the caller to ensure it contains
 * at least @p command_n_arguments elements
 * @param command_n_arguments Number of byte arguments from @p command_arguments to call the spare command with
 * @param command_outputs Pointer to buffer where the output arguments of the spare command call will be written to. It
 * is up to the caller to ensure it can contain at least @p command_n_outputs
 * @param command_n_outputs Number of output argument bytes to read from the call of the spare command
 *
 * @see lr20xx_patch_load_pram
 *
 * @return lr20xx_status_t Operation status
 */
lr20xx_status_t lr20xx_patch_execute_spare( const void* context, uint8_t command_index,
                                            const uint8_t* command_arguments, uint16_t command_n_arguments,
                                            uint8_t* command_outputs, uint16_t command_n_outputs );

/**
 * @brief Set an action point to execute a function from PRAM when hitting an execution address
 *
 * For this function to behave correctly, a PRAM must have been successfully loaded in the chip prior to calling it.
 *
 * The source memory address that triggers the action point can be made more generic thanks to the @p
 * source_mask_address argument. The pseudo code that check the current execution address for triggering the action
 * point is:
 *
 * \f$ current\_address & source_mask_address == source_address & source_mask_address \f$
 *
 * @param context Chip implementation context
 * @param ap_id ID of the action point to set
 * @param memory_type Type of source memory triggering the action point
 * @param access_type Type of source memory access that should trigger the action point
 * @param source_address Address in the source memory that should trigger the action point
 * @param source_mask_address Mask of source memory address that should trigger the action point
 * @param destination_patch_address Address in the PRAM that the action point should execute when triggered
 *
 * @see lr20xx_patch_load_pram
 *
 * @return lr20xx_status_t Operation status
 */
lr20xx_status_t lr20xx_patch_set_action_point( const void* context, lr20xx_patch_action_point_id_t ap_id,
                                               lr20xx_patch_action_point_address_type_t memory_type,
                                               lr20xx_patch_action_point_access_type_t  access_type,
                                               uint32_t source_address, uint32_t source_mask_address,
                                               uint32_t destination_patch_address );

#ifdef __cplusplus
}
#endif

#endif  // LR20XX_PATCH_ALPHA_H

/* --- EOF ------------------------------------------------------------------ */

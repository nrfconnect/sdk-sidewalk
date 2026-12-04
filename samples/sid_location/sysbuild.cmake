#
# Copyright (c) 2026 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
#

if(SB_CONFIG_BOARD_NRF54L15DK_NRF54L15_CPUAPP AND
   "${SHIELD};${${DEFAULT_IMAGE}_SHIELD}" MATCHES "nrf_sidewalk_eb")
  sysbuild_cache_set(VAR ${DEFAULT_IMAGE}_EXTRA_DTC_OVERLAY_FILE APPEND
                     ${CMAKE_CURRENT_LIST_DIR}/shields/nrf_sidewalk_eb_nrf54l15dk.overlay)
endif()

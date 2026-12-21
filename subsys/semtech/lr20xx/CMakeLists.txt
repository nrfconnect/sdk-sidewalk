#
# Copyright (c) 2026 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
#
# Sidewalk PAL for the Semtech LR20xx family (LR2021, LR2012).
#

set(LR20XX_DRIVER_SOURCES
	semtech/src/lr20xx_radio_common.c
	semtech/src/lr20xx_radio_fifo.c
	semtech/src/lr20xx_radio_flrc.c
	semtech/src/lr20xx_radio_fsk.c
	semtech/src/lr20xx_radio_lora.c
	semtech/src/lr20xx_radio_lr_fhss.c
	semtech/src/lr20xx_regmem.c
	semtech/src/lr20xx_rttof.c
	semtech/src/lr20xx_system.c
	semtech/src/lr20xx_workarounds.c
	semtech/alpha/lr20xx_radio_advanced.c
)

if(CONFIG_SIDEWALK_SUBGHZ_RADIO_LR2012)
	set(LR20XX_SHIELD_SOURCE ${CMAKE_CURRENT_SOURCE_DIR}/../lr2012/shields/smtc_shield_lr2012rf1xds1.c)
else()
	set(LR20XX_SHIELD_SOURCE ${CMAKE_CURRENT_SOURCE_DIR}/../lr2021/shields/smtc_shield_lr2021mb1ldzcs.c)
endif()

add_library(sid_pal_radio_lr20xx_impl STATIC
	lr20xx_radio.c
	lr20xx_hal.c
	lr20xx_radio_lora.c
	lr20xx_radio_fsk_adv.c
	shields/smtc_shield_lr20xx_common.c
	${LR20XX_SHIELD_SOURCE}
	${LR20XX_DRIVER_SOURCES}
)

target_include_directories(sid_pal_radio_lr20xx_impl PRIVATE
	${SEMTECH_COMMON_INCLUDES}
	${LR20XX_COMMON_INCLUDES}
	${SID_PAL_PUBLIC_INCLUDES}
)

# Vendored Semtech code, kept as delivered.
target_compile_options(sid_pal_radio_lr20xx_impl PRIVATE
	-Wno-error=switch
	-Wno-error=unused-variable
)

target_link_libraries(sid_pal_radio_lr20xx_impl PUBLIC
	semtech_radio_ifc
	sid_pal_radio_ifc
	sid_pal_serial_bus_ifc
	sid_pal_gpio_ifc
	sid_pal_delay_ifc
	sid_pal_log_ifc
	sid_pal_timer_ifc
	sid_pal_critical_region_ifc
	sid_pal_mfg_store_ifc
	sid_900_cfg_ifc
	sid_time_ops
	sid_clock_ifc
	sid_sdk_internal_config_ifc
	sid_utils_ifc
	zephyr_interface
)

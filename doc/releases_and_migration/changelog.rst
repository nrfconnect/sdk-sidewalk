.. _sidewalk_changelog:

Changelog for Amazon Sidewalk Add-On v2.0.99
############################################

.. contents::
   :local:
   :depth: 2

This page describes Amazon Sidewalk Add-On changelog and release notes for Sidewalk library v2.0.0.75.

For known issues, see the `known issues page on the main branch`_.

Changelog
*********

The following list covers add-on-specific changes.

* Added:

  * The ``CONFIG_SIDEWALK_SPI_BUS_IDLE_SUSPEND_DELAY_MS`` Kconfig option, which sets how long the radio SPI bus stays active after the last transfer before it is suspended (10 ms by default).

* Updated:

  * The Amazon Sidewalk libraries from v2.0.0.60 to v2.0.0.75.
    See :ref:`sidewalk_changelog_libraries`.
  * The MCUboot partition size on the nRF54LM20 and nRF54LV10 platforms to give the image slots more space:

    * nRF54LM20 — The MCUboot partition is reduced from 64 KB to 48 KB, and each image slot grows from 920 KB to 928 KB.
    * nRF54LV10 — The MCUboot partition is reduced from 52 KB to 36 KB, and each image slot grows from 472 KB to 480 KB.

    The storage and manufacturing storage partitions keep their addresses.

    .. note::
       Devices that run MCUboot from the v2.0.0 release cannot run application images built with the new partition layout.
       To update such devices over DFU, keep the v2.0.0 partition layout in your application.

  * The :ref:`sidewalk_end_device` sample:

    * Debug builds enable basic MCUboot logs to help diagnose boot issues.
      Release builds keep MCUboot without logs.
    * MCUboot uses the application board overlay, so both images use the same flash partitions.

* Fixed:

  * FSK uplinks failing with ``SID_ERROR_TIMEOUT`` because the radio SPI bus was resumed before every transfer and delayed the uplink. (KRKNWK-22732)
  * LR11xx idle current remaining about 1 mA higher after a Wi-Fi or GNSS location scan. (KRKNWK-22693)
  * LEDs continuing to blink after the DFU mode ended while Sidewalk still used Bluetooth LE.

.. _sidewalk_changelog_libraries:

Amazon Sidewalk libraries v2.0.0.75
***********************************

The following list covers changes in Sidewalk library v2.0.0.75 compared with v2.0.0.60.

* Updated:

  * The Location Library and its documentation of the location levels (L1 to L6).
    See :ref:`location_services`.
  * LoRa downlink behavior — Downlink acknowledgements are sent only for SF8 downlinks.
  * Registration over Wire (ROW) — Amazon released a new version of ``sid-mfg-tool``, which fixes a device registration failure.

* Fixed:

  * The device resets when clearing metrics over Bluetooth LE.
  * LoRa issues, where:

    * The stack loses uplinks around beacon and downlink timing.
    * The stack misses the join response after a change of the RX interval.

  * Devices staying in the connecting state in the Europe region.
  * Multi-region firmware using the North America transmit power settings instead of the settings of the selected region.
    If you ship multi-region firmware outside North America, verify that the transmit power still matches your certification results in each region.

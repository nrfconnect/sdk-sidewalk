.. _setting_up_hardware:

Setting up hardware
###################

.. contents::
   :local:
   :depth: 2

Before setting up the Sidewalk environment, make sure you have correctly set up the required hardware.

Development kit
***************

Nordic Semiconductor's development kit is required to run Sidewalk samples.
For the list of supported DKs per sample, see the :ref:`samples_list`.

Depending on the device, refer to the getting started guide for setup instructions:

* :ref:`Getting started with the nRF52 Series <nrf:ug_nrf52_gs>`
* :doc:`Getting started with the nRF54L Series <nrf:gsg_guides>`

Sub-GHz radio transceivers
**************************

Sidewalk samples use sub-GHz radio transceivers to support LoRa and (G)FSK modulation.
You will need it to run :ref:`LoRa and FSK applications <samples_list>`.

The following radio shields are supported:

* Semtech SX1262 - For LoRa and FSK applications
* Semtech LR1110 - For LoRa, FSK, and location services (Wi-Fi and GNSS scanning)
* nRF Sidewalk EB - Nordic Semiconductor expansion board with LR1110 for the nRF54L15 DK and nRF54LM20 DK
* Semtech LR2021 and LR2012 - For LoRa and FSK applications (experimental, see :ref:`setting_up_hardware_lr20xx`)

Semtech SX1262
==============

For evaluation, use the `Semtech SX1262MB2CAS`_ Arduino Shield.

.. figure:: /images/nRF52840-Semtech-SX1262.jpg

.. _setting_up_hardware_semtech_pinout:

Pinout
------

Connect the Semtech shield to the Arduino-compatible headers on the development kit.


.. tabs::

   .. tab:: nRF52840 DK

    Refer to the pinout assignment for the nRF52840 DK:

    +---------------+-------------+
    | SX126X shield | nRF52840 DK |
    +===============+=============+
    | BUSY          | P1.4        |
    +---------------+-------------+
    | DIO1          | P1.6        |
    +---------------+-------------+
    | NSS           | P1.8        |
    +---------------+-------------+
    | ANT_SW        | P1.10       |
    +---------------+-------------+
    | SPI MOSI      | P1.13       |
    +---------------+-------------+
    | SPI MISO      | P1.14       |
    +---------------+-------------+
    | SPI SCK       | P1.15       |
    +---------------+-------------+
    | NRESET        | P0.3        |
    +---------------+-------------+

   .. tab:: nRF54L15 DK

      The nRF54L15 DK does not have the Arduino-compatible header.
      The connection layout may differ depending on the revision of your DK.
      GPIO assignments are recommended by the Nordic Semiconductor.

      The nRF54L15 DK operates on a lower voltage level (1.8V).
      The Semtech Shield is compatible with this voltage and can be safely provided to the pin marked as 3.3V.
      Due to the lower voltage, the Semtech radio cannot achieve the full transmit power, and it will reach a plateau at 15 dBm gain even when a higher value is configured.
      The specification of the Semtech module describes that it is possible to provide a separate, higher voltage source for radio while maintaining the lower voltage for communication.
      However, the recommended shield does not support this configuration.

      To use the suggested pins, disable **UART0** (not used by Sidewalk samples) through the `Board Configurator`_ tool in the nRF Connect for Desktop.
      This step is required for the shield to work as some pins are connected to **UART0** by default.

      See a board configuration for the suggested pin layout:

      +--------------------------------------------------------------+
      |                                                              |
      | .. figure:: /images/board_configurator_nrf54l15_0_3_0.png    |
      |                                                              |
      +--------------------------------------------------------------+

      +---------------+--------------+
      | SX126X shield | nRF54L15 DK  |
      +===============+==============+
      | DIO1          | P1.11        |
      +---------------+--------------+
      | BUSY          | P2.6         |
      +---------------+--------------+
      | NRESET        | P2.8         |
      +---------------+--------------+
      | ANT_SW        | P2.10        |
      +---------------+--------------+
      | NSS           | P0.0         |
      +---------------+--------------+
      | SPI MOSI      | P0.1         |
      +---------------+--------------+
      | SPI MISO      | P0.2         |
      +---------------+--------------+
      | SPI SCK       | P0.3         |
      +---------------+--------------+

Semtech LR1110
==============

For evaluation, use the Semtech LR1110MB1LCKS Arduino Shield.

The LR1110 shield supports Wi-Fi and GNSS scanning for location services in addition to LoRa and FSK communication.

The minimum version of Semtech LR1110 firmware is ``0x0401``.
The version is reported in Sidewalk logs during sub-GHz radio initialization:

.. code-block:: console

      <inf> sidewalk: LR11xx: VER HW 0x22 FW 0x0401 type 1

If you need to update the LR1110 firmware, use :ref:`lr11xx_firmware_update`.

.. _setting_up_hardware_lr1110_pinout:

Pinout
------

Connect the Semtech LR1110 shield to the Arduino-compatible headers on the development kit.

.. tabs::

   .. tab:: nRF52840 DK

    Refer to the pinout assignment for the nRF52840 DK:

    +---------------+-------------+
    | LR1110 shield | nRF52840 DK |
    +===============+=============+
    | NRESET        | P0.3        |
    +---------------+-------------+
    | BUSY          | P1.11       |
    +---------------+-------------+
    | DIO1/Event    | P1.13       |
    +---------------+-------------+
    | Antenna       | P0.26       |
    +---------------+-------------+
    | GNSS LNA      | P0.29       |
    +---------------+-------------+
    | SPI NSS       | P1.15       |
    +---------------+-------------+
    | SPI MOSI      | P1.13       |
    +---------------+-------------+
    | SPI MISO      | P1.14       |
    +---------------+-------------+
    | SPI SCK       | P1.15       |
    +---------------+-------------+

   .. tab:: nRF54L15 DK

      The nRF54L15 DK requires the ``simple_arduino_adapter`` shield to connect the LR1110 shield.

      Refer to the pinout assignment for the nRF54L15 DK with Arduino adapter:

      +---------------+-------------+
      | LR1110 shield | nRF54L15 DK |
      +===============+=============+
      | NRESET        | P2.8        |
      +---------------+-------------+
      | BUSY          | P2.6        |
      +---------------+-------------+
      | DIO1/Event    | P1.11       |
      +---------------+-------------+
      | Antenna       | P2.10       |
      +---------------+-------------+
      | GNSS LNA      | P1.12       |
      +---------------+-------------+
      | SPI NSS       | P0.0        |
      +---------------+-------------+
      | SPI MOSI      | P0.1        |
      +---------------+-------------+
      | SPI MISO      | P0.2        |
      +---------------+-------------+
      | SPI SCK       | P0.3        |
      +---------------+-------------+

nRF Sidewalk EB
===============

The nRF Sidewalk EB connects to the nRF54L series DK expansion port.
It includes an LR1110 radio module with LoRa, Wi-Fi, and GNSS antennas.

Set the ``-DSHIELD=nrf_sidewalk_eb`` option when building Sidewalk samples for these development kits.

For supported boards, pin assignment, and usage requirements, refer to :ref:`nrf_sidewalk_eb`.

.. toctree::
   :maxdepth: 1
   :hidden:

   ../boards/shields/nrf_sidewalk_eb/index.rst

The minimum version of Semtech LR1110 firmware is ``0x0401``.
The version is reported in Sidewalk logs during sub-GHz radio initialization:

.. code-block:: console

      <inf> sidewalk: LR11xx: VER HW 0x22 FW 0x0401 type 1

If you need to update the LR1110 firmware, see :ref:`lr11xx_firmware_update`.

.. _setting_up_hardware_lr20xx:

Semtech LR2021 and LR2012 (experimental)
========================================

.. note::
   The support for the Semtech LR20xx family is :ref:`experimental <nrf:software_maturity>`.

The Semtech LR2021 and LR2012 are LoRa Plus transceivers of the Semtech LR20xx family.
The LR2021 supports the sub-GHz and 2.4 GHz bands, and the LR2012 supports the sub-GHz band only.
Sidewalk uses only the sub-GHz band of these radios for LoRa and FSK.
Both radios use the same platform abstraction layer, and differ only in the board description (power amplifier table, DIO routing, and clock configuration).

The following evaluation boards are supported on the nRF54L15 DK, through the ``simple_arduino_adapter`` shield:

.. list-table::
   :header-rows: 1

   * - Radio board
     - Shield name
     - Kconfig option (selected by the shield)
   * - Semtech LR2021MB1LDZCS Arduino shield (868/915 MHz, XTAL, switchless)
     - ``semtech_lr2021mb1xxs``
     - ``CONFIG_SIDEWALK_SUBGHZ_RADIO_LR2021``
   * - Semtech LR2012RF1XDS1 RF board (LR2012 evaluation kit, 868/915 MHz, XTAL, switchless)
     - ``semtech_lr2012rf1xds1``
     - ``CONFIG_SIDEWALK_SUBGHZ_RADIO_LR2012``

For example, to build the :ref:`variant_sidewalk_dut` variant with the LR2012 board, run the following command:

.. code-block:: console

   west build -p -b nrf54l15dk/nrf54l15/cpuapp samples/sid_end_device -- -DSHIELD="simple_arduino_adapter;semtech_lr2012rf1xds1" -DOVERLAY_CONFIG="overlay-dut.conf"

Current limitations:

* The LR20xx patch RAM is not loaded.
* Radio random number generation, RX duty cycle, and continuous wave transmission are not implemented.
  Continuous wave transmission is used for RF and regulatory testing.

Pinout
------

Connect the radio board to the nRF54L15 DK as follows.

+------------------+-----------------------+-----------------------+-------------+
| Function         | LR2021MB1xxS pin      | LR2012RF1XDS1 pin     | nRF54L15 DK |
+==================+=======================+=======================+=============+
| NRESET           | A0                    | A0                    | P2.8        |
+------------------+-----------------------+-----------------------+-------------+
| BUSY             | D3                    | D3                    | P2.6        |
+------------------+-----------------------+-----------------------+-------------+
| IRQ              | D5 (DIO9)             | A1 (DIO8)             | P1.11       |
+------------------+-----------------------+-----------------------+-------------+
| SPI NSS          | D7                    | D7                    | P0.0        |
+------------------+-----------------------+-----------------------+-------------+
| SPI MOSI         | D11                   | D11                   | P0.1        |
+------------------+-----------------------+-----------------------+-------------+
| SPI MISO         | D12                   | D12                   | P0.2        |
+------------------+-----------------------+-----------------------+-------------+
| SPI SCK          | D13                   | D13                   | P0.3        |
+------------------+-----------------------+-----------------------+-------------+

.. _setting_up_sidewalk_gateway:

Sidewalk gateway
****************

.. note::
   Refer to the `Amazon Sidewalk gateways`_ for the complete list of available devices.

See the official Amazon Sidewalk documentation on `Setting up a Sidewalk gateway`_.

.. note::
   If you have multiple Echo devices registered under a single Amazon account, only one of those devices will be able to operate as an FSK gateway even if other devices have the same capability.
   If you need to operate multiple FSK gateways, we recommend setting them up under separate Amazon accounts.

Sub-GHz region and network-enabled features
===========================================

A gateway selects its sub-GHz region automatically, based on its IP-based location, from the regions supported by its firmware.
You cannot configure the region on the gateway.
An end device can communicate over LoRa and FSK only with gateways operating in the same region, so build the end device for the region in which you test it (see :ref:`sidewalk_configuration_subghz_region`).
For gateway region selection, supported countries, and how regions relate to end devices, see the `Amazon Sidewalk Internationalization Application Note`_.

Some Amazon Sidewalk SDK v2.0 features depend on the network side.
For example, the end device establishes a Gateway Session Key (GSK) only when the Amazon Sidewalk network enables it for that FSK or LoRa link.
Otherwise, the device runs in non-GSK mode and the traffic is carried as in earlier Sidewalk versions.
See the `Amazon Sidewalk Gateway Session Key (GSK) Application Note`_.

For testing outside the supported countries, see the availability note at the top of :ref:`sidewalk_requirements`.

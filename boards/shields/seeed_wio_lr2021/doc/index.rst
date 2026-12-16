.. seeed_wio_lr2021:

Seeed Wio LR2021 Shield
#######################

Overview
********

The Seeed Wio LR2021 shield carries the Semtech LR2021 (LoRa Plus) sub-GHz
transceiver in the Seeed XIAO form factor.
The LR2021 supports LoRa and FSK modulation.
It does not provide GNSS or Wi-Fi scanning.

.. note::
   LR2021 support in the nRF Connect SDK Amazon Sidewalk add-on is
   experimental.

Pins Assignment of the Seeed Wio LR2021 Shield
==============================================

The shield uses the XIAO SPI bus (D8 - SCK, D9 - MISO, D10 - MOSI) and the
following XIAO GPIO pins:

+-------------+---------------------+
| XIAO Pin    | Function            |
+=============+=====================+
| D0          | LR2021 IRQ / event  |
+-------------+---------------------+
| D1          | LR2021 BUSY         |
+-------------+---------------------+
| D2          | LR2021 NRESET       |
+-------------+---------------------+
| D3          | LR2021 SPI CS       |
+-------------+---------------------+

Clock Source
============

The Seeed variant uses a TCXO as the HF clock reference.
The TCXO is supplied with 1.8 V and has a stabilization time of 2 ms, which is
configured through the ``tcxo-voltage`` and ``tcxo-wakeup-time`` devicetree
properties.

Requirements
************

The shield can only be used with a board that provides the XIAO connector
(``xiao_d`` and ``xiao_spi`` nodes), such as the Seeed XIAO nRF54L15 board.

Programming
***********

Set ``-DSHIELD=seeed_wio_lr2021`` when you invoke ``west build``.
The shield selects ``CONFIG_SIDEWALK_SUBGHZ_RADIO_LR2021`` automatically.
For example:

.. code-block:: console

   west build -p -b xiao_nrf54l15/nrf54l15/cpuapp samples/sid_end_device -- -DSHIELD=seeed_wio_lr2021

If you build with a tree where the shield does not provide the default, select
the radio explicitly with
``-DCONFIG_SIDEWALK_SUBGHZ_RADIO_LR2021=y``.

.. note::
   On nRF54L15-based boards, MCUboot is built with KMU-stored signature
   verification keys by default
   (``SB_CONFIG_MCUBOOT_SIGNATURE_USING_KMU=y``).
   An SoC whose KMU has not been provisioned fails to boot with
   ``ED25519 signature verification failed -136``.
   Either provision the application signing key to the KMU before programming:

   .. code-block:: console

      west ncs-provision upload -k <signing-key>.pem --keyname UROT_PUBKEY -s nrf54l15

   or, for development, build with the compiled-in key instead:

   .. code-block:: console

      west build -p -b xiao_nrf54l15/nrf54l15/cpuapp samples/sid_end_device -- -DSHIELD=seeed_wio_lr2021 -DSB_CONFIG_MCUBOOT_SIGNATURE_USING_KMU=n

.. note::
   The device also needs Sidewalk manufacturing data in the ``mfg_storage``
   partition before it can register.
   For the provisioning steps, see :ref:`setting_up_sidewalk_prototype`.

License
*******

This document Copyright (c) 2026 Seeed Technology Co., Ltd.

SPDX-License-Identifier: LicenseRef-Nordic-5-Clause

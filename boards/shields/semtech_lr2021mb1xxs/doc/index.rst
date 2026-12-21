.. semtech_lr2021mb1xxs:

Semtech LR2021MB1xxS LoRa Plus Shields
######################################

Overview
********

Semtech provides Arduino compatible shields based on the LR2021 LoRa Plus
transceiver, which supports the sub-GHz and 2.4 GHz bands.
Sidewalk uses only the sub-GHz band for LoRa and FSK.

.. note::
   LR2021 support in the nRF Connect SDK Amazon Sidewalk add-on is
   experimental.

Pins Assignment of the Semtech LR2021MB1xxS Shield
==================================================

+------------+-----------------------+
| Shield Pin | Function              |
+============+=======================+
| A0         | LR2021 NRESET         |
+------------+-----------------------+
| D3         | LR2021 BUSY           |
+------------+-----------------------+
| D5         | LR2021 DIO9 (IRQ)     |
+------------+-----------------------+
| D7         | LR2021 SPI NSS        |
+------------+-----------------------+
| D11        | LR2021 SPI MOSI       |
+------------+-----------------------+
| D12        | LR2021 SPI MISO       |
+------------+-----------------------+
| D13        | LR2021 SPI SCK        |
+------------+-----------------------+

Programming
***********

Set ``-DSHIELD="simple_arduino_adapter;semtech_lr2021mb1xxs"`` when you invoke
``west build``. The shield selects ``CONFIG_SIDEWALK_SUBGHZ_RADIO_LR2021``
automatically. For example, to build the DUT sample:

.. code-block:: console

   west build -p -b nrf54l15dk/nrf54l15/cpuapp samples/sid_end_device -- -DSHIELD="simple_arduino_adapter;semtech_lr2021mb1xxs" -DOVERLAY_CONFIG="overlay-dut.conf"

License
*******

SPDX-License-Identifier: LicenseRef-Nordic-5-Clause

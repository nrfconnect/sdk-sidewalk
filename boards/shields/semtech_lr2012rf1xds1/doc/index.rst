.. semtech_lr2012rf1xds1:

Semtech LR2012RF1XDS1 LoRa Plus RF Board
########################################

Overview
********

The LR2012RF1XDS1 is the RF board of the Semtech LR2012 evaluation kit
(``LR2012EVK1xxS1``).
The LR2012 is the sub-GHz-only member of the LR20xx LoRa Plus family
(150 - 960 MHz).
It is pin and command compatible with the LR2021, but has no 2.4 GHz path.

.. note::
   LR2012 support in the nRF Connect SDK Amazon Sidewalk add-on is
   experimental.

Pins Assignment of the Semtech LR2012RF1XDS1 Board
==================================================

+------------+-----------------------+
| Shield Pin | Function              |
+============+=======================+
| A0         | LR2012 NRESET         |
+------------+-----------------------+
| A1         | LR2012 DIO8 (IRQ)     |
+------------+-----------------------+
| D3         | LR2012 BUSY           |
+------------+-----------------------+
| D7         | LR2012 SPI NSS        |
+------------+-----------------------+
| D11        | LR2012 SPI MOSI       |
+------------+-----------------------+
| D12        | LR2012 SPI MISO       |
+------------+-----------------------+
| D13        | LR2012 SPI SCK        |
+------------+-----------------------+

Wiring to the nRF54L15 DK
=========================

The ``simple_arduino_adapter`` shield names its pins by role and maps them to
nRF54L15 DK pins. Connect the RF board to the DK as follows.

+-------------+---------------------+-----------------------+-------------------+
| Board Pin   | Function            | Adapter pin (role)    | nRF54L15 DK pin   |
+=============+=====================+=======================+===================+
| A0          | NRESET              | A0                    | P2.8              |
+-------------+---------------------+-----------------------+-------------------+
| A1          | DIO8 (IRQ)          | D5                    | P1.11             |
+-------------+---------------------+-----------------------+-------------------+
| D3          | BUSY                | D3                    | P2.6              |
+-------------+---------------------+-----------------------+-------------------+
| D7          | SPI NSS             | D7                    | P0.0              |
+-------------+---------------------+-----------------------+-------------------+
| D11         | SPI MOSI            | D11                   | P0.1              |
+-------------+---------------------+-----------------------+-------------------+
| D12         | SPI MISO            | D12                   | P0.2              |
+-------------+---------------------+-----------------------+-------------------+
| D13         | SPI SCK             | D13                   | P0.3              |
+-------------+---------------------+-----------------------+-------------------+
| 3V3, GND    | Power               | \-                    | 3V3, GND          |
+-------------+---------------------+-----------------------+-------------------+

Programming
***********

Set ``-DSHIELD="simple_arduino_adapter;semtech_lr2012rf1xds1"`` when you invoke
``west build``. The shield selects ``CONFIG_SIDEWALK_SUBGHZ_RADIO_LR2012``
automatically. For example, to build the DUT sample:

.. code-block:: console

   west build -p -b nrf54l15dk/nrf54l15/cpuapp samples/sid_end_device -- -DSHIELD="simple_arduino_adapter;semtech_lr2012rf1xds1" -DOVERLAY_CONFIG="overlay-dut.conf"

License
*******

SPDX-License-Identifier: LicenseRef-Nordic-5-Clause

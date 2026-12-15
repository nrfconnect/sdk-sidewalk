.. _migration_guide_addon_latest:

Migration guide for Amazon Sidewalk Add-On v2.0.99
##################################################

.. contents::
   :local:
   :depth: 2

This guide assists you in migrating from Amazon Sidewalk Add-On v2.0.0 to v2.0.99.

Overview
********

Amazon Sidewalk Add-On v2.0.99 protects MCUboot in the :ref:`sidewalk_end_device` sample with the ``CONFIG_NCS_MCUBOOT_DISABLE_SELF_RWX`` Kconfig option on the nRF54L15, nRF54LM20, and nRF54LV10 SoCs.
To fit the region that this option can lock, the flash layout of the sample changes on the nRF54L15 SoC.

Refer to the :ref:`sidewalk_changelog` for more details.

Migration steps
***************

#. Navigate to the Amazon Sidewalk Add-On repository (the :file:`sidewalk` directory in your west workspace).

#. Update the Add-On repository to the latest revision of the ``main`` branch from the `sdk-sidewalk`_ GitHub repository.

   The commands below assume a Git remote named ``ncs`` that points to `sdk-sidewalk`_.
   If your remote uses a different name, substitute it for ``ncs``.

   .. code-block:: console

      git fetch ncs
      git checkout ncs/main

#. From your west workspace root (the parent directory of :file:`sidewalk`), update the nRF Connect SDK and other west manifest projects:

   .. code-block:: console

      west update

#. Perform a clean build:

   .. code-block:: console

      west build -p -b <board_target> <sidewalk_application>

After a successful build, review the following sections that apply to your product.

.. _migration_latest_nrf54l15_layout:

Flash layout on the nRF54L15 SoC
================================

For the ``nrf54l15dk/nrf54l15/cpuapp`` and ``nrf54l15dk/nrf54l15/cpuapp/ns`` board targets, the :ref:`sidewalk_end_device` sample uses a new flash layout with a 28 KB MCUboot partition.
Devices programmed with the previous layout cannot be updated to the new one using DFU.
To keep updating such devices, keep the previous partition layout in your application and protect MCUboot with the ``CONFIG_FPROTECT`` Kconfig option, as the previous 48 KB MCUboot partition does not fit the region that ``CONFIG_NCS_MCUBOOT_DISABLE_SELF_RWX`` can lock.

Troubleshooting
***************

When encountering issues, check the following:

* For linker or boot issues, perform a pristine build:

  .. code-block:: console

     west build -p -b <board_target> <your_application>

* For other issues, ensure all dependencies are up to date:

  .. code-block:: console

     west update

.. note::

   For additional support, refer to the `known issues page on the main branch`_ or consult the Amazon Sidewalk documentation.

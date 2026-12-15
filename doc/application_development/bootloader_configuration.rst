.. _bootloader_configuration:

Bootloader configuration
########################

.. contents::
   :local:
   :depth: 2

This page describes recommended bootloader configuration for Sidewalk products based on nRF Connect SDK.
If you are migrating existing products, refer to the :ref:`release_notes_migration_guides` and :ref:`release_notes` for compatibility information.

Secure bootloader chain
************************

A secure boot chain ensures that only authenticated firmware runs on the device.
Implement one of the following layouts, as described in the :doc:`Secure bootloader chain <nrf:app_dev/bootloaders_dfu/mcuboot_nsib/bootloader>` documentation:

* MCUboot only (immutable) - Use non-upgradable MCUboot as the immutable bootloader.
  Enable it with the sysbuild Kconfig option ``SB_CONFIG_BOOTLOADER_MCUBOOT=y``.
* :doc:`nRF Secure Immutable Bootloader (NSIB) <nrf:samples/bootloader/README>` followed by upgradable MCUboot - This layout allows both application updates and MCUboot updates while keeping an immutable root of trust.
  Enable it with the sysbuild Kconfig options ``SB_CONFIG_SECURE_BOOT_APPCORE=y`` and ``SB_CONFIG_BOOTLOADER_MCUBOOT=y``.

In both layouts, ensure the immutable bootloader is locked from modification by applying one of the following methods:

* On the nRF54L Series platforms, enable the ``CONFIG_NCS_MCUBOOT_DISABLE_SELF_RWX`` Kconfig option in the MCUboot configuration.
  Before booting the application, MCUboot locks its own partition against reads, writes, and execution until the next reset, using a region of the RRAM controller.
  The region covers at most 31 KB on the nRF54L15 and nRF54L10 SoCs, and 127 KB on the nRF54LM20 and nRF54LV10 SoCs, so the MCUboot partition must fit in it.
  For example, the :ref:`sidewalk_end_device` sample uses a 28 KB MCUboot partition on the nRF54L15 SoC.
* Enable the ``CONFIG_FPROTECT`` Kconfig option in the bootloader configuration to self-lock the bootloader area at runtime.
  This option only blocks writes, so the application can still read and execute the bootloader.
  Use it on the nRF52 Series platforms, or if the MCUboot partition is too large for the ``CONFIG_NCS_MCUBOOT_DISABLE_SELF_RWX`` Kconfig option.
* Use the ``UICR.BOOTCONF`` register to permanently lock the bootloader area on the supported nRF54L Series platforms.

Application image signing
*************************

MCUboot verifies the application image signature before boot.
Configure the signing algorithm and the storage location for verification public keys as described in the following sections.
These settings apply to firmware delivered through any update mechanism, including Sidewalk Device Firmware Update (DFU) (see :ref:`sidewalk_configuration`).

Configuring the signature algorithm
===================================

MCUboot supports multiple signature algorithms for application image verification.
Prefer the following signature algorithm, depending on the platform:

* On the nRF54L Series platforms, prefer the ED25519 algorithm.
  Enable it with the sysbuild Kconfig option ``SB_CONFIG_BOOT_SIGNATURE_TYPE_ED25519=y``.
* On the nRF52 Series platforms, prefer the ECDSA algorithm with the P-256 curve.
  Enable it with the sysbuild Kconfig option ``SB_CONFIG_BOOT_SIGNATURE_TYPE_ECDSA_P256=y``.

Storing public keys in the Key Management Unit (nRF54L Series platforms)
========================================================================

On nRF54L Series platforms, prefer storing verification public keys in the Key Management Unit (KMU) rather than embedding them in the bootloader image.
This approach supports the key revocation policy and keeps the active verification key out of the bootloader binary.

If you also store Sidewalk keys in the KMU, see :ref:`secure_storage` and ensure bootloader and application key slots do not overlap.

Enable the following sysbuild Kconfig options:

* ``SB_CONFIG_MCUBOOT_SIGNATURE_USING_KMU=y``
* ``SB_CONFIG_MCUBOOT_GENERATE_DEFAULT_KEY_FILE=y`` - Generates the default KMU provisioning file from the configured signing key during the build process.

Optionally, configure the following MCUboot image Kconfig options:

* ``CONFIG_BOOT_SIGNATURE_KMU_SLOTS=<count>`` - Configures the number of verification key generations.
* ``CONFIG_BOOT_KEYS_REVOCATION=y`` - Revokes older key generations after a valid update signed with a newer key.

Downgrade protection
********************

Enable downgrade protection so an attacker cannot install older firmware that reintroduces fixed vulnerabilities.
Use one of the following approaches:

* Software-based MCUboot downgrade protection.
  Enable overwrite-only mode (``SB_CONFIG_MCUBOOT_MODE_OVERWRITE_ONLY=y``) and downgrade checks (MCUboot image Kconfig option ``CONFIG_MCUBOOT_DOWNGRADE_PREVENTION=y``).
  Set the application image version with ``CONFIG_MCUBOOT_IMGTOOL_SIGN_VERSION`` as part of the release process.
* Hardware-based downgrade protection using a monotonic counter.
  Enable downgrade protection with the sysbuild Kconfig option ``SB_CONFIG_MCUBOOT_HARDWARE_DOWNGRADE_PREVENTION=y``.
  Configure the number of available hardware counter slots with ``SB_CONFIG_MCUBOOT_HW_DOWNGRADE_PREVENTION_COUNTER_SLOTS``, and the current counter value with ``SB_CONFIG_MCUBOOT_HW_DOWNGRADE_PREVENTION_COUNTER_VALUE``.

.. note::

  The hardware-based approach provides stronger protection against downgrade attacks, but it limits the number of firmware updates to the number of available hardware counter slots.
  Enable it only if the expected number of firmware updates fits within the available counter slots.

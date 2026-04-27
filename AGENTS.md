# AGENTS.md

Agent instructions for the **nRF Connect SDK Amazon Sidewalk** repository.
Applies to Claude Code, GitHub Copilot, Cursor, Codex, and similar AI coding assistants.

## Conventions inherited from nRF Connect SDK and Zephyr

This repository is an add-on of nRF Connect SDK (NCS), which uses Zephyr as a base. The `nrf` and
`zephyr` repositories have their own `AGENTS.md` files, which are not loaded automatically from here.

Always read both files and follow them alongside this one:

1. Try `../nrf/AGENTS.md` and `../zephyr/AGENTS.md`.
2. If a file does not exist, locate the project with west: `west list -f "{abspath}" nrf` (or
   `zephyr`). Then read `AGENTS.md` at the top of the printed path.
3. If west cannot find it (the command fails, or the path or file is missing), stop and ask the user
   to run `west update`. Do not guess at NCS or Zephyr conventions without those files.

While NCS and Zephyr conventions are used as a base for this repository, there are some differences.
In case of conflicting instructions the rules from this file take priority, then the ones from
`nrf`, then the ones from `zephyr`.

Any of the checks or builds might fail if any of the projects are out of sync. In such case ask the
user to run `west update`. Do not try to fix issues until you ensure that the workspace is synced.

For anything that is not explicitly stated in this file or in the inherited `AGENTS.md` files, keep
the style and conventions already used in this repository.

## Knowledge Sources

Prefer up-to-date sources over built-in knowledge:

- **[Nordic MCP](https://docs.nordicsemi.com/r/bundle/nordic-mcp/page/index.html)** (if available) — nRF Connect SDK, Zephyr, west, Kconfig and Nordic product documentation.
- **Project documentation** — reStructuredText in `doc/`, starting at `doc/index.rst` (see [Documentation](#documentation)).

Fall back to project docs and web search if the MCP server is not available.

## Project Overview

Platform Abstraction Layer (PAL) and sample application for Amazon Sidewalk on Nordic nRF hardware
(nRF52840, nRF54L series). It targets Zephyr RTOS with BLE, LoRa and FSK link types. The Sidewalk
protocol core is shipped as prebuilt `.a` libraries. nRF5340 is not supported.

## Build System

This repository lives inside a west workspace: the workspace root is the **parent directory** of
this repo (where `.west/` resides). Run commands from there; check that `../.west` exists, otherwise
point the user to `doc/setting_up_sidewalk_environment/setting_up_sdk.rst`.

The required NCS version is `projects[name=nrf].revision` in `west.yml`. `west` is not on PATH: run it
through `nrfutil toolchain-manager launch --ncs-version <ncs-version> --chdir .. -- west ...`.
Check `nrfutil toolchain-manager list`; if the exact version is missing, use the closest installed
one and tell the user, or ask them to install it (`nrfutil toolchain-manager install --ncs-version <ncs-version>`).

```bash
# Build (default: hello app, BLE link) and flash
west build -b nrf54l15dk/nrf54l15/cpuapp sidewalk/samples/sid_end_device --sysbuild
west flash
```

`west flash --erase` and `--recover` wipe `mfg_storage`, so the device must be re-provisioned.
Warn the user before suggesting either option.

Variants (LoRa/FSK, DUT, demo, shields) are overlays and snippets described in
`doc/samples/sid_end_device.rst`. Read it instead of guessing options.

## Documentation

Read the relevant `.rst` files before answering questions about setup, building, flashing, testing or
releases. Follow the `toctree`s from `doc/index.rst`. Useful entry points:

- `doc/setting_up_sidewalk_environment/` — environment, SDK, prototype and manufacturing setup
- `doc/samples/` — samples and variants
- `doc/testing.rst` — testing
- `doc/compatibility_matrix.rst` — supported hardware and NCS versions
- `doc/releases_and_migration/`, `doc/known_issues.rst` — release notes, migration, known issues

## Architecture

```
Application (samples/sid_end_device/src/{hello,sensor_monitoring,cli,sbdt})
    ↓
Sidewalk thread + message queue (sidewalk.c / sidewalk_events.c)
    ↓
Sidewalk protocol core (prebuilt libs: lib/{debug,release}/{cortex-m4,cortex-m33})
    ↓
PAL (subsys/sal/sid_pal/)
    ↓
Zephyr drivers + Semtech radio drivers (subsys/semtech/)
```

- `lib/` — prebuilt Sidewalk libraries
- `subsys/sal/` — PAL implementations (BLE, radio, crypto, storage, timers, serial bus); `common/` has the interface headers
- `subsys/semtech/` — SX126x, LR11xx radio drivers
- `subsys/app_utils`, `subsys/demo`, `subsys/nrf70_location` — application helpers, demo and Wi-Fi location support
- `utils/` — TLV, settings, buttons, state notifier, nanopb, DFU
- `tests/unit_tests/` — x86 unit tests; `tests/{integration,validation,manual}` — hardware tests
- `scripts/west_commands/` — the `west sid` command; `tools/provision/` — provisioning scripts
- `test_config.yaml` — Twister test levels

The sample runs a dedicated Zephyr thread fed by a `K_MSGQ` event queue. Sidewalk callbacks post
events and the thread dispatches them to handlers in `sidewalk_events.c`.

## Manufacturing Data

Devices need credentials written to the `mfg_storage` partition. Use `west sid provision`, which reads
the partition address from the build output, generates the HEX file and flashes it:

```bash
west sid provision -d <build_dir> -C certificate.json
# or: -W wireless_device.json -D device_profile.json
```

`certificate.json` and the generated mfg HEX contain private keys. Never put them in public issues,
PRs or repositories.

Manual flow with `tools/provision/provision.py` and details: `doc/setting_up_sidewalk_environment/setting_up_sidewalk_prototype.rst`.

## CI

Workflows are in `.github/workflows/`. To run the checks locally from the workspace root, take the
commands from `validate_code_style.yml` (compliance via `sidewalk/scripts/ci/sid_compliance.py`,
formatting, license) and `run_tests.yml` (x86 unit tests via Twister with
`--test-config sidewalk/test_config.yaml --level Github_tests`). Compliance needs
`zephyr/scripts/requirements-compliance.txt` installed and `zephyr/zephyr-env.sh` sourced.

# Pocket/OS

*Honey Badger Universe LLC — HB OS Foundry*

An independent experimental operating-system project for HP iPAQ handheld computers. The initial goal is to establish a safe, reproducible development path for the actual target device before choosing a kernel architecture or attempting native boot.

## Status

Planning and hardware discovery only. No bootable image, firmware, drivers or physical hardware qualification yet. The exact iPAQ model, processor, memory map, bootloader and recovery procedure are not confirmed.

## Architecture objectives

- Identify the exact model, board revision, CPU/ISA, RAM, storage, display, input, power management and available debug/serial interfaces.
- Document the stock firmware, boot chain, verified backup and recovery options; prefer non-destructive RAM boot or emulation when feasible.
- Choose the toolchain and kernel design only after hardware discovery. Keep hardware-specific drivers separate from portable kernel and application interfaces.
- Aim for a lightweight native interface, local applications, file management and reliable suspend/resume where supported.
- Explore optional HB Link interoperability once the transport and core platform are qualified.
- Use host-side tests, emulation where applicable and explicit device-level qualification before distributing images.

## Development milestones

1. Hardware identification and recovery plan.
2. Reproducible toolchain and host test harness.
3. Minimal non-destructive boot or emulator proof of concept.
4. Console, memory, timers, display and input bring-up.
5. Storage, power management, native applications and optional HB Link integration.

Do not flash or alter the bootloader until the exact target, backup and recovery path are verified. Keep proprietary ROM images, private device data and credentials out of the repository.

## Project family

Pocket/OS is an independent system within [HB OS Foundry](https://github.com/HoneyBadgerUniverseLLC/HB_OS_Foundry). It retains its own source, hardware targets, build and release process. Source licensing will be established before implementation or distribution; upstream components retain their own licenses.

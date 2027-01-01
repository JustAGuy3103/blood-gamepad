# Changelog

Newest version first. Each version lists what changed and what does not work.

## Unreleased

### Changed

- The project is pinned to Blood 0.0.30, because that version refuses projects with an older pin. The
  library itself is the same as in 0.1.0.

## 0.1.0 (2026-12-30)

The first release: game controllers on Linux.

### Does not work

- Windows and macOS.
- Joysticks, steering wheels and very old controllers, which the kernel does not report as `BTN_GAMEPAD`.
- Motion sensors, touchpads, lights, batteries and extra paddles.
- Controllers over SSH, unless the user may read the devices.
- Building a checkout of this version with Blood 0.0.30, because of its pin. Use the branch `main`. As a dependency
  (`blood pkg add`) the library works with Blood 0.0.28 and 0.0.30.

### Not tried yet

- Real controllers. Simulated ones and a real Linux kernel were used, so buttons may be swapped on some.

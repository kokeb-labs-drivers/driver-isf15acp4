# Changelog

All notable changes to this repository are listed here. Versions follow [Semantic Versioning](https://semver.org/).
Entries under **Breaking** need source changes in code that used the affected API; any of them calls for a major
version bump (a minor bump before 1.0).

## [Unreleased]

### Breaking

- A `ReadSwitch()`, `NowMs()` or `Log()` hook with the wrong parameters is a compile error. It was taken for a
  missing hook and never called. A port with such a member under a hook's name must correct its signature or rename
  it.

### Added

- ISF15ACP4 driver, first version: a 96 x 64 colour OLED on write-only SPI and a debounced switch.
  - Power sequence: the OLED supply is never enabled before the controller is reset and configured; the power-down
    always runs.
  - The SSD1331 command set: display on, dim and off, remap and colour depth, contrast, master current, pre-charge,
    VCOMH, gray scale, pixel windows in three depths, the drawing engine, scrolling, the command lock.
  - Switch: debounce, press, release, long press and repeat; idle dim and sleep with wake on a press.
  - Presets for the ISC15ANP4 and ISC01P variants.
  - Tests against an independent model of the controller with fault injection, mutation checks of the safety
    logic, a fuzz target, and compile-fail tests of the port contract.
  - Not verified on hardware; see docs/limitations.md.
- Declares its hardware level in `driver.yml` (`hardware.level: H0`, host model only) and in the README badge; nothing
  in this driver is verified on a chip.

### Changed

- The ESP32 examples build with espidf-tools v1.1.0, which takes ESP-IDF v5.5.7 (Mbed TLS 3.6.8 security fixes) instead
  of the moving `release/v5.5`; the CI container has the same commit.
- **plan-driver skill: the driver stands on its own.** The plan no longer surveys kb-core or proposes
  concepts to it; section 5 lists what the driver asks of its own port and board instead.
- Takes driver-template #45: `tools/preflight.sh --container` also runs the ESP32 example builds and the MISRA scan, and
  the host tests accept the GCC 10 floor.
- Builds and passes its tests with the declared compiler floor, GCC 10 and Clang 13 (`language.compilers`), as the
  weekly floor job checks.
- The `_u8`, `_u16` and `_u32` literal operators are `constexpr` instead of `consteval` on Clang 13 (Clang 13 leaves a
  consteval call in a template member unevaluated and then fails to link); a literal that does not fit is still a
  compile error where it is a constant expression, and traps where it is not. Other compilers are unchanged.

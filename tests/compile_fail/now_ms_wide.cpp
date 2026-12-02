// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The driver-isf15acp4 authors
/**
 * @file now_ms_wide.cpp
 * @brief Must NOT compile: a NowMs hook that returns a 64-bit count would hide a wrapping counter
 * from the debouncer, so the driver rejects it.
 *
 * EXPECT: NowMs hook must be
 */
#include <cstddef>
#include <cstdint>

#include "isf15acp4.hpp"

class WideClockPort : public isf15acp4::SpiInterface<WideClockPort> {
public:
  bool EnsureInitialized() noexcept {
    return true;
  }
  bool Write(isf15acp4::DataKind kind, const uint8_t* data, std::size_t len) noexcept {
    static_cast<void>(kind);
    static_cast<void>(data);
    return len > 0U;
  }
  bool GpioSet(isf15acp4::CtrlPin pin, isf15acp4::GpioSignal signal) noexcept {
    static_cast<void>(pin);
    static_cast<void>(signal);
    return true;
  }
  void DelayUs(uint32_t us) noexcept {
    static_cast<void>(us);
  }
  uint64_t NowMs() noexcept {
    return 0U;
  }
};

int main() {
  WideClockPort port;
  isf15acp4::ISF15ACP4<WideClockPort> display(port);
  return static_cast<int>(display.EnsureInitialized().error);
}

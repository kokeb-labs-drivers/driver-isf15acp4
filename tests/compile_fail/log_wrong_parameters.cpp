// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Kokeb Labs
/**
 * @file log_wrong_parameters.cpp
 * @brief Must NOT compile: a `Log` hook with the wrong parameters is a mistake, not "no hook"
 * (handbook KB-CPP20-007).
 *
 * EXPECT: Log hook must be
 */
#include <cstddef>
#include <cstdint>

#include "isf15acp4.hpp"

class WrongHookPort : public isf15acp4::SpiInterface<WrongHookPort> {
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
  void Log(const char* message) noexcept {
    static_cast<void>(message);
  }
};

int main() {
  WrongHookPort port;
  isf15acp4::ISF15ACP4<WrongHookPort> display(port);
  return static_cast<int>(display.EnsureInitialized().error);
}

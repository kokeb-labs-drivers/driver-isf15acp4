// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Kokeb Labs
/**
 * @file test_limits.cpp
 * @brief Command lengths, both sides of the configuration limits, what a scroll does and does not
 * refuse, and that the settings changed at run time are reported back.
 */
#include <array>
#include <cstdint>
#include <span>

#include "test_support.hpp"

namespace {

using namespace isf15acp4_test;
namespace reg = is::reg;

// Parameter bytes of the longer commands (Table 10), and bytes per pixel (Table 9).
static_assert(is::detail::ParameterCount(reg::kDrawLine) == 7);
static_assert(is::detail::ParameterCount(reg::kCopy) == 6);
static_assert(is::detail::ParameterCount(reg::kDimMode) == 5);
static_assert(is::detail::ParameterCount(reg::kScrollSetup) == 5);
static_assert(is::detail::BytesPerPixel(is::ColorDepth::Colors256) == 1U);
static_assert(is::detail::BytesPerPixel(is::ColorDepth::Colors65k) == 2U);
static_assert(is::detail::BytesPerPixel(is::ColorDepth::Colors65kFormat2) == 3U);

// A valid configuration can be checked at build time.
constexpr is::CheckedConfig kChecked{is::Config{}};
static_assert(kChecked.Get().variant == is::Variant::Isf15acp4);

constexpr is::Error ValidateButton(uint32_t debounce_ms, uint32_t long_press_ms) {
  is::ButtonConfig b{};
  b.debounce_ms = debounce_ms;
  b.long_press_ms = long_press_ms;
  return is::Validate(b);
}
static_assert(ValidateButton(1000U, 1001U) == is::Error::Ok);
static_assert(ValidateButton(1001U, 2000U) == is::Error::InvalidArgument);
static_assert(ValidateButton(20U, is::kButtonTimeMaxMs) == is::Error::Ok);
static_assert(ValidateButton(20U, is::kButtonTimeMaxMs + 1U) == is::Error::InvalidArgument);

/// The default configuration with one change.
template <class Change>
constexpr is::Error ValidateWith(Change change) {
  is::Config c{};
  change(c);
  return is::Validate(c);
}
static_assert(ValidateWith([](is::Config& c) { c.phase2 = reg::kPhaseMax; }) == is::Error::Ok);
static_assert(ValidateWith([](is::Config& c) { c.phase2 = reg::kPhaseMax + 1U; }) ==
              is::Error::InvalidArgument);
static_assert(ValidateWith([](is::Config& c) { c.vcc_off_ms = is::kWaitMaxMs; }) == is::Error::Ok);
static_assert(ValidateWith([](is::Config& c) { c.vcc_off_ms = is::kWaitMaxMs + 1U; }) ==
              is::Error::InvalidArgument);

TEST_CASE("limits: the largest master current and clock fields are accepted") {
  Fixture f;
  REQUIRE(f.Up());
  CHECK(f.drv.SetMasterCurrent(reg::kMasterCurrentMax).ok());
  CHECK(f.drv.SetMasterCurrent(reg::kMasterCurrentMax + 1U).error == is::Error::InvalidArgument);
  CHECK(f.drv.SetClock(15U, 15U).ok());
  CHECK(f.drv.SetClock(16U, 0U).error == is::Error::InvalidArgument);
  CHECK(f.drv.SetClock(0U, 16U).error == is::Error::InvalidArgument);
}

TEST_CASE("limits: a filled rectangle with its corners reversed is refused") {
  Fixture f;
  REQUIRE(f.Up());
  const int writes = f.GetRig().writes;
  CHECK(f.drv.FillRectangle(10, 0, 5, 5, is::kRed, is::kRed).error == is::Error::InvalidArgument);
  CHECK(f.drv.FillRectangle(0, 10, 5, 5, is::kRed, is::kRed).error == is::Error::InvalidArgument);
  CHECK_EQ(f.GetRig().writes, writes); // nothing sent
}

TEST_CASE("limits: a running scroll does not refuse the settings, only RAM writes") {
  Fixture f;
  REQUIRE(f.Up());
  REQUIRE(f.drv.SetupScroll(is::ScrollSetup{}).ok());
  REQUIRE(f.drv.ActivateScroll().ok());
  REQUIRE(f.drv.IsScrolling());
  CHECK(f.drv.SetContrast(0x80, 0x80, 0x80).ok());
  CHECK(f.drv.SetRemap(f.drv.GetConfig().remap).ok());
  CHECK(f.drv.SetDimSettings(f.drv.GetConfig().dim).ok());
  CHECK(f.drv.Nop().ok());
  CHECK(f.drv.Clear().error == is::Error::ScrollActive);
}

TEST_CASE("limits: GetConfig reports the linear gray scale after it is selected") {
  is::Config c{};
  c.linear_gray_scale = false;
  Fixture f(c);
  REQUIRE(f.Up());
  REQUIRE(f.drv.UseLinearGrayScale().ok());
  CHECK(f.drv.GetConfig().linear_gray_scale);
}

TEST_CASE("limits: the command channel sends 1 to kMaxCommandBytes bytes and nothing else") {
  Fixture f;
  REQUIRE(f.drv.EnsureInitialized().ok());
  is::detail::WriteBus<FullPort> bus(f.port);
  const std::array<uint8_t, is::detail::kMaxCommandBytes + 1U> bytes{};
  const int writes = f.GetRig().writes;
  CHECK(bus.Command(std::span<const uint8_t>{bytes}.first(0U)) == is::Error::InvalidArgument);
  CHECK(bus.Command(std::span<const uint8_t>{bytes}) == is::Error::InvalidArgument);
  CHECK_EQ(f.GetRig().writes, writes);
}

TEST_CASE("limits: each re-map flag sets its own bit of A0h (Table 10)") {
  Fixture f;
  REQUIRE(f.Up());
  is::Remap r{};
  r.com_left_right_swap = false;
  r.com_split_odd_even = false;
  r.depth = is::ColorDepth::Colors256;
  REQUIRE(f.drv.SetRemap(r).ok());
  CHECK_EQ(f.GetChip().RemapByte(), 0x00U);
  r.vertical_increment = true;
  r.column_reverse = true;
  r.reverse_colour_order = true;
  r.com_left_right_swap = true;
  REQUIRE(f.drv.SetRemap(r).ok());
  CHECK_EQ(f.GetChip().RemapByte(), 0x0FU);
}

TEST_CASE("limits: every setter that writes no RAM is accepted while scrolling") {
  Fixture f;
  REQUIRE(f.Up());
  REQUIRE(f.drv.SetupScroll(is::ScrollSetup{}).ok());
  REQUIRE(f.drv.ActivateScroll().ok());
  CHECK(f.drv.SetStartLine(0).ok());
  CHECK(f.drv.SetDisplayMode(is::DisplayMode::Normal).ok());
  CHECK(f.drv.SetPhasePeriods(1, 1).ok());
  CHECK(f.drv.WriteWindow(0, 0, 1, 1, std::array<is::Color, 1>{is::kRed}).error ==
        is::Error::ScrollActive);
}

TEST_CASE("limits: the largest pre-charge level, phases, waits and scroll steps are accepted") {
  is::Config c{};
  c.precharge_level = reg::kPrechargeSteps;
  c.phase1 = reg::kPhaseMax;
  c.vcc_settle_ms = is::kWaitMaxMs;
  c.button.repeat_interval_ms = 10000U;
  CHECK(is::Validate(c) == is::Error::Ok);
  c.button.repeat_interval_ms = 10001U;
  CHECK(is::Validate(c) == is::Error::InvalidArgument);

  Fixture f;
  REQUIRE(f.Up());
  is::DimSettings dim = f.drv.GetConfig().dim;
  dim.precharge = reg::kPrechargeSteps;
  CHECK(f.drv.SetDimSettings(dim).ok());
  is::ScrollSetup s{};
  s.columns = reg::kScrollColumnsMax;
  s.vertical = reg::kScrollRowsMax;
  CHECK(f.drv.SetupScroll(s).ok());
}

TEST_CASE("limits: a pixel just past the right or bottom edge is refused") {
  Fixture f;
  REQUIRE(f.Up());
  const uint8_t width = 96;
  const uint8_t height = 64;
  CHECK(f.drv.DrawLine(width, 0, 0, 0, is::kRed).error == is::Error::InvalidArgument);
  CHECK(f.drv.DrawLine(0, height, 0, 0, is::kRed).error == is::Error::InvalidArgument);
  CHECK(f.drv.DrawLine(0, 0, width, 0, is::kRed).error == is::Error::InvalidArgument);
  CHECK(f.drv.DrawLine(0, 0, 0, height, is::kRed).error == is::Error::InvalidArgument);
}

TEST_CASE("limits: raw window bytes longer than one transfer all reach the panel") {
  Fixture f;
  REQUIRE(f.Up());
  static const std::array<uint8_t, std::size_t{96} * 64U * 2U> kFrame{};
  const uint64_t before = f.GetChip().DataBytes();
  REQUIRE(f.drv.WriteWindowRaw(0, 0, 96, 64, std::span<const uint8_t>{kFrame}).ok());
  CHECK_EQ(f.GetChip().DataBytes() - before, kFrame.size());
}

} // namespace

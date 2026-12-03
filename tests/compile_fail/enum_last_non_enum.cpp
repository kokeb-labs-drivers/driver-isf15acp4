// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The driver-isf15acp4 authors
/**
 * @file enum_last_non_enum.cpp
 * @brief Must NOT compile: `detail::EnumLast` names the last enumerator of an enumeration, so an
 * integer type does not satisfy its constraint (handbook KB-CPP20-005, -026).
 *
 * EXPECT: Enumeration
 */
#include "isf15acp4_detail.hpp"

int main() {
  const isf15acp4::detail::EnumLast<int>* last = nullptr;
  return last == nullptr ? 0 : 1;
}

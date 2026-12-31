// Copyright (c) 2026 QuanuX
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <stdexcept>
inline void check(bool valid) {
  if (!valid)
    throw std::runtime_error("test assertion failed");
}
template <class Exception = std::invalid_argument, class F> void rejects(F fn) {
  try {
    fn();
  } catch (const Exception &) {
    return;
  }
  throw std::runtime_error("invalid replay admitted");
}

#pragma once

#include <cmath>
#include <compare>

namespace si {
// For stored coordinates, cache keys and lossless round trips only.
// Adjacent doubles are distinct, signed zeros match and NaNs are unordered.
// Computed measurements need their own unit-specific error bounds.
constexpr bool exactValue(double a, double b) noexcept {
  return std::is_eq(a <=> b);
}

// An unset axis is represented by NaN in both the snapshot and the live view.
inline bool sameViewBound(double a, double b) noexcept {
  return exactValue(a, b) || (std::isnan(a) && std::isnan(b));
}
} // namespace si

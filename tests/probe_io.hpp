#pragma once
#include "../src/atomic_output.hpp"

namespace probe {
inline si::fs::path regularInput(const si::fs::path &path) {
  if (!si::fs::is_regular_file(si::fs::symlink_status(path)))
    throw si::Error("Expected a regular probe input");
  return si::fs::canonical(path);
}
} // namespace probe

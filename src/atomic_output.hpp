#pragma once
#include "si/core.hpp"
#include <ostream>

namespace si::detail {
// Run the writer in private staging. Publish only after a successful close.
void writeAtomicOutput(const fs::path &, const ProtectedPaths &,
                       std::ios::openmode, const std::function<void(std::ostream &)> &);
}

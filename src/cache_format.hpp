#pragma once
#include "core_internal.hpp"

namespace si {
struct Header {
  char magic[8];
  uint64_t version, n, f, tile, block, metaOffset, metaBytes, size;
  int64_t mtime;
  uint64_t fingerprint, metaChecksum;
  uint64_t dataChecksum, headerChecksum;
  char reserved[400];
};
static_assert(sizeof(Header) == 512);
// Bump independently of payload layout whenever previously accepted input
// becomes invalid. Old caches must not bypass the revised parser.
inline constexpr char parserGrammarRevision = 1;
struct Basis {
  char kind;
  int p, q;
};
uint64_t sliceChecksum(uint64_t offset, const void *p, size_t bytes);
uint64_t cacheHeaderChecksum(Header h);
Metadata decodeMeta(const std::string &s, const Header &h);
std::vector<Basis> parseBasis(const Metadata &m);
Header importFile(const fs::path &source, const fs::path &temporary, Metadata &m, Control *control);
} // namespace si

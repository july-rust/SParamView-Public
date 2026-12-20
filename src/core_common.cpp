#include "core_internal.hpp"
#include "source_digest.hpp"

namespace si {
std::string utf8(const fs::path &p) {
  auto s = p.u8string();
  return {reinterpret_cast<const char *>(s.data()), s.size()};
}
fs::path pathFromUtf8(const std::string &s) {
  return fs::path(
      std::u8string(reinterpret_cast<const char8_t *>(s.data()), s.size()));
}
static void verifyOutputIdentity(const fs::path &output, const ProtectedPaths &sources) {
  if (output.empty() || output.filename().empty())
    throw Error("Invalid output filename");
  // Reject links at the final component (also dangling links), directories
  // and devices. Parent links are resolved for identity.
  const auto target = fs::symlink_status(output);
  if (target.type() != fs::file_type::not_found && !fs::is_regular_file(target))
    throw Error("Output destination must be a regular file or a new file");
  const auto canonical = fs::weakly_canonical(fs::absolute(output));
  for (const auto &source : sources) {
    if (source.empty())
      throw Error("Cannot verify protected source path");
    const auto original = fs::weakly_canonical(fs::absolute(source));
    bool same = canonical == original;
#ifdef _WIN32
    same = same || CompareStringOrdinal(canonical.c_str(), -1,
                                        original.c_str(), -1, TRUE) == CSTR_EQUAL;
#endif
    if (same || (fs::exists(target) && fs::exists(source) &&
                 fs::equivalent(output, source)))
      throw Error("Original Touchstone or protected project is read-only: " + utf8(source));
  }
}
void requireSafeOutput(const fs::path &output, const ProtectedPaths &sources) {
#ifdef _WIN32
  for (int attempt = 0; ; ++attempt) {
    try { verifyOutputIdentity(output, sources); return; }
    catch (const fs::filesystem_error &e) {
      const auto code = e.code();
      const bool transient = code == std::errc::permission_denied ||
          code == std::errc::no_such_file_or_directory ||
          (code.category() == std::system_category() &&
           (code.value() == ERROR_SHARING_VIOLATION ||
            code.value() == ERROR_LOCK_VIOLATION ||
            code.value() == ERROR_ACCESS_DENIED));
      if (!transient || attempt == 19) throw;
      std::this_thread::sleep_for(std::chrono::milliseconds(25));
    }
  }
#else
  verifyOutputIdentity(output, sources);
#endif
}
void Control::update(double f, const std::string &s) const {
  check();
  if (progress)
    progress(f, s);
}
void check(Control *c) {
  if (c)
    c->check();
}
std::string trim(std::string s) {
  auto a = s.find_first_not_of(" \t\r\n");
  if (a == s.npos)
    return {};
  return s.substr(a, s.find_last_not_of(" \t\r\n") - a + 1);
}
std::string lower(std::string s) {
  for (auto &c : s)
    c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return s;
}
std::vector<std::string> words(const std::string &s) {
  std::istringstream in(s);
  std::vector<std::string> v;
  std::string t;
  while (in >> t)
    v.push_back(t);
  return v;
}
uint64_t positiveInteger(const std::string &s) {
  uint64_t n;
  auto r = std::from_chars(s.data(), s.data() + s.size(), n);
  if (r.ec != std::errc() || r.ptr != s.data() + s.size() || n == 0)
    throw Error("Invalid positive integer: " + s);
  return n;
}
uint64_t hashBytes(const void *p, size_t n,
                          uint64_t h) {
  auto b = static_cast<const unsigned char *>(p);
  for (size_t i = 0; i < n; ++i) {
    h ^= b[i];
    h *= 1099511628211ULL;
  }
  return h;
}
std::string sha256File(const fs::path &path, Control *c) {
  std::ifstream in(path, std::ios::binary);
  if (!in)
    throw Error("Cannot read source: " + utf8(path));
  Sha256 sha;
  std::array<char, 65536> b;
  while (in) {
    check(c);
    in.read(b.data(), b.size());
    sha.add(b.data(), static_cast<size_t>(in.gcount()));
  }
  if (in.bad())
    throw Error("Source read failed");
  return sha.finish();
}

uint64_t fingerprint(const fs::path &path) {
  std::ifstream in(path, std::ios::binary);
  if (!in)
    throw Error("Cannot read: " + utf8(path));
  auto n = fs::file_size(path);
  uint64_t h = hashBytes(&n, sizeof(n));
  std::array<char, 65536> b;
  for (uint64_t off :
       {uint64_t(0), static_cast<uint64_t>(n / 2),
        n > 65536 ? static_cast<uint64_t>(n - 65536) : uint64_t(0)}) {
    in.clear();
    in.seekg(static_cast<std::streamoff>(off));
    if (!in)
      throw Error("Fingerprint seek failed");
    in.read(b.data(), b.size());
    if (in.bad())
      throw Error("Fingerprint read failed");
    h = hashBytes(b.data(), static_cast<size_t>(in.gcount()), h);
  }
  return h;
}
} // namespace si

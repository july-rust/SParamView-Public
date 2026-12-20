#include "core_internal.hpp"
#include "cache_format.hpp"
#include "export_transaction.hpp"

namespace si {
// Pin the OS file object so a pathname replacement cannot mutate an open Revision.
class CacheFile {
public:
#ifdef _WIN32
  HANDLE file = INVALID_HANDLE_VALUE;
  mutable std::mutex readMutex;
#else
  int file = -1;
#endif
  explicit CacheFile(const fs::path &path) {
#ifdef _WIN32
    file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE,
                       nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (file == INVALID_HANDLE_VALUE) throw Error("Cannot open cache");
    BY_HANDLE_FILE_INFORMATION info{};
    if (GetFileType(file) != FILE_TYPE_DISK || !GetFileInformationByHandle(file, &info) ||
        (info.dwFileAttributes & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DIRECTORY)) ||
        info.nNumberOfLinks != 1) {
      CloseHandle(file);
      throw Error("Cache must be a single regular file");
    }
#else
    // Check the actual opened object even if the leaf changed after preflight.
    file = ::open(path.c_str(), O_RDONLY | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC | O_NOCTTY);
    if (file < 0) throw Error("Cannot open cache");
    struct stat info{};
    if (fstat(file, &info) || !S_ISREG(info.st_mode) || info.st_nlink != 1) {
      ::close(file);
      throw Error("Cache must be a single regular file");
    }
#endif
  }
  CacheFile(const CacheFile &) = delete;
  CacheFile &operator=(const CacheFile &) = delete;
  uint64_t size() const {
#ifdef _WIN32
    LARGE_INTEGER n;
    if (!GetFileSizeEx(file, &n) || n.QuadPart < 0) throw Error("Cannot stat cache");
    return uint64_t(n.QuadPart);
#else
    struct stat info{};
    if (fstat(file, &info) || info.st_size < 0) throw Error("Cannot stat cache");
    return uint64_t(info.st_size);
#endif
  }
  // Positional, exact reads keep the validated bytes private to the caller.
  // Unlike a mapped view, an external truncation produces an error, not SIGBUS.
  void readAt(uint64_t offset, void *dest, size_t bytes) const {
    const auto length = size();
    if (offset > length || bytes > length-offset)
      throw Error("Truncated cache; reimport required");
    auto *p = static_cast<char *>(dest);
#ifdef _WIN32
    std::lock_guard<std::mutex> lock(readMutex);
    LARGE_INTEGER position{};
    position.QuadPart = static_cast<LONGLONG>(offset);
    if (!SetFilePointerEx(file, position, nullptr, FILE_BEGIN))
      throw Error("Cannot seek cache");
    while (bytes) {
      DWORD count = 0;
      const DWORD chunk = static_cast<DWORD>(std::min<size_t>(bytes, 1024*1024));
      if (!ReadFile(file, p, chunk, &count, nullptr) || !count)
        throw Error("Cannot read complete cache data");
      p += count; bytes -= count;
    }
#else
    while (bytes) {
      const auto count = pread(file, p, std::min<size_t>(bytes, 1024*1024),
                               static_cast<off_t>(offset));
      if (count < 0 && errno == EINTR) continue;
      if (count <= 0) throw Error("Cannot read complete cache data");
      p += count; bytes -= static_cast<size_t>(count);
      offset += static_cast<uint64_t>(count);
    }
#endif
  }
  Header header() const {
    Header h{};
    readAt(0, &h, sizeof(h));
    return h;
  }
  void verifiedSlice(uint64_t offset, void *dest, size_t bytes,
                     uint64_t checksumOffset) const {
    uint64_t expected = 0;
    readAt(checksumOffset, &expected, sizeof(expected));
    readAt(offset, dest, bytes);
    if (sliceChecksum(offset, dest, bytes) != expected)
      throw Error("Cache slice integrity failed; reimport required");
  }
  void verifyPayload(const Header &h, Control *c) const {
    std::array<char, 65536> buffer{};
    uint64_t value = hashBytes(nullptr, 0);
    for (uint64_t offset = sizeof(Header); offset < h.metaOffset;) {
      check(c);
      auto n = static_cast<size_t>(std::min<uint64_t>(buffer.size(), h.metaOffset-offset));
      readAt(offset, buffer.data(), n);
      value = hashBytes(buffer.data(), n, value);
      offset += n;
    }
    if (value != h.dataChecksum)
      throw Error("Cache payload integrity failed");
  }
  ~CacheFile() {
#ifdef _WIN32
    if (file != INVALID_HANDLE_VALUE) CloseHandle(file);
#else
    if (file >= 0) ::close(file);
#endif
  }
};
// Serialize cache validation, creation and handle acquisition for one target.
// Weak entries keep completed imports from retaining a mutex for every file.
static std::shared_ptr<std::timed_mutex> cacheOpenMutex(const fs::path &target) {
  static std::mutex registryMutex;
  static std::map<fs::path, std::weak_ptr<std::timed_mutex>> registry;
  const auto key = fs::weakly_canonical(target.parent_path()) / target.filename();
  std::lock_guard<std::mutex> guard(registryMutex);
  for (auto it = registry.begin(); it != registry.end();) {
    if (it->second.expired())
      it = registry.erase(it);
    else
      ++it;
  }
  auto &entry = registry[key];
  auto mutex = entry.lock();
  if (!mutex) {
    mutex = std::make_shared<std::timed_mutex>();
    entry = mutex;
  }
  return mutex;
}
std::shared_ptr<Cache> Cache::open(const fs::path &src, const fs::path &dir,
                                   Control *c, bool verify) {
  check(c);
  if constexpr (std::endian::native != std::endian::little)
    throw Error("Only little-endian cache format is supported");
  if (dir.empty() || dir.native().find(fs::path::value_type{}) != fs::path::string_type::npos ||
      src.native().find(fs::path::value_type{}) != fs::path::string_type::npos)
    throw Error("Invalid cache or source path");
  auto source = fs::absolute(src);
  if (!fs::is_regular_file(source))
    throw Error("Touchstone not found: " + utf8(source));
  fs::create_directories(dir);
  auto key = utf8(source.lexically_normal());
  std::ostringstream keyout;
  keyout << std::hex << hashBytes(key.data(), key.size());
  // Resolve the caller-selected directory once. Only the generated leaf belongs below it.
  const auto root = fs::canonical(dir);
  const auto leaf = keyout.str() + ".sicache";
  if (fs::path(leaf).filename() != fs::path(leaf))
    throw Error("Invalid cache filename");
  const auto target = root / leaf;
  auto targetMutex = cacheOpenMutex(target);
  std::unique_lock<std::timed_mutex> targetLock(*targetMutex, std::defer_lock);
  while (!targetLock.try_lock_for(std::chrono::milliseconds(50)))
    check(c);
  check(c);
  // Full source verification is now mandatory for every explicit Cache::open.
  // The legacy flag is retained for API compatibility.
  (void)verify;
  auto cache = std::shared_ptr<Cache>(new Cache);
  Metadata m;
  m.source = utf8(source);
  m.sourceSize = fs::file_size(source);
  m.modified = fs::last_write_time(source).time_since_epoch().count();
  m.fingerprint = fingerprint(source);
  const auto sourceSha = sha256File(source, c);
  if (fs::file_size(source) != m.sourceSize ||
      fs::last_write_time(source).time_since_epoch().count() != m.modified ||
      fingerprint(source) != m.fingerprint)
    throw Error("Source changed during verification; retry");
  Header h{};
  bool valid = false;
  // A cache path must not be a special file, a link, or an alias of the source.
  requireSafeOutput(target, {source});
  if (fs::exists(target)) {
    // Unsafe opens must propagate, not be treated as stale content to rebuild.
    auto candidate = std::make_shared<CacheFile>(target);
    try {
      h = candidate->header();
      auto size = candidate->size();
      if (std::memcmp(h.magic, "SICACH8", 7) || h.version != 8 ||
           h.reserved[0] != parserGrammarRevision ||
          cacheHeaderChecksum(h) != h.headerChecksum || !h.n ||
          !h.f || h.f > m.sourceSize || !h.tile ||
          h.n > uint64_t(std::numeric_limits<int>::max()) ||
          h.n > std::sqrt(double(std::numeric_limits<uint64_t>::max() / 16)) ||
          h.n*h.n > (512ULL*1024*1024)/sizeof(Complex) ||
          h.tile > 64 ||
          h.block != h.tile * (8 + 16 * h.n * h.n) + 8 * (1 + h.n * h.n) ||
          h.metaBytes > 64 * 1024 * 1024 || h.metaOffset > size ||
          h.metaBytes != size - h.metaOffset || h.size != m.sourceSize ||
          h.mtime != m.modified || h.fingerprint != m.fingerprint)
        throw Error("Stale cache");
      if ((h.f - 1) / h.tile + 1 >
              (std::numeric_limits<uint64_t>::max() - 512) / h.block ||
          h.metaOffset != 512 + ((h.f - 1) / h.tile + 1) * h.block)
        throw Error("Truncated cache");
      std::string s(h.metaBytes, '\0');
      candidate->readAt(h.metaOffset, s.data(), s.size());
      if (hashBytes(s.data(), s.size()) != h.metaChecksum)
        throw Error("Corrupt cache metadata");
      auto old = decodeMeta(s, h);
      if (old.source != m.source || sourceSha != old.sha256)
        throw Error("Hash mismatch");
      parseBasis(old);
      candidate->verifyPayload(h, c);
      m = std::move(old);
      cache->file_ = std::move(candidate);
      valid = true;
    } catch (const Cancelled &) {
      throw;
    } catch (const std::exception &) {
      valid = false;
    }
  }
  if (!valid) {
    // Reuse the 020 exclusive staging ownership, but keep cache-specific
    // atomic replacement semantics for open previous-generation handles.
    ExportTransaction tmp(target, {source});
    h = importFile(source, tmp.path(), m, c);
    if (m.sha256 != sourceSha || sha256File(source, c) != sourceSha)
      throw Error("Source changed during import; retry");
    {
      CacheFile staged(tmp.path());
      const auto stagedHeader = staged.header();
      if (std::memcmp(&stagedHeader, &h, sizeof(h)))
        throw Error("Staged cache header integrity failed");
      staged.verifyPayload(h, c);
      std::string metadata(h.metaBytes, '\0');
      staged.readAt(h.metaOffset, metadata.data(), metadata.size());
      if (hashBytes(metadata.data(), metadata.size()) != h.metaChecksum ||
          staged.size() != h.metaOffset+h.metaBytes)
        throw Error("Staged cache metadata integrity failed");
    }
    check(c);
    requireSafeOutput(target, {source});
    atomicReplace(tmp.path(), target, true);
    cache->file_ = std::make_shared<CacheFile>(target);
    const auto opened = cache->file_->header();
    if (std::memcmp(&opened, &h, sizeof(h)))
      throw Error("Cache changed while opening; retry");
    cache->file_->verifyPayload(h, c);
    std::string metadata(h.metaBytes, '\0');
    cache->file_->readAt(h.metaOffset, metadata.data(), metadata.size());
    if (hashBytes(metadata.data(), metadata.size()) != h.metaChecksum ||
        cache->file_->size() != h.metaOffset+h.metaBytes)
      throw Error("Published cache metadata integrity failed");
  }
  cache->path_ = target;
  cache->metadata_ = m;
  cache->tileFrames_ = h.tile;
  cache->blockBytes_ = h.block;
  cache->reused_ = valid;
  targetLock.unlock();
  if (c)
    c->update(1, valid ? "Cache opened" : "Import complete");
  return cache;
}
std::vector<double> Cache::frequencies(Control *c) const {
  std::vector<double> f(metadata_.points);
  std::array<double, 64> values{};
  const auto payloadBytes = tileFrames_ * (8 + 16 * metadata_.ports * metadata_.ports);
  for (uint64_t start = 0; start < metadata_.points; start += tileFrames_) {
    check(c);
    const auto blockOffset = dataOffset_ + (start / tileFrames_) * blockBytes_;
    file_->verifiedSlice(blockOffset, values.data(),
                         static_cast<size_t>(tileFrames_ * 8), blockOffset+payloadBytes);
    auto n = std::min(tileFrames_, metadata_.points - start);
    std::memcpy(f.data() + start, values.data(), static_cast<size_t>(n * 8));
    for (uint64_t k = start; k < start+n; ++k)
      if (!std::isfinite(f[k]) || f[k] < 0 || (k && f[k] <= f[k-1]))
        throw Error("Corrupt cached frequency order; remove cache and reimport");
  }
  return f;
}
std::vector<Complex>
Cache::trace(const std::vector<std::pair<int, double>> &response,
             const std::vector<std::pair<int, double>> &stimulus,
             Control *c) const {
  auto basis = parseBasis(metadata_);
  auto project = [&](const auto &weights) {
    std::map<int, double> v;
    for (auto [p, w] : weights) {
      if (p < 0 || uint64_t(p) >= metadata_.ports)
        throw Error("Port out of range");
      if (!std::isfinite(w)) throw Error("Invalid port weight");
      if (basis.empty())
        v[p] += w;
      else
        for (size_t i = 0; i < basis.size(); ++i) {
          auto b = basis[i];
          if (b.kind == 's' && b.p == p)
            v[int(i)] += w;
          if (b.kind != 's') {
            if (b.p == p)
              v[int(i)] += w / std::sqrt(2.);
            if (b.q == p)
              v[int(i)] += w * (b.kind == 'd' ? -1 : 1) / std::sqrt(2.);
          }
        }
    }
    return v;
  };
  if (response.empty() || stimulus.empty())
    throw Error("Empty port projection");
  auto rw = project(response), sw = project(stimulus);
  std::vector<Complex> result(metadata_.points);
  std::array<Complex, 64> values{};
  const auto payloadBytes = tileFrames_ * (8 + 16 * metadata_.ports * metadata_.ports);
  for (uint64_t start = 0; start < metadata_.points; start += tileFrames_) {
    check(c);
    const auto blockOffset = dataOffset_ + (start / tileFrames_) * blockBytes_;
    auto n = std::min(tileFrames_, metadata_.points - start);
    for (auto [i, a] : rw)
      for (auto [j, b] : sw) {
        if (std::abs(a * b) < 1e-16)
          continue;
        auto offset =
            tileFrames_ * 8 +
            (uint64_t(i) * metadata_.ports + uint64_t(j)) * tileFrames_ * 16;
        const auto index = uint64_t(i) * metadata_.ports + uint64_t(j);
        file_->verifiedSlice(blockOffset+offset, values.data(),
                             static_cast<size_t>(tileFrames_*16),
                             blockOffset+payloadBytes+8*(1+index));
        for (uint64_t k = 0; k < n; ++k) {
          const Complex z = values[k];
          if (!std::isfinite(z.real()) || !std::isfinite(z.imag()))
            throw Error("Corrupt cached sample; remove cache and reimport");
          result[start + k] += a * b * z;
          if (!std::isfinite(result[start+k].real()) || !std::isfinite(result[start+k].imag()))
            throw Error("Invalid projected trace sample");
        }
      }
  }
  return result;
}
} // namespace si

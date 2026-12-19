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
static constexpr char parserGrammarRevision = 1;
// v8 checksums detect accidental corruption, not authenticated tampering.
// Include the byte offset to detect a swapped frequency/trace slice.
static uint64_t sliceChecksum(uint64_t offset, const void *p, size_t bytes) {
  return hashBytes(p, bytes, hashBytes(&offset, sizeof(offset)));
}
static uint64_t cacheHeaderChecksum(Header h) {
  h.headerChecksum = 0;
  return hashBytes(&h, sizeof(h));
}
static void atomicReplace(const fs::path &tmp, const fs::path &dest,
                          [[maybe_unused]] bool preserveOpenCache = false,
                          [[maybe_unused]] bool retryExportSharing = false) {
#ifdef _WIN32
  // Exporters may temporarily contend for delete sharing. Retry boundedly
  // without ever deleting the original or falling back to direct writing.
  DWORD moveError = ERROR_SUCCESS;
  for (int attempt = 0; ; ++attempt) {
    if (MoveFileExW(tmp.c_str(), dest.c_str(),
                    MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
      return;
    moveError = GetLastError();
    if (!retryExportSharing || attempt == 19 ||
        (moveError != ERROR_SHARING_VIOLATION &&
         moveError != ERROR_LOCK_VIOLATION &&
         moveError != ERROR_ACCESS_DENIED))
      break;
    std::this_thread::sleep_for(std::chrono::milliseconds(25));
  }
  {
    // Preserve the actual error from the final attempt.
    DWORD error = moveError;
    const char *operation = "MoveFileExW";
    // An open CacheFile denies MoveFileExW replacement on Windows. ReplaceFileW
    // preserves that handle's old data while publishing the new cache at dest.
    if (preserveOpenCache && moveError == ERROR_ACCESS_DENIED) {
      if (ReplaceFileW(dest.c_str(), tmp.c_str(), nullptr, 0, nullptr, nullptr))
        return;
      error = GetLastError();
      operation = "ReplaceFileW";
    }
    wchar_t buffer[2048]{};
    const DWORD chars = FormatMessageW(
        FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
        nullptr, error, 0, buffer, DWORD(std::size(buffer)), nullptr);
    std::string message = "Windows error message unavailable";
    if (chars) {
      const int bytes = WideCharToMultiByte(
          CP_UTF8, 0, buffer, int(chars), nullptr, 0, nullptr, nullptr);
      if (bytes > 0) {
        message.resize(size_t(bytes));
        if (!WideCharToMultiByte(CP_UTF8, 0, buffer, int(chars),
                                 message.data(), bytes, nullptr, nullptr))
          message = "Windows error message unavailable";
        while (!message.empty() &&
               (message.back() == '\r' || message.back() == '\n'))
          message.pop_back();
      }
    }
    std::ostringstream detail;
    detail << "Cannot commit file\nOperation: " << operation;
    if (preserveOpenCache && moveError == ERROR_ACCESS_DENIED)
      detail << "\nInitial MoveFileExW Error: " << moveError;
    detail << "\nWin32 Error: " << error
           << "\nMessage: " << message
           << "\nSource: " << utf8(tmp)
           << "\nDestination: " << utf8(dest);
    throw Error(detail.str());
  }
#else
  fs::rename(tmp, dest);
#endif
}
struct Temporary {
  fs::path path;
  ~Temporary() {
    std::error_code ec;
    fs::remove(path, ec);
  }
};
// A private, exclusively created staging directory on the destination
// filesystem. Never use a caller-owned fixed <destination>.tmp pathname.
class ExportTransaction {
  fs::path directory_, staged_, destination_;
  ProtectedPaths protected_;
public:
  explicit ExportTransaction(const fs::path &destination,
                             const ProtectedPaths &protectedPaths = {})
      : destination_(fs::absolute(destination)), protected_(protectedPaths) {
    requireSafeOutput(destination_, protected_);
    const auto parent = destination_.parent_path().empty()
                            ? fs::path(".") : destination_.parent_path();
    const auto nonce = std::chrono::steady_clock::now().time_since_epoch().count();
    for (int i = 0; i < 128; ++i) {
      const auto candidate = parent / (".sparamview-export-" +
          std::to_string(nonce) + "-" + std::to_string(i));
#ifdef _WIN32
      std::error_code ec;
      const bool created = fs::create_directory(candidate, ec);
      if (!created && ec && ec != std::errc::file_exists)
        throw Error("Cannot create private CSV staging directory: " + ec.message());
#else
      const bool created = ::mkdir(candidate.c_str(), 0700) == 0;
      if (!created && errno != EEXIST)
        throw Error("Cannot create private CSV staging directory");
#endif
      if (created) {
        directory_ = candidate;
        try {
          staged_ = directory_ / "data.csv";
        } catch (...) {
          std::error_code ec;
          fs::remove(directory_, ec);
          throw;
        }
        return;
      }
    }
    throw Error("Cannot allocate unique CSV staging directory");
  }
  ExportTransaction(const ExportTransaction &) = delete;
  ExportTransaction &operator=(const ExportTransaction &) = delete;
  ~ExportTransaction() {
    std::error_code ec;
    fs::remove(staged_, ec);
    fs::remove(directory_, ec);
  }
  const fs::path &path() const { return staged_; }
  void commit() {
    requireSafeOutput(destination_, protected_);
    [[maybe_unused]] const auto status = fs::symlink_status(destination_);
#ifndef _WIN32
    // Retain access permissions when replacing an existing regular CSV.
    if (fs::is_regular_file(status)) {
      constexpr auto access = fs::perms::owner_all | fs::perms::group_all |
                              fs::perms::others_all;
      fs::permissions(staged_, status.permissions() & access);
    }
#endif
    // No remove/truncate of destination and no non-atomic copy fallback.
    atomicReplace(staged_, destination_, false, true);
  }
};
static std::string encodeMeta(const Metadata &m) {
  std::ostringstream out;
  out << std::quoted(m.source) << '\n'
      << std::quoted(m.version) << '\n'
      << std::quoted(m.format) << '\n'
      << std::quoted(m.matrix) << '\n'
      << std::quoted(m.order) << '\n'
      << std::quoted(m.sha256) << '\n';
  out << m.reference.size() << '\n' << std::setprecision(17);
  for (double r : m.reference)
    out << r << ' ';
  out << '\n';
  for (auto *v :
       {&m.labels, &m.mixedOrder, &m.warnings, &m.differentialHints}) {
    out << v->size() << '\n';
    for (auto &s : *v)
      out << std::quoted(s) << '\n';
  }
  return out.str();
}
static Metadata decodeMeta(const std::string &s, const Header &h) {
  Metadata m;
  std::istringstream in(s);
  in >> std::quoted(m.source) >> std::quoted(m.version) >>
      std::quoted(m.format) >> std::quoted(m.matrix) >> std::quoted(m.order) >>
      std::quoted(m.sha256);
  size_t n = 0;
  in >> n;
  if (n != h.n)
    throw Error("Corrupt cache reference metadata");
  m.reference.resize(n);
  for (auto &r : m.reference) {
    in >> r;
    if (!(r > 0) || !std::isfinite(r))
      throw Error("Corrupt cache reference");
  }
  for (auto *v :
       {&m.labels, &m.mixedOrder, &m.warnings, &m.differentialHints}) {
    in >> n;
    if (n > h.n + 1000)
      throw Error("Corrupt cache metadata size");
    v->resize(n);
    for (auto &t : *v)
      in >> std::quoted(t);
  }
  if (!in)
    throw Error("Corrupt cache metadata");
  m.ports = h.n;
  m.points = h.f;
  m.sourceSize = h.size;
  m.modified = h.mtime;
  m.fingerprint = h.fingerprint;
  return m;
}
// Fixed-size input buffer: even a legal multi-gigabyte data line is never held
// in memory.
class Scanner {
  std::ifstream in;
  std::array<char, 65536> buf{};
  size_t pos = 0, len = 0;
  uint64_t consumed = 0, total;
  Control *control;
  Sha256 sha;

public:
  uint64_t line = 1;
  enum Kind { Word, Newline, Comment, Keyword, Option, End };
  struct Token {
    Kind kind;
    std::string text;
  };
  Scanner(const fs::path &p, Control *c)
      : in(p, std::ios::binary), total(fs::file_size(p)), control(c) {
    if (!in)
      throw Error("Cannot read " + utf8(p));
    if (peek() == 0xEF) {
      get();
      if (get() != 0xBB || get() != 0xBF)
        throw Error("Invalid UTF-8 BOM");
    }
  }
  int peek() {
    if (pos == len) {
      check(control);
      in.read(buf.data(), buf.size());
      len = static_cast<size_t>(in.gcount());
      pos = 0;
      if (!len) {
        if (in.bad())
          throw Error("Read error");
        return -1;
      }
      sha.add(buf.data(), len);
      consumed += len;
      if (control && consumed % (4 * 1024 * 1024) < 65536)
        control->update(0.9 * double(consumed) / std::max<uint64_t>(1, total),
                        "Importing Touchstone");
    }
    return static_cast<unsigned char>(buf[pos]);
  }
  int get() {
    int c = peek();
    if (c >= 0)
      ++pos;
    return c;
  }
  Token next() {
    int c;
    while ((c = peek()) == ' ' || c == '\t')
      get();
    if (c < 0)
      return {End, {}};
    if (c == '\n' || c == '\r') {
      get();
      if (c == '\r' && peek() == '\n') get();
      ++line;
      return {Newline, {}};
    }
    if (c == '!') {
      get();
      std::string s;
      while ((c = peek()) >= 0 && c != '\n' && c != '\r') {
        get();
        if (s.size() < 65536)
          s += char(c);
      }
      return {Comment, s};
    }
    if (c == '[') {
      get();
      std::string s;
      while ((c = get()) >= 0 && c != ']' && c != '\n' && c != '\r') {
        if (s.size() > 128)
          throw Error("Overlong keyword");
        s += char(c);
      }
      if (c != ']')
        throw Error("Unclosed keyword");
      return {Keyword, lower(trim(s))};
    }
    if (c == '#') {
      get();
      return {Option, {}};
    }
    std::string s;
    while ((c = peek()) >= 0 && c != ' ' && c != '\t' && c != '\r' &&
           c != '\n' && c != '!' && c != '[' && c != '#') {
      get();
      if (s.size() > 4096)
        throw Error("Overlong numeric token");
      s += char(c);
    }
    return {Word, s};
  }
  std::string restLine() {
    std::string s;
    while (peek() >= 0 && peek() != '\n' && peek() != '\r' && peek() != '!') {
      if (s.size() > 65536)
        throw Error("Header exceeds 64 KiB");
      s += char(get());
    }
    return trim(s);
  }
  std::string digest() { return sha.finish(); }
};
struct Basis {
  char kind;
  int p, q;
};
// The descriptor grammar is ASCII S<N>, D<N>,<N>, C<N>,<N>.
static std::optional<std::pair<uint64_t, std::string>>
parsePortComment(std::string_view comment) {
  size_t i = 0;
  auto skipSpace = [&] {
    while (i < comment.size() &&
           std::isspace(static_cast<unsigned char>(comment[i])))
      ++i;
  };
  skipSpace();
  if (comment.size() - i < 4 ||
      lower(std::string(comment.substr(i, 4))) != "port")
    return std::nullopt;
  i += 4;
  skipSpace();
  bool bracket = i < comment.size() && comment[i] == '[';
  if (bracket) {
    ++i;
    skipSpace();
  }
  const size_t numberStart = i;
  while (i < comment.size() && comment[i] >= '0' && comment[i] <= '9')
    ++i;
  if (i == numberStart)
    return std::nullopt;
  const auto numberText = comment.substr(numberStart, i - numberStart);
  // Manufacturer form: Port1_COMPONENT_PIN::NET
  if (!bracket && i < comment.size() && comment[i] == '_') {
    const auto componentStart = ++i;
    while (i < comment.size() && comment[i] != ':' &&
           !std::isspace(static_cast<unsigned char>(comment[i])))
      ++i;
    if (i == componentStart || i + 2 >= comment.size() ||
        comment[i] != ':' || comment[i + 1] != ':' ||
        std::isspace(static_cast<unsigned char>(comment[i + 2])))
      return std::nullopt;
    const auto number = positiveInteger(std::string(numberText));
    return std::pair{number, trim(std::string(comment.substr(componentStart, i - componentStart))) +
                                 "::" + trim(std::string(comment.substr(i + 2)))};
  }
  skipSpace();
  if (i < comment.size() && comment[i] == ']') {
    ++i;
    skipSpace();
  }
  if (i == comment.size() || (comment[i] != '=' && comment[i] != ':'))
    return std::nullopt;
  ++i;
  skipSpace();
  if (i == comment.size())
    return std::nullopt;
  const auto number = positiveInteger(std::string(numberText));
  return std::pair{number, trim(std::string(comment.substr(i)))};
}

static std::vector<Basis> parseBasis(const Metadata &m) {
  std::vector<Basis> out;
  std::vector<int> used(m.ports);
  std::map<std::pair<int, int>, int> pairs;
  for (const auto &token : m.mixedOrder) {
    if (token.size() < 2)
      throw Error("Invalid Mixed-Mode Order: " + token);
    const char k = static_cast<char>(
        std::tolower(static_cast<unsigned char>(token[0])));
    if (k != 's' && k != 'd' && k != 'c')
      throw Error("Invalid Mixed-Mode Order: " + token);
    size_t i = 1;
    auto readPort = [&]() {
      const size_t start = i;
      while (i < token.size() && token[i] >= '0' && token[i] <= '9')
        ++i;
      if (i == start)
        throw Error("Invalid Mixed-Mode Order: " + token);
      const uint64_t value = positiveInteger(token.substr(start, i - start));
      if (value > m.ports || value > uint64_t(std::numeric_limits<int>::max()))
        throw Error("Mixed-mode port out of range");
      return static_cast<int>(value - 1);
    };
    const int p = readPort();
    int q = -1;
    if (k != 's') {
      if (i == token.size() || token[i++] != ',')
        throw Error("Invalid Mixed-Mode Order: " + token);
      q = readPort();
    }
    if (i != token.size() || (k != 's' && p == q))
      throw Error("Invalid Mixed-Mode Order: " + token);
    if (k == 's') {
      used[p] += 10;
    } else {
      used[p]++;
      used[q]++;
      auto key = std::make_pair(p, q);
      int bit = k == 'd' ? 1 : 2;
      if (pairs[key] & bit)
        throw Error("Duplicate mixed-mode descriptor");
      pairs[key] |= bit;
      if (std::abs(m.reference[p] - m.reference[q]) >
          1e-10 * std::max(m.reference[p], m.reference[q]))
        throw Error("Mixed-mode P/N references must be equal");
    }
    out.push_back({k, p, q});
  }
  if (!out.empty()) {
    if (out.size() != m.ports)
      throw Error("Mixed-mode descriptor count mismatch");
    for (int n : used)
      if (n != 2 && n != 10)
        throw Error("Incomplete or overlapping mixed-mode ports");
    for (auto &[k, v] : pairs)
      if (v != 3)
        throw Error("D and C descriptors must use the same ordered port pair");
  }
  return out;
}
static Header importFile(const fs::path &source, const fs::path &temporary,
                         Metadata &m, Control *control) {
  // Stream one source into a caller-supplied temporary cache. Metadata
  // is populated in place and is usable only after a successful return.
  Scanner scan(source, control);
  Header h{};
  std::memcpy(h.magic, "SICACH8", 7);
  h.version = 8;
  h.reserved[0] = parserGrammarRevision;
  h.dataChecksum = hashBytes(nullptr, 0);
  h.size = m.sourceSize;
  h.mtime = m.modified;
  h.fingerprint = m.fingerprint;
  std::ofstream out(temporary, std::ios::binary | std::ios::trunc);
  if (!out)
    throw Error("Cannot create cache");
  out.write(reinterpret_cast<char *>(&h), sizeof(h));
  const std::string filename = lower(utf8(source.filename()));
  if (filename.size() >= 4 && filename.back() == 'p') {
    const size_t start = filename.rfind(".s");
    if (start != std::string::npos && start + 3 < filename.size()) {
      const auto digits = filename.substr(start + 2, filename.size() - start - 3);
      if (!digits.empty() &&
          std::all_of(digits.begin(), digits.end(), [](char c) {
            return c >= '0' && c <= '9';
          }))
        m.ports = positiveInteger(digits);
    }
  }
  double scale = 1e9;
  std::vector<double> optionRef{50};
  std::map<uint64_t, std::string> labels;
  std::vector<double> f;
  std::vector<Complex> tile;
  bool option = false, network = false, initialized = false, ended = false,
       information = false, noise = false;
  std::string continuation;
  bool differentialSection = false, impedancePending = false;
  std::vector<double> impedanceValues;
  size_t impedanceBlocks = 0;
  std::set<std::string> seen;
  uint64_t expected = 0, noiseExpected = 0, noiseTokens = 0, pair = 0,
           scalar = 0, frame = 0, row = 0, col = 0;
  double first = 0, lastFrequency = -1;
  unsigned noiseColumns = 0;
  bool legacyDataOnLine = false;
  double lastNoiseFrequency = -1;
  auto finishNoiseLine = [&] {
    if (noiseColumns && noiseColumns != 5)
      throw Error("Noise record requires exactly five values on one line");
    noiseColumns = 0;
  };
  auto addNoise = [&](double value) {
    if (noiseColumns >= 5)
      throw Error("Noise record requires exactly five values; decreasing network frequency is invalid");
    if (!noiseColumns) {
      double frequency = value * scale;
      if (!std::isfinite(frequency) || frequency < 0 || frequency <= lastNoiseFrequency ||
          (!noiseTokens && frequency > lastFrequency))
        throw Error("Invalid noise frequency order");
      lastNoiseFrequency = frequency;
    }
    ++noiseColumns;
    ++noiseTokens;
  };
  // Vendor port comments and legacy Port N = NAME are parsed linearly.
  // No regex engine is invoked on arbitrary-length source comments.
  auto flush = [&]() {
    if (frame == 0)
      return;
    const auto position = out.tellp();
    if (position < 0) throw Error("Invalid cache write offset");
    const auto offset = static_cast<uint64_t>(position);
    const size_t freqBytes = f.size() * sizeof(double);
    const size_t traceBytes = f.size() * sizeof(Complex);
    const size_t tileBytes = tile.size() * sizeof(Complex);
    auto writeData = [&](const void *p, size_t bytes) {
      out.write(static_cast<const char *>(p), static_cast<std::streamsize>(bytes));
      h.dataChecksum = hashBytes(p, bytes, h.dataChecksum);
    };
    writeData(f.data(), freqBytes);
    writeData(tile.data(), tileBytes);
    auto checksum = sliceChecksum(offset, f.data(), freqBytes);
    writeData(&checksum, sizeof(checksum));
    for (uint64_t i = 0; i < h.n*h.n; ++i) {
      if ((i & 4095) == 0) check(control);
      checksum = sliceChecksum(offset + freqBytes + i*traceBytes,
                               tile.data() + i*f.size(), traceBytes);
      writeData(&checksum, sizeof(checksum));
    }
    if (!out)
      throw Error("Cache write failed (disk full?)");
    frame = 0;
    std::fill(f.begin(), f.end(), 0);
    std::fill(tile.begin(), tile.end(), Complex{});
  };
  auto init = [&]() {
    if (initialized)
      return;
    // Defer allocation until the header determines the matrix dimensions.
    // Check the full frame budget even for triangular input.
    if (!option)
      throw Error("Missing # option line");
    if (!m.ports)
      throw Error("Port count absent: use .sNp or [Number of Ports]");
    if (m.ports > uint64_t(std::numeric_limits<int>::max()) ||
        m.ports > std::sqrt(double(std::numeric_limits<size_t>::max() /
                                   sizeof(Complex))))
      throw Error("Port matrix exceeds address space");
    const uint64_t matrixPairs = m.matrix == "Full" ? m.ports*m.ports : m.ports*(m.ports+1)/2;
    if (m.ports*m.ports > (512ULL*1024*1024)/sizeof(Complex) || matrixPairs > m.sourceSize/3)
      throw Error("Port matrix exceeds the 512 MiB frame budget or cannot fit in this source file");
    if (m.version[0] == '2') {
      if (!network || !expected || !seen.count("number of ports") ||
          !seen.count("number of frequencies"))
        throw Error("Missing required Touchstone 2.x keyword");
      if (m.ports == 2 && !seen.count("two-port data order"))
        throw Error("2.x two-port file requires [Two-Port Data Order]");
      if (optionRef.size() != 1)
        throw Error("2.x per-port reference must use [Reference]");
    }
    if (m.reference.empty())
      m.reference = optionRef;
    if (m.reference.size() == 1 && !seen.count("reference"))
      m.reference.resize(m.ports, m.reference.front());
    if (m.reference.size() != m.ports)
      throw Error("Reference impedance count does not match ports");
    for (double r : m.reference)
      if (!(r > 0))
        throw Error("Reference impedance must be positive");
    if (m.version[0] != '2' && optionRef.size() > 1)
      m.version = "1.1";
    if (seen.count("mixed-mode order") && m.mixedOrder.size() != m.ports)
      throw Error("Mixed-mode descriptor count mismatch");
    parseBasis(m);
    // Touchstone 2.1: triangular data declares a symmetric matrix in the
    // supplied (single-ended or mixed-mode) basis; mirror without conjugation.
    h.n = m.ports;
    h.tile = std::max<uint64_t>(
        1, std::min<uint64_t>(64, (8 * 1024 * 1024) / (8 + 16 * h.n * h.n)));
    h.block = h.tile * (8 + 16 * h.n * h.n) + 8 * (1 + h.n * h.n);
    f.resize(h.tile);
    tile.resize(h.tile * h.n * h.n);
    initialized = true;
  };
  try {
    while (true) {
      auto t = scan.next();
      if (t.kind == Scanner::End) {
        finishNoiseLine();
        break;
      }
      if (t.kind == Scanner::Newline) {
        finishNoiseLine();
        // Legacy 1/2-port records are single-line, and a pair cannot span
        // lines. Preserve existing unambiguous wide-row vendor compatibility
        // for larger legacy matrices pending complete format qualification.
        if (legacyDataOnLine && scalar && (m.ports <= 2 || scalar == 1 || scalar % 2 == 0))
          throw Error("Incomplete legacy network data line");
        legacyDataOnLine = false;
        continue;
      }
      if (t.kind == Scanner::Comment) {
        const auto comment = trim(t.text);
        if (const auto port = parsePortComment(comment))
          labels[port->first - 1] = port->second;
        const auto folded = lower(comment);
        if (folded == ".diffchannels") {
          differentialSection = true;
          continue;
        }
        if (folded == ".enddiffchannels") {
          differentialSection = false;
          continue;
        }
        if (differentialSection && !comment.empty()) {
          if (m.ports && m.differentialHints.size() >= m.ports)
            throw Error("Too many differential channel hints");
          m.differentialHints.push_back(comment);
        }
        const bool impedanceStart = folded.starts_with("port impedance");
        if (impedanceStart || impedancePending) {
          if (!initialized)
            throw Error("Port Impedance comment before network record");
          if (impedanceStart) {
            if (impedancePending)
              throw Error("Incomplete Port Impedance comment");
            impedanceValues.clear();
          }
          for (const auto &value :
               words(impedanceStart ? comment.substr(14) : comment))
            impedanceValues.push_back(number(value));
          if (impedanceValues.size() > 2 * m.ports)
            throw Error("Too many Port Impedance values");
          impedancePending = impedanceValues.size() != 2 * m.ports;
          if (!impedancePending) {
            for (size_t i = 0; i < m.ports; ++i) {
              const double tolerance = 1e-10 * std::max(1.0, m.reference[i]);
              if (std::abs(impedanceValues[2 * i] - m.reference[i]) >
                      tolerance ||
                  std::abs(impedanceValues[2 * i + 1]) > tolerance)
                throw Error("Port Impedance differs from fixed real Reference; "
                            "renormalize the export before analysis");
            }
            ++impedanceBlocks;
          }
        }
        continue;
      }
      if (impedancePending)
        throw Error("Incomplete Port Impedance comment");
      if (information) {
        if (t.kind == Scanner::Keyword && t.text == "end information")
          information = false;
        continue;
      }
      // Comments and line breaks have already been consumed. Any remaining
      // token after the end marker would introduce unexpected data.
      if (ended)
        throw Error("Unexpected data after [End]");
      if (t.kind == Scanner::Option) {
        auto s = words(scan.restLine());
        if (option) {
          m.warnings.push_back("Additional # option line ignored; the first option line remains authoritative.");
          continue;
        }
        if (initialized)
          throw Error("Option line after network data");
        option = true;
        optionRef.clear();
        bool seenReference = false, seenUnit = false, seenFormat = false, seenParameter = false;
        auto optionToken = [](const std::string &w) {
          return w == "hz" || w == "khz" || w == "mhz" || w == "ghz" ||
                 w == "s" || w == "ri" || w == "ma" || w == "db" ||
                 w == "r";
        };
        for (size_t i = 0; i < s.size();) {
          auto w = lower(s[i]);
          if (w == "hz" || w == "khz" || w == "mhz" || w == "ghz") {
            if (seenUnit) throw Error("Duplicate frequency unit option");
            seenUnit = true;
          }
          if (w == "ri" || w == "ma" || w == "db") {
            if (seenFormat) throw Error("Duplicate data format option");
            seenFormat = true;
          }
          if (w == "s") {
            if (seenParameter) throw Error("Duplicate network parameter option");
            seenParameter = true;
          }
          if (w == "hz")
            scale = 1;
          else if (w == "khz")
            scale = 1e3;
          else if (w == "mhz")
            scale = 1e6;
          else if (w == "ghz")
            scale = 1e9;
          else if (w == "s") {
            // "S" is a recognized no-op token; network parameter is the default.
          } else if (w == "ri")
            m.format = "RI";
          else if (w == "ma")
            m.format = "MA";
          else if (w == "db")
            m.format = "DB";
          else if (w == "r") {
            if (seenReference)
              throw Error("Duplicate R option");
            seenReference = true;
            ++i;
            const size_t firstReference = optionRef.size();
            while (i < s.size() && !optionToken(lower(s[i]))) {
              optionRef.push_back(number(s[i]));
              ++i;
            }
            if (optionRef.size() == firstReference)
              throw Error("Missing R value");
            if (optionRef.size() > 1 && i != s.size())
              throw Error("Multi-valued R must be last on the option line");
            continue;
          } else
            throw Error("Unsupported option (S-parameters only): " + s[i]);
          ++i;
        }
        if (optionRef.empty())
          optionRef = {50};
        continue;
      }
      if (t.kind == Scanner::Keyword) {
        auto key = t.text;
        auto value = scan.restLine();
        continuation.clear();
        if (scalar != 0)
          throw Error("Incomplete frequency record: expected " +
                      std::to_string(m.matrix == "Full"
                                         ? m.ports * m.ports
                                         : m.ports * (m.ports + 1) / 2) +
                      " pairs; got " + std::to_string(pair));
        if (!seen.insert(key).second && key != "begin information" &&
            key != "end information")
          throw Error("Duplicate keyword: " + key);
        if (key != "version" && m.version[0] != '2')
          throw Error("Bracketed keywords require [Version] 2.0/2.1");
        if (key == "end") {
          if (!value.empty()) throw Error("Unexpected [End] argument");
          ended = true;
          continue;
        }
        if (key == "noise data") {
          if (m.ports != 2 || !noiseExpected)
            throw Error("Invalid noise section");
          noise = true;
          continue;
        }
        if (key == "begin information") {
          information = true;
          continue;
        }
        if (initialized)
          throw Error("Header keyword after network data: " + key);
        if (key == "version") {
          // IBIS v2.1: [Version] is required for 2.x and prohibited for 1.x.
          if (option || seen.size() != 1)
            throw Error("[Version] must be the first non-comment line");
          if (value != "2.0" && value != "2.1")
            throw Error("Invalid [Version]: use 2.0 or 2.1; Touchstone 1.x is implicit");
          m.version = value;
        } else if (m.version[0] != '2') {
          throw Error("Bracketed keywords require [Version] 2.0/2.1");
        } else if (!option) {
          throw Error("Missing # option line after [Version]");
        } else if (!seen.count("number of ports") && key != "number of ports") {
          throw Error("[Number of Ports] must follow the # option line");
        } else if (key == "number of ports") {
          auto n = positiveInteger(value);
          if (m.ports && m.ports != n)
            throw Error("Extension and [Number of Ports] disagree");
          m.ports = n;
        } else if (key == "number of frequencies")
          expected = positiveInteger(value);
        else if (key == "number of noise frequencies") {
          if (value == "0")
            noiseExpected = 0;
          else
            noiseExpected = positiveInteger(value);
        } else if (key == "two-port data order") {
          if (value != "12_21" && value != "21_12")
            throw Error("Invalid two-port order");
          m.order = value;
        } else if (key == "matrix format") {
          auto v = lower(value);
          if (v == "full")
            m.matrix = "Full";
          else if (v == "lower")
            m.matrix = "Lower";
          else if (v == "upper")
            m.matrix = "Upper";
          else
            throw Error("Invalid matrix format");
        } else if (key == "reference") {
          continuation = "reference";
          for (auto &w : words(value))
            m.reference.push_back(number(w));
        } else if (key == "mixed-mode order") {
          continuation = "mixed";
          m.mixedOrder = words(value);
        } else if (key == "network data") {
          network = true;
          init();
        } else
          throw Error("Unsupported keyword: [" + key + "]");
        continue;
      }
      if (continuation == "reference") {
        m.reference.push_back(number(t.text));
        continue;
      }
      if (continuation == "mixed") {
        m.mixedOrder.push_back(t.text);
        continue;
      }
      double v = number(t.text);
      if (noise) {
        addNoise(v);
        continue;
      }
      init();
      if (m.version[0] == '1') {
        if (scalar == 0 && legacyDataOnLine)
          throw Error("Legacy frequency must start a new data line");
        legacyDataOnLine = true;
      }
      // A non-increasing frequency can introduce legacy two-port noise.
      // Validate that record separately and keep it out of the network matrix.
      if (scalar == 0) {
        double frequency = v * scale;
        if (!std::isfinite(frequency) || frequency < 0)
          throw Error("Invalid frequency");
        if (frequency <= lastFrequency) {
          if (m.version[0] == '1' && m.ports == 2 &&
              frequency <= lastFrequency) {
            noise = true;
            addNoise(v);
            m.warnings.push_back("Legacy 2-port noise data ignored");
            continue;
          }
          throw Error("Frequencies must be strictly increasing");
        }
        if (expected && m.points >= expected)
          throw Error("More frequencies than declared");
        lastFrequency = frequency;
        f[frame] = frequency;
        scalar = 1;
        pair = 0;
        row = 0;
        col = 0;
        continue;
      }
      if (scalar % 2 == 1) {
        first = v;
        ++scalar;
        continue;
      }
      Complex z;
      if (m.format == "RI")
        z = {first, v};
      else {
        if (m.format == "MA" && first < 0)
          throw Error("Negative MA magnitude");
        double mag = m.format == "DB" ? std::pow(10., first / 20.) : first;
        z = std::polar(mag, v * pi / 180.);
      }
      if (!std::isfinite(z.real()) || !std::isfinite(z.imag()))
        throw Error("Non-finite complex value");
      uint64_t r = row, c = col;
      if (m.ports == 2 && m.matrix == "Full" && m.order == "21_12")
        std::swap(r, c);
      tile[(r * m.ports + c) * h.tile + frame] = z;
      if (m.matrix != "Full")
        tile[(c * m.ports + r) * h.tile + frame] = z;
      ++pair;
      ++scalar;
      if (m.matrix == "Full") {
        if (++col == m.ports) {
          col = 0;
          ++row;
        }
      } else if (m.matrix == "Lower") {
        if (++col > row) {
          col = 0;
          ++row;
        }
      } else if (++col == m.ports) {
        ++row;
        col = row;
      }
      auto pairs =
          m.matrix == "Full" ? m.ports * m.ports : m.ports * (m.ports + 1) / 2;
      if (pair == pairs) {
        scalar = 0;
        ++m.points;
        ++frame;
        if (frame == h.tile)
          flush();
      }
    }
    if (impedancePending)
      throw Error("Incomplete Port Impedance comment");
    if (differentialSection)
      throw Error("Unclosed differential channel hints");
    if (impedanceBlocks)
      m.warnings.push_back(
          "Port Impedance comments checked against fixed real Reference at " +
          std::to_string(impedanceBlocks) + " records");
    if (information)
      throw Error("Unclosed information section");
    if (scalar != 0)
      throw Error("Truncated frequency record: expected " +
                  std::to_string(m.matrix == "Full"
                                     ? m.ports * m.ports
                                     : m.ports * (m.ports + 1) / 2) +
                  " pairs; got " + std::to_string(pair));
    if (!m.points)
      throw Error("No S-parameter records");
    if (expected && expected != m.points)
      throw Error("[Number of Frequencies] mismatch");
    if (m.version[0] == '2' && !ended)
      throw Error("Missing [End]");
    if (noiseTokens % 5 ||
        ((m.version[0] == '2') && noiseTokens / 5 != noiseExpected))
      throw Error("Noise data count mismatch");
    if (m.ports != 2 && seen.count("two-port data order"))
      throw Error("Two-port order in non-two-port file");
    flush();
    h.f = m.points;
    if (m.differentialHints.size() > m.ports)
      throw Error("Too many differential channel hints");
    m.labels.resize(m.ports);
    for (auto &[p, s] : labels)
      if (p < m.ports)
        m.labels[static_cast<size_t>(p)] = s;
    // Check the source again before binding its identity to the cached samples.
    // A concurrent edit invalidates the import even if the syntax was valid.
    m.sha256 = scan.digest();
    if (fs::file_size(source) != m.sourceSize ||
        fs::last_write_time(source).time_since_epoch().count() != m.modified ||
        fingerprint(source) != m.fingerprint)
      throw Error("Source changed during import; retry");
    auto meta = encodeMeta(m);
    h.metaOffset = static_cast<uint64_t>(out.tellp());
    h.metaBytes = meta.size();
    h.metaChecksum = hashBytes(meta.data(), meta.size());
    out.write(meta.data(), static_cast<std::streamsize>(meta.size()));
    h.headerChecksum = cacheHeaderChecksum(h);
    // Write the final offsets and checksums back into the reserved header.
    // The caller must discard the temporary file on write or close failure.
    out.seekp(0);
    out.write(reinterpret_cast<char *>(&h), sizeof(h));
    out.flush();
    if (!out)
      throw Error("Cache commit failed");
    out.close();
    if (!out) throw Error("Cache close failed");
    return h;
  } catch (const Cancelled &) {
    throw;
  } catch (const std::exception &e) {
    throw Error(utf8(source.filename()) + " / line " +
                std::to_string(scan.line) + " / frequency " +
                std::to_string(lastFrequency) + " Hz: " + e.what());
  }
}

#include "core_internal.hpp"
#include "export_transaction.hpp"

namespace si {
void atomicReplace(const fs::path &tmp, const fs::path &dest,
                          [[maybe_unused]] bool preserveOpenCache,
                          [[maybe_unused]] bool retryExportSharing) {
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
void exportRawCsv(const fs::path &p, const Trace &t, Metric m,
                  const Settings &settings, Control *c,
                  const ProtectedPaths &protectedPaths) {
  validateTraceInput(t.x, t.s);
  ExportTransaction transaction(p, protectedPaths);
  std::ofstream out(transaction.path(), std::ios::binary);
  if (!out)
    throw Error("Cannot create raw CSV");
  out << std::setprecision(17) << "\xef\xbb\xbf";
  if (m == Metric::TDR) {
    auto td = transformTdr(crop(t, t.x.front(), settings.stopHz), settings, c);
    if (td.time.empty())
      throw Error(td.note);
    out << "Time_s,Impedance_ohm,Reflection_rho,Termination\r\n";
    for (size_t i = 0; i < td.time.size(); ++i) {
      check(c);
      out << td.time[i] << ',' << td.impedance[i] << ',' << td.reflection[i] << ',' << name(t.termination,t.parameter.starts_with("Sdd")) << "\r\n";
    }
  } else {
    auto a = crop(t, settings.startHz, settings.stopHz);
    out << "Frequency_Hz,Real,Imaginary,LogMagnitude_dB,Phase_deg\r\n";
    for (size_t i = 0; i < a.x.size(); ++i) {
      if (i % 8192 == 0)
        check(c);
      out << a.x[i] << ',' << a.s[i].real() << ',' << a.s[i].imag() << ','
          << logMagnitude(a.s[i]) << ',' << std::arg(a.s[i]) * 180 / pi
          << "\r\n";
    }
  }
  out.close();
  if (!out)
    throw Error("CSV write failed");
  check(c);
  transaction.commit();
}

void writeTraceCsv(const fs::path &p, const std::vector<double> &f,
                   const std::vector<Complex> &s, const ProtectedPaths &protectedPaths) {
  validateTraceInput(f, s);
  ExportTransaction transaction(p, protectedPaths);
  std::ofstream out(transaction.path());
  if (!out) throw Error("Cannot create trace CSV");
  out << std::setprecision(17) << "Frequency_Hz,Real,Imaginary\n";
  for (size_t k = 0; k < f.size(); ++k)
    out << f[k] << ',' << s[k].real() << ',' << s[k].imag() << '\n';
  out.close();
  if (!out) throw Error("CSV write failed");
  transaction.commit();
}

void detail::writeAtomicOutput(const fs::path &destination, const ProtectedPaths &sources,
                               std::ios::openmode mode,
                               const std::function<void(std::ostream &)> &write) {
  ExportTransaction transaction(destination, sources);
  std::ofstream stream;
  stream.exceptions(std::ios::failbit | std::ios::badbit);
  stream.open(transaction.path(), mode | std::ios::out);
  write(stream);
  stream.close();
  transaction.commit();
}
} // namespace si

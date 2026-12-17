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

#include "probe_io.hpp"
#include "si/core.hpp"
#include <iostream>
#include <string>
using namespace si;

int main(int argc, char **argv) {
  if (argc != 3) return 2;
  try {
    const std::string mode = argv[1];
    const auto path = pathFromUtf8(argv[2]);
    if (mode == "raw" || mode == "raw-cancel") {
      Trace t;
      t.x = {1e6, 2e6, 3e6};
      t.s = {{.25, 0}, {.5, 0}, {.75, 0}};
      t.parameter = "Sdd21";
      Control control;
      control.cancelled = mode == "raw-cancel";
      exportRawCsv(path, t, Metric::IL, Settings{}, &control);
    } else if (mode == "mapping" || mode == "mapping-large") {
      Channel c;
      c.name = mode == "mapping" ? "Previous" : std::string(4096, 'N');
      c.id = "id"; c.group = "Default"; c.alias = "Alias";
      c.nearP = 0; c.nearN = 1; c.farP = 2; c.farN = 3;
      writeMappingCsv(path, {c});
      if (readMappingCsv(probe::regularInput(path)).at(0).name != c.name) return 3;
    } else return 2;
    return 0;
  } catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 10;
  }
}

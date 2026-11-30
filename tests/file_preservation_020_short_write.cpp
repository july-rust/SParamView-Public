#include "si/core.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
using namespace si;
int main() {
  const auto root=fs::temp_directory_path()/("sparamview-020-fault-"+std::to_string(
      std::chrono::steady_clock::now().time_since_epoch().count()));
  if(!fs::create_directory(root))return 2;
  struct Cleanup{fs::path p;~Cleanup(){std::error_code ec;fs::remove_all(p,ec);}} cleanup{root};
  try {
    const auto file=root/"old.csv";
    {std::ofstream out(file,std::ios::binary);out<<"previous user mapping\r\n";}
    const auto before=sha256File(file);
    Channel c;c.name="new";c.id="new";c.nearP=0;c.farP=1;
    bool failed=false;
    try {writeMappingCsv(file,{c});}
    catch(const std::exception &e){failed=std::string(e.what())=="CSV write failed";}
    const auto after=sha256File(file);
    if(!failed || before!=after)throw Error("simulated 28-byte stream short write damaged prior CSV");
    for(const auto &entry:fs::directory_iterator(root))
      if(entry.path()!=file)throw Error("staging leak");
    std::cout<<"020 test-only 28-byte stream short write before/after "<<before<<" "<<after<<"\nPASS\n";
    return 0;
  }catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}
}

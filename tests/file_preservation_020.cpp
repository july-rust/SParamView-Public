#include "si/core.hpp"
#include <fstream>
#include <iostream>
#include <chrono>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <csignal>
#include <sys/resource.h>
#include <sys/stat.h>
#endif
using namespace si;
static void check(bool condition, const char *why) { if (!condition) throw Error(why); }
static void put(const fs::path &p, const std::string &s) {
  std::ofstream f(p,std::ios::binary); f<<s; f.close(); check(bool(f),"fixture write");
}
template <typename F> static void denied(F f) {
  bool failed=false; try { f(); } catch (const std::exception &) { failed=true; }
  check(failed,"unsafe output accepted");
}
int main() {
  const auto root=fs::temp_directory_path()/("sparamview-020-"+std::to_string(
      std::chrono::steady_clock::now().time_since_epoch().count()));
  if(!fs::create_directory(root)) return 2;
  struct Cleanup { fs::path p; ~Cleanup(){std::error_code e;fs::remove_all(p,e);} } cleanup{root};
  try {
    const auto a=root/"source.s2p", b=root/"other.s2p", dst=root/"out.csv";
    put(a,"# Hz S RI R 50\n1 .1 0 .8 0 .8 0 .1 0\n");
    put(b,"# Hz S RI R 50\n1 .2 0 .7 0 .7 0 .2 0\n");
    const auto ha=sha256File(a), hb=sha256File(b);
    const ProtectedPaths sources{a,b};
    Trace t; t.x={1,2};t.s={{.2,0},{.4,0}};
    Channel c;c.name="test";c.id="test";c.nearP=0;c.farP=1;
    auto exercise=[&](const fs::path &p) {
      denied([&]{writeTraceCsv(p,t.x,t.s,sources);});
      denied([&]{exportRawCsv(p,t,Metric::IL,Settings{},nullptr,sources);});
      denied([&]{writeMappingCsv(p,{c},sources);});
    };
    exercise(a); exercise(b);
    fs::create_directory(root/"sub");
    exercise(root/"sub"/".."/a.filename());
    const auto hard=root/"hard.csv";
    fs::create_hard_link(a,hard);
    exercise(hard);check(fs::equivalent(hard,a),"hardlink removed");
    std::error_code ec;const auto sym=root/"sym.csv";
    fs::create_symlink(b,sym,ec);
    if(!ec){exercise(sym);check(fs::is_symlink(sym),"symlink removed");}
    else std::cout<<"SKIP symlink fixture: "<<ec.message()<<'\n';
    const auto missing=root/"missing.s2p";
    denied([&]{requireSafeOutput(missing,{missing});});
    const auto dangling=root/"dangling.csv";
    ec.clear();fs::create_symlink(missing,dangling,ec);
    if(!ec){denied([&]{requireSafeOutput(dangling,sources);});check(fs::is_symlink(dangling),"dangling alias removed");}
    requireSafeOutput(dst,sources);
    writeTraceCsv(dst,t.x,t.s,sources);check(fs::file_size(dst)>0,"trace normal");
    exportRawCsv(dst,t,Metric::IL,Settings{},nullptr,sources);check(fs::file_size(dst)>0,"raw normal");
    writeMappingCsv(dst,{c},sources);check(readMappingCsv(dst).at(0).id==c.id,"mapping normal");
    const auto old=sha256File(dst);Control cancelled;cancelled.cancelled=true;
    denied([&]{exportRawCsv(dst,t,Metric::IL,Settings{},&cancelled,sources);});
    check(sha256File(dst)==old,"cancel changed previous output");
#ifndef _WIN32
    // True OS short-write failure in a disposable process (Linux/macOS).
    rlimit saved{}; check(getrlimit(RLIMIT_FSIZE,&saved)==0,"getrlimit");
    const auto handler=std::signal(SIGXFSZ,SIG_IGN);
    auto limited=saved; limited.rlim_cur=28;
    check(setrlimit(RLIMIT_FSIZE,&limited)==0,"setrlimit");
    bool mappingFailed=false, traceFailed=false;
    try { writeMappingCsv(dst,{c},sources); } catch(const std::exception &) { mappingFailed=true; }
    try { writeTraceCsv(dst,t.x,t.s,sources); } catch(const std::exception &) { traceFailed=true; }
    check(setrlimit(RLIMIT_FSIZE,&saved)==0,"restore rlimit");
    std::signal(SIGXFSZ,handler);
    check(mappingFailed && traceFailed && sha256File(dst)==old,"OS short write changed prior file");
    std::cout<<"020 OS short-write Mapping/Trace before/after "<<old<<std::endl;
#endif
#ifdef _WIN32
    // Real MoveFileExW replacement failure: existing file disallows deletion.
    HANDLE locked=CreateFileW(dst.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,
                               nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    check(locked!=INVALID_HANDLE_VALUE,"open destination without FILE_SHARE_DELETE");
    bool failed=false;
    try {writeMappingCsv(dst,{c},sources);} catch(const std::exception &e) {
      failed=std::string(e.what()).find("MoveFileExW")!=std::string::npos;
    }
    CloseHandle(locked);
    check(failed && sha256File(dst)==old,"Windows replacement failure changed old file");
    std::cout<<"020 Windows MoveFileExW sharing failure before/after "<<old<<std::endl;
#elif defined(__APPLE__)
    // Native filesystem blocks rename of a user-immutable existing file.
    struct stat info{}; check(::stat(dst.c_str(),&info)==0,"stat mapping");
    check(::chflags(dst.c_str(),info.st_flags|UF_IMMUTABLE)==0,"set immutable test flag");
    bool failed=false;
    try {writeMappingCsv(dst,{c},sources);} catch(const std::exception &) {failed=true;}
    check(::chflags(dst.c_str(),info.st_flags)==0,"clear immutable test flag");
    check(failed && sha256File(dst)==old,"macOS replacement failure changed old file");
    std::cout<<"020 macOS immutable destination rename failure before/after "<<old<<std::endl;
#endif
    check(sha256File(a)==ha && sha256File(b)==hb,"source hash changed");
    for(const auto &entry:fs::directory_iterator(root))
      check(!utf8(entry.path().filename()).starts_with(".sparamview-export-"),"staging leak");
    std::cout<<"020 source A before/after "<<ha<<"\n020 source B before/after "<<hb
             <<"\n020 old CSV cancellation before/after "<<old<<"\nPASS 020 core protection\n";
    return 0;
  } catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}
}

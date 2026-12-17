#include "../../src/atomic_output.hpp"
#include <chrono>
#include "../probe_io.hpp"
#include "si/core.hpp"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <csignal>
#ifdef __unix__
#include <sys/resource.h>
#endif
int main(int argc, char** argv){
    using namespace si;
    if(argc<3)return 1;
    const std::string mode=argv[1];
    const fs::path root=argv[2];
    try{
        if(mode=="cache"){
            auto cache=Cache::open(root/"network.s1p",root/"cache",nullptr,argc>3&&std::string(argv[3])=="verify");
            auto trace=cache->trace({{0,1}},{{0,1}});
            auto x=cache->frequencies();
            size_t index=argc>4?std::stoul(argv[4]):0;
            std::cout<<cache->reused()<<"\t"<<cache->meta().sha256<<"\t"<<std::setprecision(17)<<trace.at(index).real()<<"\t"<<x.at(index)<<"\t"<<cache->path().filename().string()<<"\n";
        }else if(mode=="pin"){
            // Exercise replacement on a private copy, never on the caller's fixture.
            const auto input = probe::regularInput(root/"network.s1p");
            const auto scratch = root/("pin-" + std::to_string(
                std::chrono::steady_clock::now().time_since_epoch().count()));
            if (!fs::create_directory(scratch)) throw Error("Cannot create pin workspace");
            struct Cleanup {
                fs::path dir;
                ~Cleanup() { std::error_code ec; fs::remove_all(dir, ec); }
            } cleanup{scratch};
            const auto copy = scratch/"network.s1p";
            if (!fs::copy_file(input, copy)) throw Error("Cannot copy pin fixture");
            auto old=Cache::open(copy,scratch/"cache",nullptr,true);
            si::detail::writeAtomicOutput(copy, {input, old->path()}, std::ios::out,
                [](std::ostream &out) { out<<"# Hz S RI R 50\n1 0.75 0\n2 0.75 0\n"; });
            auto fresh=Cache::open(copy,scratch/"cache",nullptr,true);
            std::cout<<old->trace({{0,1}},{{0,1}})[0].real()<<" "<<fresh->trace({{0,1}},{{0,1}})[0].real()<<"\n";
        }else if(mode=="raw"){
            Trace trace; trace.x={1,2}; trace.s={{0.25,-0.5},{0.125,0.125}};
            exportRawCsv(root/"trace.csv",trace,Metric::IL,{});
        }else if(mode=="mapping" || mode=="mapping-short"){
            Channel c; c.id="A";c.name="=LAB";c.group="G";c.nearP=0;c.farP=1;
#ifdef __unix__
            if(mode=="mapping-short"){std::signal(SIGXFSZ,SIG_IGN);rlimit lim{28,28};if(setrlimit(RLIMIT_FSIZE,&lim))return 3;}
#endif
            writeMappingCsv(root/"mapping.csv",{c});
        }else return 2;
    }catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 10;}
}

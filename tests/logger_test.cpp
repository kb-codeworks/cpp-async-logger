#include "async_logger.hpp"
#include <sstream>
#include <set>
#include <vector>
#include <atomic>
int main(){
    std::ostringstream out;
    AsyncLogger log(out,2);
    std::atomic<bool> accepted{true};
    std::vector<std::thread> producers;
    for(int p=0;p<4;++p) producers.emplace_back([&,p]{
        for(int n=0;n<80;++n)
            if(!log.log(std::to_string(p)+":"+std::to_string(n))) accepted=false;
    });
    for(auto& p:producers) p.join();
    if(!log.close() || !accepted || log.log("late")) return 1;
    std::istringstream in(out.str());
    std::set<std::string> lines; std::string line; int total=0;
    while(std::getline(in,line)){ lines.insert(line); ++total; }
    if(total!=320 || lines.size()!=320) return 2;
    for(int p=0;p<4;++p) for(int n=0;n<80;++n)
        if(!lines.count(std::to_string(p)+":"+std::to_string(n))) return 3;
    std::ostringstream bad; bad.setstate(std::ios::badbit);
    AsyncLogger failed(bad); failed.log("test");
    if(failed.close()) return 4;
}

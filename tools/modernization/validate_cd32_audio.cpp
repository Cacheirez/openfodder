// GPL-3.0-or-later. Decode private CD32 music/FX without exporting audio/data.
#include "stdafx.hpp"
#include "Amiga/dernc.hpp"
#include <fstream>
static tSharedBuffer load(const std::string& path){
    std::ifstream in(path,std::ios::binary|std::ios::ate);
    if(!in || in.tellg()<=0 || in.tellg()>1024*1024)throw std::runtime_error("audio fixture size");
    auto bytes=std::make_shared<std::vector<uint8>>(size_t(in.tellg()));in.seekg(0);
    if(!in.read(reinterpret_cast<char*>(bytes->data()),bytes->size()))throw std::runtime_error("audio fixture read");
    if(bytes->size()>=18 && readBEDWord(bytes->data())==0x524e4301u){
        const auto size=readBEDWord(bytes->data()+4),packed=readBEDWord(bytes->data()+8);
        if(!size || size>1024*1024 || packed>bytes->size()-18)throw std::runtime_error("audio RNC bounds");
        auto decoded=std::make_shared<std::vector<uint8>>(size);
        if(rnc_unpack_bounded(bytes->data(),bytes->size(),decoded->data(),decoded->size())!=long(size))
            throw std::runtime_error("audio RNC decode");
        bytes=decoded;
    }
    if(bytes->size()<8 || readBEDWord(bytes->data())!=0x524a5031u)throw std::runtime_error("native audio signature");
    return bytes;
}
int main(int argc,char** argv){try{
    if(argc!=2)throw std::runtime_error("usage: validator private-CD32-data-directory");
    const std::string root=std::string(argv[1])+"/";
    for(const auto& item:std::vector<std::pair<std::string,int>>{{"jon",0},{"junbase",2},{"junbase",-15},{"jon",6},{"jon",12},{"warx4",1}}){
        const auto instruments=item.first=="warx4"?std::string("warx1"):item.first;
        std::unique_ptr<Audio::Rjp1> stream(Audio::makeRjp1Stream(load(root+item.first+".sng"),load(root+instruments+".ins"),item.second));
        if(!stream)throw std::runtime_error("native decoder rejected fixture");
        stream->mVolume=0x40;size_t nonzero=0;int peak=0;
        for(unsigned block=0;block<32;++block){
            int16 samples[4096]{};if(stream->readBuffer(samples,4096)!=4096)throw std::runtime_error("native PCM sample count");
            for(auto sample:samples){nonzero+=sample!=0;peak=std::max(peak,std::abs(int(sample)));}
        }
        if(!nonzero || !peak)throw std::runtime_error("silent native PCM");
        std::cout<<"PASS CD32 PCM "<<item.first<<" selector="<<item.second<<" samples=131072 nonzero="<<nonzero<<" peak="<<peak<<'\n';
    }
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL CD32 audio: "<<e.what()<<'\n';return 1;}}

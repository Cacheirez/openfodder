"""Extract the real IFF/resource decode bodies into a private read-only audit tool.

No engine modification. Original bytes and output must remain outside GitHub.
"""
import argparse
from pathlib import Path
from check_final_timer_equivalence import function

ROOT=Path(__file__).resolve().parents[2]


def build():
    iff=function((ROOT/'Source/Amiga/Graphics_Amiga.cpp').read_text(),
                 'sImage cGraphics_Amiga::DecodeIFF(const std::string& pFilename)')
    rnc=function((ROOT/'Source/Resources.cpp').read_text(),
                 'tSharedBuffer cResources::fileDeRNC(tSharedBuffer pBuffer)')
    crc=function((ROOT/'Source/Amiga/dernc.cpp').read_text(),
                 'long rnc_crc (void *data, long len)')
    header=r'''
#include "Amiga/dernc.hpp"
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <memory>
#include <vector>
#include <string>
#include <iterator>
#include <stdexcept>
using uint8=uint8_t;using int8=int8_t;using uint16=uint16_t;
using int16=int16_t;using uint32=uint32_t;
using tSharedBuffer=std::shared_ptr<std::vector<uint8>>;
static uint16 readBEWord(const void* ptr){auto p=static_cast<const uint8*>(ptr);return uint16(p[0])*256+p[1];}
static uint32 readBEDWord(const void* ptr){auto p=static_cast<const uint8*>(ptr);return (uint32(p[0])<<24)|(uint32(p[1])<<16)|(uint32(p[2])<<8)|p[3];}
struct cResources {
 tSharedBuffer fileDeRNC(tSharedBuffer pBuffer);
 tSharedBuffer fileGet(const std::string& path){
  std::ifstream in(path,std::ios::binary|std::ios::ate);
  if(!in || in.tellg()<0 || in.tellg()>64*1024*1024)throw std::runtime_error("audit input bounds");
  auto b=std::make_shared<std::vector<uint8>>(size_t(in.tellg()));in.seekg(0);
  if(!in.read(reinterpret_cast<char*>(b->data()),b->size()))throw std::runtime_error("audit input read");
  return fileDeRNC(b);
 }
};
static cResources resource;static cResources* g_Resource=&resource;
struct sImage {
 struct {uint16 mWidth=0,mHeight=0;} mDimension;
 struct {int mRed=0,mGreen=0,mBlue=0;} mPalette[256];
 uint8 mPlanes=0;
 tSharedBuffer mData=std::make_shared<std::vector<uint8>>();
};
struct cGraphics_Amiga{sImage DecodeIFF(const std::string& pFilename);};
'''
    main=r'''
int main(int argc,char** argv){try{
 if(argc!=4 || std::string(argv[2])==argv[3])return 2;
 std::ifstream prior(argv[3],std::ios::binary);if(prior)throw std::runtime_error("preserve prior audit output");
 tSharedBuffer data;unsigned width=0,height=0,planes=0;
 if(std::string(argv[1])=="iff"){
  cGraphics_Amiga g;auto image=g.DecodeIFF(argv[2]);data=image.mData;
  width=image.mDimension.mWidth;height=image.mDimension.mHeight;planes=image.mPlanes;
  if(!width || !height || !planes)throw std::runtime_error("IFF metadata invalid");
 }else if(std::string(argv[1])=="raw")data=resource.fileGet(argv[2]);else return 2;
 if(!data || data->empty())throw std::runtime_error("decode rejected/empty");
 std::ofstream out(argv[3],std::ios::binary);out.write(reinterpret_cast<const char*>(data->data()),data->size());
 if(!out)throw std::runtime_error("audit output failed");
 std::cout<<"{\"width\":"<<width<<",\"height\":"<<height<<",\"planes\":"<<planes<<",\"bytes\":"<<data->size()<<"}\n";
 return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
'''
    return header+crc+'\n'+rnc+'\n'+iff+'\n'+main


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--out',type=Path,required=True)
    a=p.parse_args()
    if a.out.exists():p.error('Preserve previous extracted audit source')
    a.out.write_text(build())

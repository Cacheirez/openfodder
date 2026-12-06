// GPL-3.0-or-later. Deterministic opaque-tile export and static contrast diagram.
// No painting, seam correction, engine integration or new character artwork.
#define STB_IMAGE_IMPLEMENTATION
#include "Utils/stb_image.h"
#include "Utils/SoldierVariant.hpp"
#include "Utils/json.hpp"
#include <fstream>
#include <iterator>
#include <iostream>

using Bytes=std::vector<uint8_t>;
static Bytes read(const std::string& path) {
    std::ifstream in(path,std::ios::binary);
    if(!in)throw std::runtime_error("input missing");
    return Bytes(std::istreambuf_iterator<char>(in),std::istreambuf_iterator<char>());
}
static void save(const std::string& path,const Bytes& pixels) {
    std::ifstream existing(path,std::ios::binary);
    if(existing){if(read(path)!=pixels)throw std::runtime_error("preserve differing derivative");return;}
    std::ofstream out(path,std::ios::binary);out.write(reinterpret_cast<const char*>(pixels.data()),pixels.size());
    if(!out)throw std::runtime_error("output failed");
}
int main(int argc,char** argv) {
    if(argc!=4)return 2;
    try {
        int w=0,h=0,n=0;
        auto source=std::unique_ptr<unsigned char,void(*)(void*)>(stbi_load(argv[1],&w,&h,&n,4),stbi_image_free);
        if(!source || w!=h || w<192 || w>8192)throw std::runtime_error("square master dimensions");
        for(size_t p=3;p<size_t(w)*h*4;p+=4)if(source.get()[p]!=255)throw std::runtime_error("opaque master required");
        const std::string out=argv[2],candidate=argv[3];
        Bytes full;
        for(int d:{8,12}) {
            const int size=16*d;Bytes pixels(size*size*4);
            // Same integer box-average export policy as established batch builder;
            // full master / full tile, no crop, anchor change, alpha threshold or edge edit.
            for(int y=0;y<size;++y)for(int x=0;x<size;++x){
                const int x0=x*w/size,x1=(x+1)*w/size,y0=y*h/size,y1=(y+1)*h/size;
                uint64_t sums[3]={};const uint64_t count=uint64_t(x1-x0)*(y1-y0);
                for(int sy=y0;sy<y1;++sy)for(int sx=x0;sx<x1;++sx)
                    for(int c=0;c<3;++c)sums[c]+=source.get()[(sy*w+sx)*4+c];
                for(int c=0;c<3;++c)pixels[(y*size+x)*4+c]=uint8_t(sums[c]/count);
                pixels[(y*size+x)*4+3]=255;
            }
            save(out+"/grass-000-"+std::to_string(d)+"x.rgba",pixels);
            if(d==12)full=pixels;
        }
        // Two 3x3 repetitions at exact 12x, right panel with approved actors.
        constexpr int tile=192,panel=576,gap=24,width=1176,height=576;
        Bytes preview(width*height*4,255);
        for(int y=0;y<height;++y)for(int x=0;x<width;++x){
            const int local=x<panel?x:x-panel-gap;
            for(int c=0;c<3;++c)preview[(y*width+x)*4+c]=local>=0?
                full[((y%tile)*tile+local%tile)*4+c]:24;
        }
        std::ifstream input(candidate+"/candidate-manifest.json");nlohmann::json manifest;input>>manifest;
        auto asset=[&](const std::string& id){
            for(const auto& a:manifest.at("assets"))if(a.at("id")==id)return a;
            throw std::runtime_error("contrast asset absent");
        };
        auto draw=[&](const nlohmann::json& a,int dx,int dy){
            const std::string file=a.at("file");if(file.find('/')!=std::string::npos || file.find('\\')!=std::string::npos)throw std::runtime_error("asset path");
            const int aw=a.at("width").get<int>()*12,ah=a.at("height").get<int>()*12;
            auto rgba=read(candidate+"/"+file);
            if(a.at("density")!=12 || rgba.size()!=size_t(aw)*ah*4 || openfodder::SoldierSHA256(rgba)!=a.at("sha256") || dx<0 || dy<0 || dx+aw>width || dy+ah>height)throw std::runtime_error("contrast asset contract");
            for(int y=0;y<ah;++y)for(int x=0;x<aw;++x){
                const size_t s=(y*aw+x)*4,t=((dy+y)*width+dx+x)*4;const unsigned alpha=rgba[s+3];
                for(int c=0;c<3;++c)preview[t+c]=uint8_t((rgba[s+c]*alpha+preview[t+c]*(255-alpha)+127)/255);
            }
        };
        int x=panel+gap+72;
        for(const auto& id:{"s7-f0-12","enemy-v2-walk-42-f0-12x"}){
            const auto body=asset(id);const auto shadow=body.at("ground_shadow");
            draw(asset(shadow.at("asset")),x+shadow.at("x_quarters").get<int>()*3,192+shadow.at("y_quarters").get<int>()*3);
            draw(body,x,192);x+=240;
        }
        save(out+"/contrast-12x.rgba",preview);
        std::cout<<"PASS opaque full-tile 8x/12x export and static contrast (not game rendering)\n";
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}

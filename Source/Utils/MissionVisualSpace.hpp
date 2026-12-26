// GPL-3.0-or-later. Ordered world image and explicit fixed-screen writes.
#pragma once
#include "MissionTemporal.hpp"
#include "OrderedSoldierArt.hpp"
#include "ScreenTransform.hpp"
#include <cmath>
namespace openfodder {
struct MissionScreenWrite {
    // Composition of native overwrite/OR operations, including zero and OR 0.
    uint8_t keep=255,value=0;
    void append(const IndexedWrite& w){if(!w.bitwiseOr){keep=0;value=w.value;}else value|=w.value;}
    uint8_t apply(uint8_t before) const{return uint8_t((before&keep)|value);}
};
struct MissionVisualLayers {
    MissionLayerSequence world;
    std::map<size_t,MissionScreenWrite> screen;
};
inline bool MissionScreenLayer(const MissionLayer& l) {
    return l.operation==MissionLayerOperation::Sidebar ||
        (l.operation==MissionLayerOperation::Pixels &&
         (l.role==MissionLayerRole::Sidebar || l.role==MissionLayerRole::Cursor)) ||
        (l.operation==MissionLayerOperation::Soldier && l.soldier.isCursor);
}
// Copy only the typed screen suffix of a verified native publication. In
// particular this must not retain the transient temporal frame or its lease.
inline std::map<size_t,MissionScreenWrite> CaptureMissionVisualScreen(const MissionFrame& frame,
        const MissionLayerSequence* projected=nullptr) {
    std::map<size_t,MissionScreenWrite> screen;
    const auto id=frame.classic.destination;const size_t width=frame.classic.width,height=frame.classic.height;
    if(!id || !width || !height || width>4096 || height>4096)throw std::invalid_argument("visual screen extent");
    const auto& layers=projected?projected->layers:frame.orders.layers;
    size_t terrain=layers.size(),lastWorld=terrain;
    for(size_t i=0;i<layers.size();++i){const auto& l=layers[i];if(l.destination!=id)continue;
        if(l.operation==MissionLayerOperation::Terrain)terrain=i;
        if(l.operation==MissionLayerOperation::Terrain ||
           (l.operation==MissionLayerOperation::Soldier && !l.soldier.isCursor))lastWorld=i;
    }
    if(terrain==layers.size())throw TemporalUnavailable("visual-no-world-background");
    auto write=[&](const IndexedWrite& w){
        if(w.offset<0 || size_t(w.offset)>=width*height)throw std::out_of_range("visual-screen-write");
        screen[size_t(w.offset)].append(w);
    };
    bool started=false;
    for(size_t i=terrain+1;i<layers.size();++i){const auto& l=layers[i];if(l.destination!=id)continue;
        if(!MissionScreenLayer(l)){
            if(started)throw TemporalUnavailable("visual-control-after-screen-writes");
            continue;
        }
        if(i<lastWorld)throw TemporalUnavailable("visual-screen-before-world-complete");
        started=true;
        if(l.operation==MissionLayerOperation::Pixels)for(const auto& w:l.pixels.writes)write(w);
        else if(l.operation==MissionLayerOperation::Sidebar){
            if(!l.sidebar.rows)continue;
            if(!l.sidebar.pixels || l.sidebar.rows>height || l.sidebar.destinationStride!=width ||
               l.sidebar.pixels->size()<l.sidebar.rows*48 || l.sidebar.destinationOffset>=width*height ||
               (l.sidebar.rows-1)*width+47>=width*height-l.sidebar.destinationOffset)
                throw std::invalid_argument("visual screen sidebar");
            for(size_t y=0;y<l.sidebar.rows;++y)for(size_t x=0;x<48;++x)
                write({ptrdiff_t(l.sidebar.destinationOffset+y*width+x),(*l.sidebar.pixels)[y*48+x],false});
        }else{
            if(l.soldier.suppressCursorPixels)throw std::invalid_argument("suppressed cursor in recorded pixel commands");
            auto draw=l.soldier.draw;draw.source=l.soldier.resource.source();
            ValidateMissionSpriteRaster(draw,l.soldier.resource,width,width*height);
            for(const auto& w:CaptureSprite8Producer(draw,l.soldier.resource.layout,width).writes)write(w);
        }
    }
    return screen;
}
inline MissionVisualLayers PrepareMissionVisualLayers(const MissionFrame& frame,int mapX,int mapY) {
    MissionVisualLayers out;out.world=PrepareTemporalMission(frame,mapX,mapY);
    const auto id=frame.classic.destination;
    // Validate all source reads/writes before turning typed HUD/cursor commands
    // into an overlay. This is operation provenance, never an image difference.
    ComposeMissionLayers(out.world);
    out.screen=CaptureMissionVisualScreen(frame,&out.world);
    size_t terrain=out.world.layers.size();
    for(size_t i=0;i<out.world.layers.size();++i)
        if(out.world.layers[i].destination==id && out.world.layers[i].operation==MissionLayerOperation::Terrain)terrain=i;
    std::vector<MissionLayer> world;world.reserve(out.world.layers.size());
    for(size_t i=0;i<out.world.layers.size();++i){const auto& layer=out.world.layers[i];
        if(layer.destination!=id || i<=terrain || !MissionScreenLayer(layer))world.push_back(layer);
    }
    out.world.layers=std::move(world);return out;
}
struct MissionVisualImage {
    OrderedSoldierFrame world;
    std::shared_ptr<const std::vector<uint8_t>> indices;
    std::array<uint32_t,255> colors{};
    std::map<size_t,MissionScreenWrite> screen;
    double fractionX=0,fractionY=0;
    int16_t skipX=16,skipY=16;
    // Coordinates are native surface coordinates, sampled at the output pixel
    // centre. HUD/cursor writes remain at that coordinate; only world lookup
    // uses the fractional camera. No game state, SDL call or frame capture.
    uint32_t sample(double x,double y) const {
        const auto w=world.background.width,h=world.background.height;
        const auto d=world.density;
        if(d!=1&&d!=8&&d!=12)throw std::invalid_argument("visual sample density");
        if(!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(fractionX)||!std::isfinite(fractionY)||
           fractionX<0||fractionX>=1||fractionY<0||fractionY>=1||x<0||y<0||x>=w||y>=h||
           x+fractionX>=w||y+fractionY>=h || !indices || indices->size()!=w*h)
            throw std::out_of_range("visual sampling extent");
        if(x<skipX || y<skipY)return 0;
        const double sx=x+fractionX,sy=y+fractionY;
        const auto source=size_t(sy)*w+size_t(sx),target=size_t(y)*w+size_t(x);
        const auto ui=screen.find(target);
        if(ui!=screen.end()){
            const auto v=ui->second.apply((*indices)[source]);
            return v && v<colors.size()?colors[v]:0u;
        }
        const auto cell=world.cells.find(source);
        if(cell==world.cells.end())return world.background.pixels.at(source);
        if(cell->second.size()!=size_t(d)*d)throw std::invalid_argument("visual cell extent");
        const size_t px=std::min(size_t((sx-std::floor(sx))*d),size_t(d-1));
        const size_t py=std::min(size_t((sy-std::floor(sy))*d),size_t(d-1));
        return cell->second[py*d+px];
    }
};
inline MissionVisualImage ComposeMissionVisualImage(const MissionFrame& frame,double mapX,double mapY,unsigned density,
        const std::function<OrderedSoldierAsset(const PreparedSpriteDraw&)>& resolve,
        size_t maxCellBytes=64u*1024u*1024u,const CD32TerrainFragment* terrain=nullptr,
        const std::function<std::pair<double,double>(const PreparedSpriteDraw&)>* motion=nullptr) {
    if(!std::isfinite(mapX)||!std::isfinite(mapY)||mapX<16||mapY<0||mapX>32767||mapY>32767)
        throw std::invalid_argument("visual camera coordinate");
    // Validate retained geometry before classifying a fractional camera outside
    // a valid map as legitimate temporal unavailability.
    auto layers=PrepareMissionVisualLayers(frame,int(std::floor(mapX)),int(std::floor(mapY)));
    const auto& temporal=TemporalData(frame);
    if(mapX+temporal.stamp.viewWidth>double(temporal.mapWidth-1)*16 ||
       mapY+temporal.stamp.viewHeight>double(temporal.mapHeight)*16)
        throw TemporalUnavailable("fractional-visual-origin-outside-native-map");
    MissionVisualImage image;image.fractionX=mapX-std::floor(mapX);image.fractionY=mapY-std::floor(mapY);
    image.screen=std::move(layers.screen);
    for(const auto& dest:layers.world.destinations)if(dest.initial.destination==frame.classic.destination){
        image.colors=dest.initial.indexed.colors;image.skipX=dest.initial.indexed.skipX;image.skipY=dest.initial.indexed.skipY;
    }
    image.world=ComposeOrderedSoldierArt(layers.world,frame.classic.destination,density,resolve,maxCellBytes,terrain,&image.indices,motion);
    if(image.world.missing)throw std::invalid_argument("unresolved visual world resource");
    return image;
}
// Bounded scratch lookups are borrowed only inside this call. No pointer escapes
// or survives a move of image. The scalar sampler above remains the oracle.
inline void RasterizeMissionVisualImageInto(const MissionVisualImage& image,
        const ScreenRect& crop,size_t width,size_t height,PresentationTarget& result,
        size_t maxBytes=64u*1024u*1024u) {
    const auto& bg=image.world.background;const size_t w=bg.width,h=bg.height;
    const unsigned d=image.world.density;
    if(!w||!h||w>4096||h>4096||bg.stride!=w||bg.pixels.size()!=w*h||
       !image.indices||image.indices->size()!=w*h||(d!=1&&d!=8&&d!=12)||
       !ScreenTransform::RectValid(crop)||crop.x<0||crop.y<0||
       !std::isfinite(image.fractionX)||!std::isfinite(image.fractionY)||
       image.fractionX<0||image.fractionX>=1||image.fractionY<0||image.fractionY>=1||
       crop.x+crop.w+image.fractionX>w||crop.y+crop.h+image.fractionY>h||
       image.skipX<0||image.skipY<0||!width||!height||width>16384||height>16384)
        throw std::invalid_argument("visual raster extent");
    struct Column {size_t source,target,sub;bool skipped;};
    size_t remaining=maxBytes;
    auto reserve=[&](size_t count,size_t item){
        if(count>remaining/item)throw std::length_error("visual raster scratch budget");
        remaining-=count*item;
    };
    reserve(width*height,sizeof(uint32_t));
    reserve(w*h,sizeof(const std::vector<uint32_t>*));
    reserve(w*h,sizeof(uint32_t));reserve(width,sizeof(Column));
    std::vector<const std::vector<uint32_t>*> cells(w*h,nullptr);
    for(const auto& cell:image.world.cells){
        if(cell.first>=cells.size()||cell.second.size()!=size_t(d)*d)
            throw std::invalid_argument("visual raster cell");
        cells[cell.first]=&cell.second;
    }
    std::vector<uint32_t> ui(w*h,0);
    for(const auto& item:image.screen){
        if(item.first>=ui.size())throw std::out_of_range("visual raster screen write");
        ui[item.first]=0x10000u|(uint32_t(item.second.keep)<<8)|item.second.value;
    }
    std::vector<Column> columns(width);
    for(size_t x=0;x<width;++x){
        const double target=crop.x+(x+.5)*crop.w/width,source=target+image.fractionX;
        if(target<0||target>=w||source<0||source>=w)throw std::out_of_range("visual raster column rounding");
        columns[x]={size_t(source),size_t(target),
            std::min(size_t((source-std::floor(source))*d),size_t(d-1)),target<image.skipX};
    }
    result.destination=bg.destination;
    result.width=width;result.height=height;result.stride=width;result.pixels.resize(width*height);
    auto output=result.pixels.data();const auto indices=image.indices->data();
    for(size_t y=0;y<height;++y){
        const double target=crop.y+(y+.5)*crop.h/height,source=target+image.fractionY;
        if(target<0||target>=h||source<0||source>=h)throw std::out_of_range("visual raster row rounding");
        const size_t sourceRow=size_t(source)*w,targetRow=size_t(target)*w;
        const size_t subRow=std::min(size_t((source-std::floor(source))*d),size_t(d-1))*d;
        if(target<image.skipY){std::fill_n(output,width,0);output+=width;continue;}
        for(const auto& x:columns){
            if(x.skipped){*output++=0;continue;}
            const size_t n=sourceRow+x.source;
            const auto code=ui[targetRow+x.target];
            if(code){
                const uint8_t v=uint8_t((indices[n]&uint8_t(code>>8))|uint8_t(code));
                *output++=v&&v<image.colors.size()?image.colors[v]:0;
            }else if(cells[n])*output++=(*cells[n])[subRow+x.sub];
            else *output++=bg.pixels[n];
        }
    }
}
inline PresentationTarget RasterizeMissionVisualImage(const MissionVisualImage& image,
        const ScreenRect& crop,size_t width,size_t height,size_t maxBytes=64u*1024u*1024u) {
    PresentationTarget result;
    RasterizeMissionVisualImageInto(image,crop,width,height,result,maxBytes);
    return result;
}
} // namespace openfodder

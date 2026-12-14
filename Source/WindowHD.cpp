// GPL-3.0-or-later. Experimental per-draw HD presentation; classic by default.
#include "stdafx.hpp"
#include "Utils/SoldierArtSDL.hpp"
#include "Utils/SoldierArtCompare.hpp"
#include "c01_8.hpp"
#include "c01_12.hpp"
#include "Utils/SoldierArtBatch.hpp"
#include "Utils/OrderedSoldierSDL.hpp"
#include "Utils/OrderedSoldierRegistry.hpp"
#include "Utils/OrderedSoldierCoverage.hpp"
#include "Utils/PaletteTransfer.hpp"
#include <set>

bool cSurface::ClassicEnemyExperimentEnabled() {
    static const bool enabled = [] {
        const auto* option = std::getenv("OPENFODDER_SOLDIER_ORDERED_CLASSIC_ENEMIES");
        return option && std::strcmp(option, "1") == 0;
    }();
    if (!enabled || !g_Fodder->mVersionCurrent->isAmigaTheOne())
        return false;
    const auto& game = g_Fodder->mGame_Data;
    return game.mMission_Number == 1 && game.mMission_Phase == 2 &&
        game.mCampaign.getName() == "Amiga The One";
}

openfodder::NativeAmiga8Frame cSurface::CaptureNativeAmiga8Frame(
        const openfodder::PreparedSpriteDraw& prepared, bool classicEnemies) {
    const auto& state = prepared.soldier;
    if(openfodder::CF1PlayerCatalogEnabled() && g_Fodder->mVersionCurrent->isCannonFodder1()){
        const auto& r=prepared.resource;const auto& g=state.geometry;
        if(!state.valid || !r || r.offset>65535 ||
           (g.format!=openfodder::SpriteDrawFormat::PC && g.format!=openfodder::SpriteDrawFormat::Amiga8))return {};
        const auto* row=g_Fodder->Sprite_Get_Sheet(state.sheet,state.frame);
        if(!row || row->mLoadSegment!=state.segment || row->mLoadOffset>r.offset ||
           row->mColCount!=g.columns || row->mRowCount!=g.rows || row->mModX!=g.modX || row->mModY!=g.modY)return {};
        openfodder::NativeAmiga8Frame n={state.type,state.sheet,state.frame,state.segment,uint16_t(r.offset),
            row->mColCount,row->mRowCount,row->mModX,row->mModY,
            state.scene,state.generation,state.slot,r.generation,r.bytes};
        n.cf1=true;n.layout=r.layout;n.palette=r.palette;n.frameOffset=row->mLoadOffset;
        if(state.slot<g_Fodder->mSprites.size()){
            const auto& actor=g_Fodder->mSprites[state.slot];
            if(actor.mPresentationGeneration!=state.generation || actor.mSpriteType!=state.type || actor.mPersonType!=state.personType)return {};
            if(state.type==0 && state.personType==0)n.role=1;
            else if(openfodder::CF1EnemyCatalogEnabled() && (state.type==5 || state.type==36 || state.type==106))n.role=2;
            else if(openfodder::CF1EnemyCatalogEnabled() && state.type==41 && state.sheet==0xc4)n.role=6;
            else if(state.type==22){
                bool ownerFound=false;
                for(size_t ownerSlot=0;ownerSlot<g_Fodder->mSprites.size();++ownerSlot){
                    const auto& owner=g_Fodder->mSprites[ownerSlot];
                    if(&owner!=actor.mOwnerSprite)continue;
                    if(ownerSlot==state.slot || actor.mCurrentVehicle!=&owner ||
                       !owner.mPresentationGeneration || actor.mAIAggression<0)return {};
                    ownerFound=true;n.ownerSlot=ownerSlot;n.ownerGeneration=owner.mPresentationGeneration;
                    // mAIAggression retains the native owner type at creation;
                    // a later destruction in this tick must not change its art.
                    n.ownerType=actor.mAIAggression;n.ownerPerson=owner.mPersonType;
                    n.ownerX=owner.mPosX;n.ownerY=owner.mPosY;n.ownerHeight=owner.mHeight;
                    if(n.ownerType==0 && n.ownerPerson==0)n.role=3;
                    else if(openfodder::CF1EnemyCatalogEnabled() && (n.ownerType==5 || n.ownerType==36))n.role=4;
                    break;
                }
                if(!ownerFound)return {};
            }
        }
        return n;
    }
    const bool firstSheet = classicEnemies && state.type == eSprite_Enemy && state.segment == eGFX_IN_GAME;
    if (!state.valid || !g_Fodder->mVersionCurrent->isAmigaTheOne() ||
        (state.segment != eGFX_IN_GAME2 && !firstSheet))
        return {};
    const auto* row = g_Fodder->Sprite_Get_Sheet(state.sheet, state.frame);
    if (!row)
        return {};
    return {state.type, state.sheet, state.frame, row->mLoadSegment, row->mLoadOffset,
        row->mColCount, row->mRowCount, row->mModX, row->mModY,
        state.scene, state.generation, state.slot, prepared.resource.generation, prepared.resource.bytes};
}

static const char* MissionHDRendererRejection(SDL_Renderer* renderer) {
    float sx=0,sy=0;int w=0,h=0;
    SDL_RendererLogicalPresentation logical=SDL_LOGICAL_PRESENTATION_DISABLED;
    if(SDL_GetRenderTarget(renderer))return "renderer-target";
    if(SDL_RenderClipEnabled(renderer))return "renderer-clip";
    if(!SDL_GetRenderScale(renderer,&sx,&sy) || sx!=1 || sy!=1)return "renderer-scale";
    if(!SDL_GetRenderLogicalPresentation(renderer,&w,&h,&logical) ||
       logical!=SDL_LOGICAL_PRESENTATION_DISABLED)return "renderer-logical-presentation";
    return nullptr;
}

openfodder::MissionHDInput cWindow::PrepareMissionHD(cSurface* image,
        const openfodder::SealedMissionFrame& sealed) {
    openfodder::MissionHDInput input;
    auto flag=[](const char* name){const auto* v=std::getenv(name);return v && std::strcmp(v,"1")==0;};
    const auto* option=std::getenv("OPENFODDER_SOLDIER_HD");
    if(!option || (std::strcmp(option,"8") && std::strcmp(option,"12")))return input;
    input.density=std::strcmp(option,"12")==0?12:8;
    input.diagnostics=flag("OPENFODDER_HD_DIAGNOSTICS");
    input.traceKeys=flag("OPENFODDER_ORDERED_KEYS");
    input.batch=flag("OPENFODDER_SOLDIER_BATCH");
    input.hybrid=openfodder::HybridMissionArtEnabled();
    auto reject=[&](const char* reason){input.rejection=reason;return input;};
    if(flag("OPENFODDER_SOLDIER_ART"))return reject("native-art-enabled");
    if(!cSurface::MissionPublicationEnabled())return reject("publication-disabled");
    if(image!=g_Fodder->mSurface)return reject("not-mission-surface");
    if(!g_Fodder->mPhase_In_Progress)return reject("outside-mission");
    const bool frozenPause=g_Fodder->mPhase_Paused && openfodder::CF1PlayerCatalogEnabled();
    input.frozenPause=frozenPause;
    if(g_Fodder->mPhase_Paused && !frozenPause)return reject("paused");
    if(frozenPause && (!g_Fodder->mSurface2 || g_Fodder->mSurface2==image))return reject("missing-pause-text");
    if(g_Fodder->mPhase_ShowMapOverview)return reject("map-overview");
    if(g_Fodder->mInterruptCallback)return reject("scene-callback");
    if(image->isLoadedImage())return reject("loaded-image");
    input.paletteTransition=image->isPaletteAdjusting() && !image->paletteMatchesTarget();
    if(input.paletteTransition && !openfodder::CF1PlayerCatalogEnabled())return reject("palette-transition");
    if(!image->MissionAuditActive() && !frozenPause)return reject("missing-audit-interval");
    try {
        // Synchronous adapter only. Active mission reuses the already verified
        // input; legacy pause still captures at its original publication point.
        if(sealed) input.frame=sealed;
        else {
            auto frame=std::make_shared<openfodder::MissionFrame>();
            frame->orders=image->VerifyMissionAudit(g_Fodder->mSurfaceFinal,nullptr,frozenPause);
            input.frame=frame;
        }
        const auto& scene=input.frame->orders;
        if(scene.destinations.empty())return reject(frozenPause?"ordered-pause-invalid-audit":"ordered-invalid-audit");
        if(sealed) {
            const auto destination=sealed->classic.destination;
            for(const auto& source:scene.destinations)
                if(source.initial.destination==destination)input.current=source.initial;
            if(!input.current.destination)return reject("ordered-invalid-audit");
        }else input.current=image->CapturePresentation();
        const auto& current=input.current;
        bool nonBlack=false;for(auto color:current.indexed.colors)nonBlack|=(color&0xffffffu)!=0;
        if(!nonBlack)return reject("black-palette");
        static openfodder::PresentationDestinationId paletteDestination;static uint64_t paletteScene=0;
        static std::array<uint32_t,255> paletteReference{};static bool referenceValid=false;
        if(paletteDestination!=current.destination || paletteScene!=g_Fodder->mPresentationScene){
            paletteDestination=current.destination;paletteScene=g_Fodder->mPresentationScene;referenceValid=false;
        }
        if(input.paletteTransition){
            const auto target=image->missionPaletteTarget();
            if(input.paletteArt.transfer.build(target,current.indexed.colors)){
                paletteReference=target;referenceValid=true;
            }else if(!referenceValid || !input.paletteArt.transfer.build(paletteReference,current.indexed.colors))
                return reject("palette-transition");
        }else {paletteReference=current.indexed.colors;referenceValid=true;}
        input.paletteReference=paletteReference;
        for(const auto& layer:scene.layers)
            if(layer.operation==openfodder::MissionLayerOperation::Soldier &&
               layer.soldier.soldier.scene!=g_Fodder->mPresentationScene)return reject("stale-scene");
        const auto* orderedPath=std::getenv("OPENFODDER_SOLDIER_ORDERED_MANIFEST");
        if(orderedPath && *orderedPath){
            input.ordered=true;
            static std::string loadedPath;
            static std::shared_ptr<const openfodder::OrderedSoldierRegistry> registry;
            try {
                if(!registry || loadedPath!=orderedPath){
                    auto next=std::make_shared<const openfodder::OrderedSoldierRegistry>(
                        openfodder::OrderedSoldierRegistry::Load(orderedPath));
                    registry=std::move(next);loadedPath=orderedPath;
                }
                input.registry=registry;
            }catch(const std::exception&){return reject("ordered-manifest-invalid");}
            const auto& game=g_Fodder->mGame_Data;
            input.terrainEnabled=flag("OPENFODDER_CD32_TERRAIN_FRAGMENT") &&
                g_Fodder->mVersionCurrent->isCannonFodder1() && g_Fodder->mVersionCurrent->isAmiga() &&
                g_Fodder->mVersionCurrent->mRelease==eRelease::Retail &&
                g_Fodder->mVersionCurrent->mDataPath=="Amiga_CD" && game.mCampaign.getName()=="Cannon Fodder" &&
                game.mMission_Number==1 && game.mMission_Phase==1;
            if(input.terrainEnabled)input.terrainMapValid=g_Fodder->mMapLoaded->getWidth()==19 &&
                g_Fodder->mMapLoaded->getHeight()==15 && g_Fodder->mMap->size()==666 &&
                openfodder::SoldierSHA256(*g_Fodder->mMap)==openfodder::CD32TerrainMapSHA();
            if(frozenPause)input.pauseText=openfodder::RasterizePresentationSurface(g_Fodder->mSurface2->CapturePresentation());
        }
        return input;
    } catch(const std::bad_alloc&) {return reject("allocation-failed");}
      catch(const std::invalid_argument&) {return reject("ordered-invalid-resource");}
      catch(const std::out_of_range&) {return reject("ordered-resource-bounds");}
      catch(const std::length_error&) {return reject("ordered-budget-exceeded");}
}

int cWindow::RenderSealedMissionHD(cSurface* image,const SDL_FRect& src,const SDL_FRect& dst,
        const openfodder::MissionHDInput& input) {
    if(!input.density)return -1;
    const char* option=input.density==12?"12":"8";
    // Opt-in, bounded diagnostics: each distinct reason once per process.
    auto report=[&](const char* reason){
        if(!input.diagnostics)return;
        static const char* seen[40]={};static unsigned count=0;
        for(unsigned i=0;i<count;++i)if(std::strcmp(seen[i],reason)==0)return;
        if(count<40){seen[count++]=reason;std::fprintf(stderr,
            "SOLDIER_HD_REASON: %s density=%s\n",reason,option);
            if(std::strncmp(reason,"sdl-error",9)==0)std::fprintf(stderr,"SOLDIER_HD_SDL_ERROR: %s\n",SDL_GetError());}
    };
    auto classic=[&](const char* reason){report(reason);return -1;};
    if(input.rejection){
        if(input.ordered && std::strcmp(input.rejection,"ordered-manifest-invalid")==0 && input.frame)
            openfodder::OrderedSoldierCoverage(input.frame->orders,input.current.destination,input.density).finish("manifest-invalid");
        return classic(input.rejection);
    }
    // Destination/interval checks are sink guards, not world reclassification.
    if(input.frame->interval && !image->MissionFrameCurrent(input.frame))return classic("stale-scene");
    if(const auto* reason=MissionHDRendererRejection(mRenderer))return classic(reason);
    const auto& scene=input.frame->orders;
    const auto& current=input.current;
    auto paletteArt=input.paletteArt; // Per-consumer recolour cache; sealed input stays immutable.
    const auto& paletteReference=input.paletteReference;
    const bool paletteTransition=input.paletteTransition, frozenPause=input.frozenPause;
    try {
        const auto compositionStart=openfodder::MissionFrameMetrics::get().now();
        if(input.ordered){
            const bool hybrid=input.hybrid;
            const unsigned density=input.density;
            const auto& registry=input.registry;
            openfodder::OrderedSoldierCoverage coverage(scene,current.destination,density);
            const bool traceKeys=input.traceKeys;
            static std::set<std::string> reportedKeys;
            std::vector<openfodder::OrderedSoldierAsset> resolvedCommands;
            bool missing=false;
            for(size_t order=0;order<scene.layers.size();++order){
                const auto& layer=scene.layers[order];
                if(layer.destination!=current.destination || layer.operation!=openfodder::MissionLayerOperation::Soldier)continue;
                const auto& command=layer.soldier;
                const auto key=openfodder::SoldierVariantKey(command,current.indexed.colors);
                auto resolved=registry->resolve(command,key,density,hybrid,
                    current.indexed.width,current.indexed.indices->size(),scene.classicEnemies);
                if(paletteTransition)resolved=paletteArt.apply(std::move(resolved));
                coverage.resolved(order,key,resolved.decision);
                if(traceKeys && reportedKeys.size()<8192 && reportedKeys.insert(key).second)
                    std::fprintf(stderr,"SOLDIER_ORDERED_KEY: key=%s type=%d sheet=%d frame=%d decision=%d\n",
                        key.c_str(),command.soldier.type,command.soldier.sheet,command.soldier.frame,int(resolved.decision));
                missing|=resolved.decision==openfodder::SoldierArtDecision::Missing;
                resolvedCommands.push_back(resolved);
            }
            // Census first; reject incomplete intervals before CPU/GPU work.
            if(missing){coverage.finish("missing-variant");return classic("ordered-missing-variant");}
            openfodder::CD32TerrainFragment terrain;
            const bool terrainEnabled=input.terrainEnabled;
            if(terrainEnabled){
                if(!input.terrainMapValid){
                    coverage.finish("terrain-map-unqualified");return classic("terrain-map-unqualified");
                }
                terrain=registry->cd32TerrainFragment();
                if(!terrain.pixels){coverage.finish("terrain-art-missing");return classic("terrain-art-missing");}
                openfodder::ValidateCD32TerrainPalette(paletteReference);
                if(paletteTransition)terrain.pixels=paletteArt.pixels(terrain.pixels);
            }
            size_t commandIndex=0;
            auto frame=openfodder::ComposeOrderedSoldierArt(scene,current.destination,density,
                [&](const openfodder::PreparedSpriteDraw&){return resolvedCommands.at(commandIndex++);},
                64u*1024u*1024u,terrainEnabled?&terrain:nullptr);
            openfodder::MissionFrameMetrics::get().recordComposition(frame,compositionStart);
            if(frozenPause)openfodder::ApplyOrderedPauseText(frame,
                input.pauseText);
            if(!frame.complete()){coverage.finish("no-body");return classic("ordered-no-body");}
            bool replaced=false;
            const bool drawn=openfodder::RenderOrderedSoldierHD(mRenderer,frame,image->GetTexture(),src,dst,replaced);
            coverage.finish(replaced?"published":drawn?"classic-recovered":"recovery-failed");
            if(!replaced)report(drawn?"sdl-error-classic-recovered":"sdl-error-recovery-failed");
            if(replaced)report("ordered-published");
            if(replaced && terrainEnabled){
                if(input.diagnostics)
                    std::fprintf(stderr,"TERRAIN_FRAGMENT_RESULT: applied=%zu cropped_classic=%zu cells_total=%zu\n",
                        frame.terrainReplaced,frame.terrainCroppedClassic,frame.cells.size());
            }
            if(replaced && frozenPause)report("ordered-pause-published");
            return drawn?1:0;
        }
        if(paletteTransition)return classic("palette-transition"); // Legacy fixed-art paths retain their guard.
        static const auto a8=std::make_shared<const std::vector<uint32_t>>(
            openfodder::SoldierArtPixels8().begin(),openfodder::SoldierArtPixels8().end());
        static const auto a12=std::make_shared<const std::vector<uint32_t>>(
            openfodder::SoldierArtPixels12().begin(),openfodder::SoldierArtPixels12().end());
        const bool high=std::string(option)=="12";
        openfodder::SoldierArtHDAsset asset;asset.density=high?12:8;asset.pixels=high?a12:a8;
        const bool useBatch=input.batch;
        if(useBatch){
            asset=openfodder::SelectSoldierBatch(scene,current.destination,high?12:8);
            if(!asset.pixels)return classic("no-eligible-batch-key");
        }
        const auto composeStart=SDL_GetTicksNS();
        const auto frame=openfodder::ComposeSoldierArtHDLayers(scene,current.destination,true,asset);
        if(frame.status!=openfodder::SoldierArtHDStatus::Replaced)return classic(frame.reason);
        const auto composeNS=SDL_GetTicksNS()-composeStart;
        SDL_FRect patchRect;
        if(!openfodder::SoldierHDRect(frame,src,dst,patchRect))return classic("viewport-body-clipped");
        bool replaced=false;
        const auto renderStart=SDL_GetTicksNS();
        const bool drawn=openfodder::RenderSoldierHD(mRenderer,frame,image->GetTexture(),src,dst,replaced);
        if(!replaced)report(drawn?"sdl-error-classic-recovered":"sdl-error-recovery-failed");
        if(replaced){
            if(useBatch && input.diagnostics){
                static uint64_t published[6]={};
                const int key=(asset.sheet==2?0:3)+asset.frame;
                const auto count=++published[key];
                if(count==1 || count%256==0)std::fprintf(stderr,
                    "SOLDIER_BATCH_PUBLISHED: sheet=%d frame=%d count=%llu compose_ns=%llu sdl_ns=%llu\n",
                    asset.sheet,asset.frame,(unsigned long long)count,
                    (unsigned long long)composeNS,(unsigned long long)(SDL_GetTicksNS()-renderStart));
            }
            openfodder::SaveSoldierArtComparison(scene,current.destination,frame,src);
            static bool reported=false;
            if(!reported){std::fprintf(stderr,"SOLDIER_HD_SDL: published native background and HD patch\n");reported=true;}
        }
        return drawn?1:0;
    } catch(const std::bad_alloc&) {return classic("allocation-failed");}
      catch(const std::invalid_argument&) {return classic("ordered-invalid-resource");}
      catch(const std::out_of_range&) {return classic("ordered-resource-bounds");}
      catch(const std::length_error&) {return classic("ordered-budget-exceeded");}
}

int cWindow::TryRenderMissionHD(cSurface* image,const SDL_FRect& src,const SDL_FRect& dst) {
    // Legacy callers (notably pause) retain their synchronous capture point.
    if(MissionHDRendererRejection(mRenderer))return -1;
    return RenderSealedMissionHD(image,src,dst,PrepareMissionHD(image,{}));
}

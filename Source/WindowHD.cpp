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
#include "Utils/MissionVisualSDL.hpp"
#include "Utils/MissionVisualShaderSDL.hpp"
#include "Utils/MissionVisualMotion.hpp"

static std::shared_ptr<const openfodder::OrderedSoldierRegistry> MissionOrderedRegistry(const char* path) {
    static std::string loadedPath;
    static std::shared_ptr<const openfodder::OrderedSoldierRegistry> registry;
    if(!registry || loadedPath!=path){
        auto next=std::make_shared<const openfodder::OrderedSoldierRegistry>(
            openfodder::OrderedSoldierRegistry::Load(path));
        registry=std::move(next);loadedPath=path;
    }
    return registry;
}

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
    input.coverageEnabled=flag("OPENFODDER_ORDERED_COVERAGE");
    input.bloodDirections=openfodder::CF1BloodDirectionsEnabled();
    input.impactVariants=openfodder::CF1ImpactVariantsEnabled();
    auto reject=[&](const char* reason){input.rejection=reason;return std::move(input);};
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
        // The temporary recolour cache lives only in this adapter. Returned
        // commands retain their pixel buffers without a mutable consumer cache.
        openfodder::MissionPaletteArt paletteArt;
        if(input.paletteTransition){
            const auto target=image->missionPaletteTarget();
            if(paletteArt.transfer.build(target,current.indexed.colors)){
                paletteReference=target;referenceValid=true;
            }else if(!referenceValid || !paletteArt.transfer.build(paletteReference,current.indexed.colors))
                return reject("palette-transition");
        }else {paletteReference=current.indexed.colors;referenceValid=true;}
        input.paletteReference=paletteReference;
        for(const auto& layer:scene.layers)
            if(layer.operation==openfodder::MissionLayerOperation::Soldier &&
               layer.soldier.soldier.scene!=g_Fodder->mPresentationScene)return reject("stale-scene");
        const auto* orderedPath=std::getenv("OPENFODDER_SOLDIER_ORDERED_MANIFEST");
        if(orderedPath && *orderedPath){
            input.ordered=true;
            std::shared_ptr<const openfodder::OrderedSoldierRegistry> registry;
            try {registry=MissionOrderedRegistry(orderedPath);}
            catch(const std::exception&){input.coverageOutcome="manifest-invalid";return reject("ordered-manifest-invalid");}
            const auto& game=g_Fodder->mGame_Data;
            input.terrainEnabled=flag("OPENFODDER_CD32_TERRAIN_FRAGMENT") &&
                g_Fodder->mVersionCurrent->isCannonFodder1() && g_Fodder->mVersionCurrent->isAmiga() &&
                g_Fodder->mVersionCurrent->mRelease==eRelease::Retail &&
                g_Fodder->mVersionCurrent->mDataPath=="Amiga_CD" && game.mCampaign.getName()=="Cannon Fodder" &&
                game.mMission_Number==1 && game.mMission_Phase==1;
            if(input.terrainEnabled)input.terrainMapValid=g_Fodder->mMapLoaded && g_Fodder->mMap && g_Fodder->mMapLoaded->getWidth()==19 &&
                g_Fodder->mMapLoaded->getHeight()==15 && g_Fodder->mMap->size()==666 &&
                openfodder::SoldierSHA256(*g_Fodder->mMap)==openfodder::CD32TerrainMapSHA();
            // Resolve configuration-dependent catalogues once, before any consumer.
            // Assets own their pixels; the consumer never re-enters a catalogue.
            for(size_t order=0;order<scene.layers.size();++order){
                const auto& layer=scene.layers[order];
                if(layer.destination!=current.destination || layer.operation!=openfodder::MissionLayerOperation::Soldier)continue;
                const auto key=openfodder::SoldierVariantKey(layer.soldier,current.indexed.colors);
                auto art=registry->resolve(layer.soldier,key,input.density,input.hybrid,
                    current.indexed.width,current.indexed.indices->size(),scene.classicEnemies);
                if(input.paletteTransition)art=paletteArt.apply(std::move(art));
                input.missing|=art.decision==openfodder::SoldierArtDecision::Missing;
                input.art.push_back({order,key,std::move(art)});
            }
            if(input.terrainEnabled && !input.missing){
                if(!input.terrainMapValid){input.coverageOutcome="terrain-map-unqualified";return reject("terrain-map-unqualified");}
                input.terrain=registry->cd32TerrainFragment();
                if(!input.terrain.pixels){input.coverageOutcome="terrain-art-missing";return reject("terrain-art-missing");}
                openfodder::ValidateCD32TerrainPalette(input.paletteReference);
                if(input.paletteTransition)input.terrain.pixels=paletteArt.pixels(input.terrain.pixels);
            }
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
        if(input.ordered && input.frame)try {
            openfodder::OrderedSoldierCoverage coverage(input.frame->orders,input.current.destination,input.density,
                input.coverageEnabled,input.bloodDirections,input.impactVariants);
            for(const auto& command:input.art)coverage.resolved(command.order,command.key,command.asset.decision);
            if(input.coverageOutcome)coverage.finish(input.coverageOutcome);
        } catch(const std::bad_alloc&) {
            // Optional census allocation cannot prevent independent classic recovery.
        }
        return classic(input.rejection);
    }
    // Destination/interval checks are sink guards, not world reclassification.
    if(input.frame->interval && !image->MissionFrameCurrent(input.frame))return classic("stale-scene");
    if(const auto* reason=MissionHDRendererRejection(mRenderer))return classic(reason);
    const auto& scene=input.frame->orders;
    const auto& current=input.current;
    const bool paletteTransition=input.paletteTransition, frozenPause=input.frozenPause;
    try {
        const auto compositionStart=openfodder::MissionFrameMetrics::get().now();
        if(input.ordered){
            const unsigned density=input.density;
            openfodder::OrderedSoldierCoverage coverage(scene,current.destination,density,
                input.coverageEnabled,input.bloodDirections,input.impactVariants);
            static std::set<std::string> reportedKeys;
            for(const auto& prepared:input.art){
                const auto& command=scene.layers.at(prepared.order).soldier;
                coverage.resolved(prepared.order,prepared.key,prepared.asset.decision);
                if(input.traceKeys && reportedKeys.size()<8192 && reportedKeys.insert(prepared.key).second)
                    std::fprintf(stderr,"SOLDIER_ORDERED_KEY: key=%s type=%d sheet=%d frame=%d decision=%d\n",
                        prepared.key.c_str(),command.soldier.type,command.soldier.sheet,command.soldier.frame,int(prepared.asset.decision));
            }
            if(input.missing){coverage.finish("missing-variant");return classic("ordered-missing-variant");}
            const bool terrainEnabled=input.terrainEnabled;
            size_t commandIndex=0;
            auto frame=openfodder::ComposeOrderedSoldierArt(scene,current.destination,density,
                [&](const openfodder::PreparedSpriteDraw&){return input.art.at(commandIndex++).asset;},
                64u*1024u*1024u,terrainEnabled?&input.terrain:nullptr);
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


namespace {
uint64_t VisualNow(){return uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(
    std::chrono::steady_clock::now().time_since_epoch()).count());}
auto VisualAssetKey(const openfodder::PreparedSpriteDraw& p,const std::array<uint32_t,255>& colors){
    const auto& s=p.soldier;const auto& n=p.nativeAmiga8;
    return std::make_tuple(s.scene,s.slot,s.generation,s.interval,openfodder::SoldierVariantKey(p,colors),
        s.geometry.height,s.geometry.rowsToSkip,n.role,n.ownerSlot,n.ownerGeneration,n.ownerType,n.ownerPerson);
}
using VisualAssetIdentity=decltype(VisualAssetKey(std::declval<openfodder::PreparedSpriteDraw>(),
    std::declval<std::array<uint32_t,255>>()));
struct VisualEndpointArt {
    std::map<VisualAssetIdentity,openfodder::OrderedSoldierAsset> assets;
    openfodder::MissionVisualRoster roster;
    openfodder::CD32TerrainFragment terrain;
    unsigned density=8;
};
}
struct cWindow::MissionVisualRuntime {
    openfodder::MissionVisualTimeline timeline;
    openfodder::MissionVisualDeadline deadline;
    std::map<uint64_t,VisualEndpointArt> endpoints;
    openfodder::MissionVisualScope parent;
    std::shared_ptr<openfodder::MissionVisualGate> gate;
    openfodder::PresentationTarget native;
    openfodder::PresentationTarget raster;
    openfodder::MissionVisualTexture nativeTexture,visualTexture;
    bool nativeTextureDirty=true;
    std::map<size_t,openfodder::MissionScreenWrite> screen;
    openfodder::MissionWindowInput window;
    openfodder::MissionVisualRoster nativeRoster;
    uint64_t epoch=0,observed=0,published=0,visualPublished=0,moved=0,extras=0,unavailable=0,failures=0;
    bool ready=false,unitTesting=false,stressPass=false;
    int testRepeats=1;
    ~MissionVisualRuntime(){
        timeline.reset();endpoints.clear();
        std::fprintf(stderr,"SCR60_RUNTIME: observed=%llu published=%llu visual=%llu moved=%llu extra=%llu unavailable=%llu failures=%llu retained_at_exit=0\n",
            (unsigned long long)observed,(unsigned long long)published,(unsigned long long)visualPublished,(unsigned long long)moved,(unsigned long long)extras,
            (unsigned long long)unavailable,(unsigned long long)failures);
    }
};
void cWindow::ResetMissionVisual(){mMissionVisualRuntime.reset();}

bool cWindow::StageMissionVisual(cSurface* surface){
    // Called at the existing conversion point with the producer mutex held.
    if(!openfodder::MissionVisualPresentationEnabled()){ResetMissionVisual();return false;}
#if defined(EMSCRIPTEN) || defined(_OFED)
    ResetMissionVisual();return false; // Desktop runtime qualification only.
#endif
    const auto window=CaptureMissionWindowInput();
    const bool eligible=!mMissionVisualFailed && surface==g_Fodder->mSurface && !surface->isLoadedImage() &&
        g_Fodder->mPhase_In_Progress && !g_Fodder->mPhase_Paused && !g_Fodder->mPhase_ShowMapOverview &&
        !g_Fodder->mInterruptCallback && !surface->isPaletteAdjusting() && !g_Fodder->mParams->mDemoRecord &&
        window.scene==1 && window.fit && window.transform && window.alternate && !window.mouseLocked;
    if(!eligible || mMissionNativeInputRequested.exchange(false)){ResetMissionVisual();return false;}
    if(MissionHDRendererRejection(mRenderer)){ResetMissionVisual();return false;}
    try {
        auto frame=surface->SealRecordedMission(g_Fodder->mSurfaceFinal);
        if(!frame){ResetMissionVisual();return false;}
        const auto scope=openfodder::VisualScopeFor(*frame);
        auto gate=surface->MissionVisualGate();const auto live=gate?gate->snapshot():nullptr;
        if(!live || !openfodder::SameVisualScopeExtent(scope,*live) || scope.interval!=live->interval ||
           openfodder::VisualStampKey(scope.stamp)!=openfodder::VisualStampKey(live->stamp)){
            ResetMissionVisual();return false;
        }
        auto hd=PrepareMissionHD(surface,frame);
        if(hd.rejection){
            // Black startup/fade images have no temporal HD pair; they are not
            // corrupt resources and must not permanently disable the mode.
            if(std::strcmp(hd.rejection,"black-palette")==0 || std::strcmp(hd.rejection,"palette-transition")==0){
                ResetMissionVisual();return false;
            }
            std::fprintf(stderr,"SCR60_REJECT: HD preparation %s; complete classic recovery\n",hd.rejection);
            mMissionVisualFailed=true;ResetMissionVisual();return false;
        }
        if(!hd.ordered || !hd.density || hd.paletteTransition){ResetMissionVisual();return false;}
        if(hd.missing)throw std::invalid_argument("visual native resource not qualified");
        const auto registry=MissionOrderedRegistry(std::getenv("OPENFODDER_SOLDIER_ORDERED_MANIFEST"));
        uint64_t epoch;{std::lock_guard<std::mutex> lock(mScreenTransformMutex);epoch=mScreenEpoch;}
        if(!mMissionVisualRuntime || mMissionVisualRuntime->epoch!=epoch ||
           mMissionVisualRuntime->parent.stamp.scene!=scope.stamp.scene){
            ResetMissionVisual();mMissionVisualRuntime=std::make_shared<MissionVisualRuntime>();
            mMissionVisualRuntime->epoch=epoch;
        }
        auto& r=*mMissionVisualRuntime;r.ready=false;++r.observed;r.parent=scope;
        r.timeline.observe(frame);
        const auto pair=r.timeline.endpoints();
        for(auto it=r.endpoints.begin();it!=r.endpoints.end();){
            bool keep=false;for(const auto& endpoint:pair)if(endpoint && endpoint->temporal->stamp.producer==it->first)keep=true;
            if(!keep)it=r.endpoints.erase(it);else ++it;
        }
        const auto plan=r.timeline.at(VisualNow());
        const auto bounds=r.timeline.cameraBounds();
        if(plan.ready && (bounds[1]<bounds[0] || bounds[3]<bounds[2] ||
            int64_t(bounds[1]-bounds[0]+1)*(bounds[3]-bounds[2]+1)>4096))
            throw openfodder::TemporalUnavailable("visual-camera-band-too-wide");
        for(const auto& endpoint:pair){
            if(!endpoint)continue;const auto producer=endpoint->temporal->stamp.producer;
            if(!r.endpoints.count(producer)){
                VisualEndpointArt art;art.roster=g_Fodder->CaptureMissionVisualRoster();art.density=hd.density;
                if(hd.terrainEnabled){if(!hd.terrainMapValid || !hd.terrain.pixels)throw std::invalid_argument("visual terrain not qualified");art.terrain=hd.terrain;}
                r.endpoints.emplace(producer,std::move(art));
            }
            if(!plan.ready)continue;
            auto& art=r.endpoints.at(producer);
            // Prepare a real visible crop in the retained camera band. Complete
            // resource/table signatures are still validated by the registry.
            for(const auto& raw:endpoint->temporal->sprites){
                if(raw.destination!=endpoint->classic.destination)continue;
                const auto key=VisualAssetKey(raw.prepared,scope.colors);
                if(art.assets.count(key))continue;
                bool resolved=false;
                for(int y=bounds[2];y<=bounds[3] && !resolved;++y)for(int x=bounds[0];x<=bounds[1];++x){
                    const auto prepared=openfodder::ProjectMissionVisualSprite(*endpoint,raw,x,y);
                    if(!prepared.draw.visible)continue;
                    auto asset=registry->resolve(prepared,openfodder::SoldierVariantKey(prepared,scope.colors),
                        hd.density,hd.hybrid,endpoint->classic.width,endpoint->classic.width*endpoint->classic.height,
                        endpoint->orders.classicEnemies);
                    art.assets.emplace(key,std::move(asset));resolved=true;break;
                }
            }
        }
        if(!plan.ready){r.deadline.due(VisualNow());return false;}
        // Observe proves full native/endpoint scope compatibility before the
        // transient frame disappears. Scope permission keeps the original IDs.
        if(!openfodder::SameVisualScope(*plan.second,*frame))throw std::invalid_argument("visual native lineage");
        r.parent=scope;r.gate=std::move(gate);r.window=window;
        r.native=frame->classic;r.nativeTextureDirty=true;r.screen=openfodder::CaptureMissionVisualScreen(*frame);
        r.nativeRoster=g_Fodder->CaptureMissionVisualRoster();
        r.unitTesting=g_Fodder->mStartParams->mUnitTesting;
        r.testRepeats=cSurface::MissionPresentationRepeats(r.unitTesting);r.ready=true;
        // frame, hd.frame and plan aliases are released by scope exit BEFORE
        // caller unlocks. Only timeline endpoints survive; never the transient C.
        return true;
    }catch(const openfodder::TemporalUnavailable&){ResetMissionVisual();return false;}
     catch(const std::exception& e){
        std::fprintf(stderr,"SCR60_REJECT: preparation %s; complete classic recovery\n",e.what());
        mMissionVisualFailed=true;ResetMissionVisual();return false;
    }
}

void cWindow::PresentMissionVisual(bool extra){
    auto runtime=mMissionVisualRuntime;
    if(!runtime || !runtime->ready || mMissionNativeInputRequested.load())return;
    auto& r=*runtime;
    if(r.unitTesting && !r.stressPass){
        if(extra)return;
        r.stressPass=true;
        for(int n=0;n<r.testRepeats && mMissionVisualRuntime==runtime;++n)PresentMissionVisual(false);
        r.stressPass=false;return;
    }
    const auto now=VisualNow();
    if(!r.stressPass && !r.deadline.due(now))return;
    uint64_t epoch;{std::lock_guard<std::mutex> lock(mScreenTransformMutex);epoch=mScreenEpoch;}
    const auto plan=r.timeline.at(now);
    const auto permit=openfodder::PrepareMissionVisualPermitForScope(plan,r.parent,epoch,now);
    if(!permit.valid || !r.gate || !openfodder::MissionVisualPermitCurrent(permit,r.gate->snapshot(),epoch,now))return;
    int ww=0,wh=0,pw=0,ph=0;
    if(!SDL_GetWindowSize(mWindow,&ww,&wh) || !SDL_GetRenderOutputSize(mRenderer,&pw,&ph)){
        mMissionVisualFailed=true;InvalidateScreenTransform();ResetMissionVisual();return;
    }
    const openfodder::ScreenRect crop{16,16,r.window.sourceWidth,r.window.sourceHeight};
    const auto fit=openfodder::ScreenTransform::FitSource(pw,ph,crop);
    const SDL_FRect dst{float(fit.x),float(fit.y),float(fit.w),float(fit.h)},src{16,16,float(crop.w),float(crop.h)};
    auto transform=openfodder::ScreenTransform::FromDraw(ww,wh,pw,ph,crop,{dst.x,dst.y,dst.w,dst.h});
    if(!transform.valid)return;
    bool failed=false,visual=false;
    openfodder::MissionVisualInput input;input.screen=transform;input.scene=r.parent.stamp.scene;
    input.epoch=epoch;input.inputScene=1;input.expiresNs=permit.expiresNs;
    try {
        if(r.nativeTextureDirty && !r.nativeTexture.upload(mRenderer,r.native))
            throw std::runtime_error("visual native recovery texture");
        r.nativeTextureDirty=false;
        const auto& base=plan.alpha>=1?plan.second:plan.first;
        const auto& stamp=base->temporal->stamp;const auto& art=r.endpoints.at(stamp.producer);
        const auto motion=openfodder::PrepareMissionVisualMotion(*base,*plan.second,
            int(std::floor(plan.mapX)),int(std::floor(plan.mapY)),plan.alpha,art.density,
            [&](const openfodder::PreparedSpriteDraw& command){
                const auto found=art.assets.find(VisualAssetKey(command,permit.parent.colors));
                return found!=art.assets.end() && found->second.decision==openfodder::SoldierArtDecision::Replace;
            });
        const std::function<std::pair<double,double>(const openfodder::PreparedSpriteDraw&)> displacement=
            [&](const openfodder::PreparedSpriteDraw& command){const auto found=motion.find(openfodder::MissionMotionKey(command));
                return found==motion.end()?std::pair<double,double>{0,0}:found->second;};
        auto image=openfodder::ComposeMissionVisualImage(*base,plan.mapX,plan.mapY,art.density,
            [&](const openfodder::PreparedSpriteDraw& command){
                const auto found=art.assets.find(VisualAssetKey(command,permit.parent.colors));
                if(found==art.assets.end() || found->second.decision==openfodder::SoldierArtDecision::Missing)
                    throw std::invalid_argument("visual-art-not-qualified");
                return found->second;
            },64u*1024u*1024u,art.terrain.pixels?&art.terrain:nullptr,&displacement);
        image.screen=r.screen;
        const auto* shaderOption=std::getenv("OPENFODDER_SCR60_SHADER");
        openfodder::MissionVisualDraw result;
        if(shaderOption && std::strcmp(shaderOption,"1")==0 && openfodder::MissionVisualShaderAvailable(mRenderer)){
            if(!mMissionVisualShader)mMissionVisualShader=std::make_shared<openfodder::MissionVisualShader>();
            result=openfodder::DrawMissionVisualShader(mRenderer,image,crop,dst,r.nativeTexture.value,src,
                permit,*r.gate,epoch,VisualNow,*mMissionVisualShader);
        }else{
            openfodder::RasterizeMissionVisualImageInto(image,crop,size_t(std::ceil(dst.w)),size_t(std::ceil(dst.h)),r.raster);
            result=openfodder::DrawMissionVisualSDL(mRenderer,r.raster,dst,r.nativeTexture.value,src,permit,*r.gate,epoch,VisualNow,&r.visualTexture);
        }
        if(result==openfodder::MissionVisualDraw::Skipped)return;
        if(result==openfodder::MissionVisualDraw::Failed)throw std::runtime_error("visual SDL recovery failed");
        visual=result==openfodder::MissionVisualDraw::Visual;failed=!visual;
        input.visual=true;input.roster=visual?art.roster:r.nativeRoster;
        if(visual){
            r.moved+=image.world.translated;
            for(auto& ally:input.roster.allies)if(ally.valid){
                const auto found=motion.find({ally.scene,ally.slot,ally.generation});
                if(found!=motion.end()){ally.x+=found->second.first;ally.y+=found->second.second;}
            }
        }
        const auto& camera=visual?stamp:r.parent.stamp;
        input.cameraX=openfodder::MissionVisualFixedInteger(camera.cameraX);
        input.cameraY=openfodder::MissionVisualFixedInteger(camera.cameraY);
        input.mapX=camera.mapX;input.mapY=camera.mapY;
        input.visualMapX=visual?plan.mapX:camera.mapX;input.visualMapY=visual?plan.mapY:camera.mapY;
    }catch(const openfodder::TemporalUnavailable&){
        ++r.unavailable;
        if(!r.nativeTexture.value || !openfodder::MissionVisualPermitCurrent(permit,r.gate->snapshot(),epoch,VisualNow()) ||
           !SDL_RenderClear(mRenderer) || !SDL_RenderTexture(mRenderer,r.nativeTexture.value,&src,&dst)){
            mMissionVisualFailed=true;InvalidateScreenTransform();ResetMissionVisual();return;
        }
        input.visual=true;input.roster=r.nativeRoster;
        input.cameraX=openfodder::MissionVisualFixedInteger(r.parent.stamp.cameraX);
        input.cameraY=openfodder::MissionVisualFixedInteger(r.parent.stamp.cameraY);
        input.mapX=r.parent.stamp.mapX;input.mapY=r.parent.stamp.mapY;
        input.visualMapX=input.mapX;input.visualMapY=input.mapY;
    }catch(const std::exception& e){
        ++r.failures;std::fprintf(stderr,"SCR60_REJECT: consumer %s; complete classic recovery\n",e.what());
        mMissionVisualFailed=true;InvalidateScreenTransform();ResetMissionVisual();return;
    }
    if(!openfodder::MissionVisualPermitCurrent(permit,r.gate->snapshot(),epoch,VisualNow()))return;
    std::shared_ptr<const openfodder::MissionVisualInput> pending;
    try{pending=std::make_shared<const openfodder::MissionVisualInput>(input);}
    catch(const std::bad_alloc&){mMissionVisualFailed=true;InvalidateScreenTransform();ResetMissionVisual();return;}
    {
        std::lock_guard<std::mutex> lock(mScreenTransformMutex);
        if(epoch!=mScreenEpoch)return;
        mPendingScreenTransform=transform;mPendingScreenClassic=false;mPendingScreenScene=1;
        mPendingMissionScene=r.parent.stamp.scene;mPendingMissionInput=std::move(pending);
    }
    FrameEnd();
    if(!mLastPresentOK || !mLastClearOK || !PresentedMissionInput()){++r.failures;
        mMissionVisualFailed=true;InvalidateScreenTransform();ResetMissionVisual();return;}
    ++r.published;if(visual)++r.visualPublished;if(extra)++r.extras;
    if(failed){++r.failures;mMissionVisualFailed=true;ResetMissionVisual();}
}

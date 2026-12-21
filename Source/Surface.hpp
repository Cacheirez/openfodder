/*
 *  Open Fodder
 *  ---------------
 *
 *  Copyright (C) 2008-2026 Open Fodder
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 3 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License along
 *  with this program; if not, write to the Free Software Foundation, Inc.,
 *  51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
 *
 */

#include "Utils/SurfaceDraw.hpp"
#include "Utils/SurfaceLayers.hpp"
#include "Utils/PausePresentation.hpp"
#include "Utils/MissionPresentation.hpp"
#include "Utils/MissionLayers.hpp"
#include "Utils/MissionFrame.hpp"
#include "Utils/MissionTemporal.hpp"
#include "Utils/MissionVisualPermit.hpp"
#include "Utils/SoldierArt.hpp"
#include <cstdlib>
#include <mutex>
#include <atomic>
#include <cstdio>

const size_t		 g_MaxColors = 0xFF;

class cPalette {
public:
	uint8 mRed;
	uint8 mGreen;
	uint8 mBlue;

	cPalette() { mRed = 0; mGreen = 0; mBlue = 0; }

	uint8 getPos( size_t i ) { if (i == 0) return mRed; if (i == 1) return mGreen; if (i == 2) return mBlue; return 0; }
	void setPos( size_t i, uint8 pval ) {
		if( i == 0 )
			mRed = pval;
		if( i == 1 )
			mGreen = pval;
		if( i == 2 )
			mBlue = pval;
	}
};


// Full indexed copy state. Save buffer and fade-adjusting flag are deliberately
// absent: classic copyFrom does not copy them.
struct IndexedSurfaceState {
    openfodder::IndexedLayer layer;
    std::array<cPalette, 255> current, next;
    std::array<uint32, 255> effective;
};

class cSurface {
protected:
    struct MissionAuditRecording {
        uint64_t interval = openfodder::NextPresentationSerial();
        std::mutex mutex;
        openfodder::MissionLayerSequence scene;
        std::shared_ptr<const openfodder::SoldierPose> pose;
        bool replacePose = false;
        bool soldierArt = false;
        std::shared_ptr<openfodder::MissionTemporalData> temporal;
        std::shared_ptr<const openfodder::MissionTemporalData> sealedTemporal;
        bool temporalAllocationFailed=false;
    };
    std::shared_ptr<MissionAuditRecording> mMissionAudit;
    std::shared_ptr<MissionAuditRecording> mSuspendedMissionAudit;
    std::shared_ptr<openfodder::MissionVisualGate> mMissionVisualGate;
    openfodder::PresentationDestinationId mPresentationDestination =
        std::make_shared<const openfodder::PresentationDestination>();
    bool PresentationDestinationMatches(const openfodder::PresentationDestinationId& identity,
        size_t width, size_t height, size_t stride, size_t count) const;
    bool            mIsLoadedImage;
	cPalette		mPalette[ g_MaxColors ];
	cPalette		mPaletteNew[ g_MaxColors ];

	uint32			mPaletteSDL[ g_MaxColors ]{};

	uint8*			mSurfaceBuffer;								// Loaded Image (uses palette indexs)
	uint8*			mSurfaceBufferSaved;
	size_t			mSurfaceBufferSize;

	SDL_Surface*	mSDLSurface;
	SDL_Texture*	mTexture;

	size_t			mWidth, mHeight;
	bool			mPaletteAdjusting;


	void			clearSDLSurface(uint32 pColor = 0);						// Clear the surface

	void			paletteSDLColorSet( size_t id, cPalette *pPalette  );	// Set a color in the palette
	

public:
    // Optional retained publication always keeps the classic producer oracle.
    static bool MissionPublicationEnabled() {
        const char* enabled = std::getenv("OPENFODDER_PRESENT_MISSION_LAYERS");
        return enabled && std::string(enabled) == "1";
    }
    static int MissionPresentationRepeats(bool unitTesting) {
        if (!unitTesting || !MissionPublicationEnabled()) return 1;
        const char* value = std::getenv("OPENFODDER_TEST_MISSION_PRESENTATIONS");
        if (!value) return 1;
        const std::string option(value);
        if(option=="irregular"){
            static std::atomic<uint64_t> position{0};
            static const int counts[]={0,5,1,0,1,5,5,0};
            return counts[position.fetch_add(1)%8];
        }
        if (option != "0" && option != "1" && option != "5")
            throw std::invalid_argument("mission presentation test count must be 0, 1, 5 or irregular");
        const int repeats = option[0] - '0';
        static std::atomic<bool> announced{false};
        if (!announced.exchange(true))
            std::fprintf(stderr, "MISSION_LAYER_SCHEDULE: %d presentations per mission call\n", repeats);
        return repeats;
    }
    bool MissionAuditActive() const { return bool(std::atomic_load(&mMissionAudit)); }
    std::shared_ptr<openfodder::MissionVisualGate> MissionVisualGate() const {
        return std::atomic_load(&mMissionVisualGate);
    }
    void InvalidateMissionVisualScope() {
        const auto gate=MissionVisualGate();if(gate)gate->invalidate();
    }
    void PublishMissionVisualScope(bool eligible) {
        const auto recording=std::atomic_load(&mMissionAudit);
        if(!openfodder::MissionVisualPresentationEnabled()||!eligible||!recording||
           !recording->temporal||!recording->temporal->hasTerrain||recording->temporalAllocationFailed||recording->temporal->unavailable||
           !mSDLSurface||mSDLSurface->w<=0||mSDLSurface->h<=0||mSDLSurface->pitch<=0||
           mSDLSurface->pitch%sizeof(uint32_t)!=0){InvalidateMissionVisualScope();return;}
        try {
            auto next=std::make_shared<openfodder::MissionVisualScope>();
            next->stamp=recording->temporal->stamp;next->interval=recording->interval;
            next->destination=mPresentationDestination;
            next->width=size_t(mSDLSurface->w);next->height=size_t(mSDLSurface->h);
            next->stride=size_t(mSDLSurface->pitch)/sizeof(uint32_t);
            std::copy(mPaletteSDL,mPaletteSDL+next->colors.size(),next->colors.begin());
            auto gate=MissionVisualGate();
            if(!gate){gate=std::make_shared<openfodder::MissionVisualGate>();std::atomic_store(&mMissionVisualGate,gate);}
            gate->publish(next);
        }catch(const std::bad_alloc&){recording->temporalAllocationFailed=true;InvalidateMissionVisualScope();}
    }
    void BeginMissionTemporal(const openfodder::MissionTemporalStamp& stamp) {
        if(!openfodder::MissionTemporalRetentionEnabled())return;
        const auto recording=std::atomic_load(&mMissionAudit);
        if(!recording)return;
        try {
            const auto lease=openfodder::TryTemporalCaptureLease();
            if(!lease)return; // Occupied by retained consumers: omit capture, never block simulation.
            auto input=std::make_shared<openfodder::MissionTemporalData>();
            input->lease=lease;
            input->stamp=stamp;input->interval=recording->interval;
            std::lock_guard<std::mutex> lock(recording->mutex);
            recording->temporal=std::move(input);
        } catch(const std::bad_alloc&) {recording->temporalAllocationFailed=true;}
    }
    void RecordTemporalTerrain(const std::vector<uint8_t>& map,size_t width,size_t height,
            int64_t offset,int rows,int columns,uint16_t rowOffset,uint16_t columnOffset) {
        const auto recording=std::atomic_load(&mMissionAudit);
        if(!recording || !recording->temporal)return;
        std::lock_guard<std::mutex> lock(recording->mutex);
        auto& t=*recording->temporal;
        if(t.hasTerrain){t.unavailable="multiple-terrain-producers";return;}
        // The current diagnostic fixture is bounded; do not raise loader budgets.
        if(width>4096 || height>4096 || map.size()>1024*1024){t.unavailable="temporal-map-budget";return;}
        if(!width || !height || map.size()<96 || width*height>(map.size()-96)/2){t.unavailable="temporal-map-bounds";return;}
        try {
            t.map=std::make_shared<const std::vector<uint8_t>>(map);
            t.mapWidth=width;t.mapHeight=height;t.mapOffset=offset;
            t.rows=rows;t.columns=columns;t.rowOffset=rowOffset;t.columnOffset=columnOffset;
            t.hasTerrain=true;
        } catch(const std::bad_alloc&) {t.unavailable="temporal-map-allocation";}
    }
    void RecordTemporalSprite(const openfodder::PreparedSpriteDraw& prepared) {
        const auto recording=std::atomic_load(&mMissionAudit);
        if(!recording || !recording->temporal)return;
        std::lock_guard<std::mutex> lock(recording->mutex);
        auto& t=*recording->temporal;
        if(!prepared.soldier.valid){t.unavailable="temporal-sprite-identity";return;}
        if(t.sprites.size()>=4096){t.unavailable="temporal-sprite-budget";return;}
        try {
            openfodder::MissionTemporalSprite item;
            item.beforeLayer=recording->scene.layers.size();item.prepared=prepared;
            item.destination=mPresentationDestination;
            item.nativeVisible=prepared.draw.visible;
            item.prepared.soldier.interval=recording->interval;
            item.prepared.soldier.geometry.source=nullptr;item.prepared.draw.source=nullptr;
            // Native metadata/owner must be read here, at the original producer point.
            if(openfodder::HybridMissionArtEnabled())
                item.prepared.nativeAmiga8=CaptureNativeAmiga8Frame(item.prepared,recording->scene.classicEnemies);
            t.sprites.push_back(std::move(item));
        } catch(const std::bad_alloc&) {t.unavailable="temporal-sprite-allocation";}
    }
    void RecordMissionLayer(openfodder::MissionLayer layer) {
        const auto recording = std::atomic_load(&mMissionAudit);
        if (!recording) return;
        layer.destination = mPresentationDestination;
        std::lock_guard<std::mutex> lock(recording->mutex);
        recording->scene.layers.push_back(std::move(layer));
    }
    void RecordMissionPixels(const openfodder::IndexedProducerDraw& pixels,
                             openfodder::MissionLayerRole role = openfodder::MissionLayerRole::Sprite) {
        if (!MissionAuditActive()) return;
        openfodder::MissionLayer layer; layer.role = role;
        layer.pixels = pixels; RecordMissionLayer(std::move(layer));
    }
    static bool ClassicEnemyExperimentEnabled();
    static openfodder::NativeAmiga8Frame CaptureNativeAmiga8Frame(
        const openfodder::PreparedSpriteDraw& prepared, bool classicEnemies);
    void RecordMissionSoldier(const openfodder::PreparedSpriteDraw& prepared) {
        const auto recording = std::atomic_load(&mMissionAudit);
        if (!recording) return;
        openfodder::MissionLayer layer;
        layer.destination = mPresentationDestination;
        layer.role = openfodder::MissionLayerRole::Sprite;
        layer.operation = openfodder::MissionLayerOperation::Soldier;
        layer.soldier = prepared;
        layer.soldier.soldier.interval = recording->interval;
        const auto& state = prepared.soldier;
        if (openfodder::HybridMissionArtEnabled() &&
            (openfodder::CF1PlayerCatalogEnabled() ||
             (state.geometry.format == openfodder::SpriteDrawFormat::Amiga8 &&
            (openfodder::IsNativeAmiga8AssociatedCandidate(state.type, state.sheet) ||
             openfodder::IsNativeAmiga8TransparentCandidate(state.type, state.sheet) ||
             (recording->scene.classicEnemies &&
              (openfodder::IsClassicEnemyExperimentDraw(state.type, state.sheet) ||
               openfodder::IsNativeAmiga8M1P2AssociatedDraw(state.type, state.sheet, state.frame, state.animation)))))))
            layer.soldier.nativeAmiga8 = CaptureNativeAmiga8Frame(prepared, recording->scene.classicEnemies);
        // No borrowed draw pointer is needed by the semantic consumer.
        layer.soldier.draw.source = nullptr;
        std::lock_guard<std::mutex> lock(recording->mutex);
        if (recording->replacePose) {
            if (recording->pose && recording->pose->origin.soldier.scene != prepared.soldier.scene)
                recording->pose.reset();
            if (!recording->pose)
                recording->pose = openfodder::CaptureOriginalSoldierPose(layer.soldier);
            layer.pose = recording->pose;
        }
        recording->scene.layers.push_back(std::move(layer));
    }
    void RecordMissionTerrain(const openfodder::TerrainDraw& terrain) {
        if (!MissionAuditActive()) return;
        openfodder::MissionLayer layer; layer.role = openfodder::MissionLayerRole::Terrain;
        layer.operation = openfodder::MissionLayerOperation::Terrain;
        layer.terrain = terrain; RecordMissionLayer(std::move(layer));
    }
    void RecordMissionSidebar(const openfodder::SidebarDraw& sidebar) {
        if (!MissionAuditActive()) return;
        openfodder::MissionLayer layer; layer.role = openfodder::MissionLayerRole::Sidebar;
        layer.operation = openfodder::MissionLayerOperation::Sidebar;
        layer.sidebar = sidebar; RecordMissionLayer(std::move(layer));
    }
    void RecordMissionSurface(openfodder::MissionLayerOperation operation, uint8 color = 0) {
        if (!MissionAuditActive()) return;
        openfodder::MissionLayer layer; layer.operation = operation; layer.clearIndex = color;
        RecordMissionLayer(std::move(layer));
    }
    void BeginMissionAudit(cSurface* other, bool eligible) {
        // Keep the last committed scope during an eligible IRQ's input/paint
        // transaction; replace it only at completion. Inactive modes invalidate.
        if(!eligible||isLoadedImage())InvalidateMissionVisualScope();
        const auto previous = std::atomic_load(&mMissionAudit);
        // Keep the already-owned producer interval for an opt-in frozen pause.
        // A new eligible producer iteration releases it before allocating again.
        if(eligible)std::atomic_store(&mSuspendedMissionAudit,std::shared_ptr<MissionAuditRecording>{});
        else if(previous && openfodder::CF1PlayerCatalogEnabled())std::atomic_store(&mSuspendedMissionAudit,previous);
        // Reset at every producer iteration, including zero presentations and pause.
        std::atomic_store(&mMissionAudit, std::shared_ptr<MissionAuditRecording>{});
        if (other && other != this)
            std::atomic_store(&other->mMissionAudit, std::shared_ptr<MissionAuditRecording>{});
        const char* enabled = std::getenv("OPENFODDER_AUDIT_MISSION_LAYERS");
        if (!eligible || isLoadedImage() ||
            (!MissionPublicationEnabled() && (!enabled || std::string(enabled) != "1"))) return;
        const auto recording = std::make_shared<MissionAuditRecording>();
        recording->scene.classicEnemies = openfodder::HybridMissionArtEnabled() && ClassicEnemyExperimentEnabled();
        const char* artOption = std::getenv("OPENFODDER_SOLDIER_ART");
        recording->soldierArt = artOption && std::string(artOption) == "1";
        const char* poseOption = std::getenv("OPENFODDER_REPLACE_SOLDIER_POSE");
        recording->replacePose = poseOption && std::string(poseOption) == "1";
        if (recording->replacePose && previous) {
            std::lock_guard<std::mutex> lock(previous->mutex);
            recording->pose = previous->pose;
        }
        auto attach = [&](cSurface* surface) {
            if (!surface || surface->isLoadedImage()) return;
            recording->scene.destinations.push_back({surface->CapturePresentation(),
                openfodder::CaptureLayer(surface->mSurfaceBufferSaved, surface->mSurfaceBufferSize,
                    surface->mWidth, surface->mHeight, surface->mWidth)});
        };
        attach(this);
        if (other != this) attach(other);
        std::atomic_store(&mMissionAudit, recording);
        if (other && other != this && !other->isLoadedImage())
            std::atomic_store(&other->mMissionAudit, recording);
    }
    openfodder::MissionLayerSequence VerifyMissionAudit(const cSurface* other,
        openfodder::PresentationTarget* publication = nullptr, bool frozenPause = false) const {
        auto recording = std::atomic_load(&mMissionAudit);
        if(!recording && frozenPause && openfodder::CF1PlayerCatalogEnabled())recording=std::atomic_load(&mSuspendedMissionAudit);
        if (!recording) return {};
        openfodder::MissionLayerSequence scene;
        {
            std::lock_guard<std::mutex> lock(recording->mutex);
            scene = recording->scene;
        }
        std::vector<const cSurface*> actual;
        for (auto& source : scene.destinations) {
            const cSurface* surface = source.initial.destination == mPresentationDestination ? this : other;
            if (!surface || source.initial.destination != surface->mPresentationDestination) {
                if(frozenPause)return {};
                throw std::runtime_error("mission audit: destination replaced during recording");
            }
            const auto current = surface->CaptureDraw();
            if (!current.indices || current.width != source.initial.indexed.width ||
                current.height != source.initial.indexed.height) {
                if(frozenPause)return {};
                throw std::runtime_error("mission audit: incompatible indexed destination");
            }
            // Palette is sampled at the real conversion point, after late fades.
            source.initial.indexed.colors = current.colors;
            actual.push_back(surface);
        }
        openfodder::MissionLayerComposition composed;
        try {
            composed = openfodder::ComposeMissionLayers(scene);
        } catch (const std::invalid_argument&) {
            if (!openfodder::HybridMissionArtEnabled()) throw;
            return {}; // Rejected retained data. The live classic surface is independent.
        } catch (const std::out_of_range&) {
            if (!openfodder::HybridMissionArtEnabled()) throw;
            return {};
        } catch (const std::bad_alloc&) {
            if (!openfodder::HybridMissionArtEnabled()) throw;
            return {};
        }
        for (size_t i = 0; i < actual.size(); ++i) {
            const auto* surface = actual[i];
            if (*composed.surfaces[i].indexed.indices != *surface->CaptureDraw().indices ||
                !std::equal(composed.saved[i].pixels->begin(), composed.saved[i].pixels->end(),
                            surface->mSurfaceBufferSaved)) {
                if(frozenPause)return {};
                throw std::runtime_error("mission audit: unrecorded or reordered indexed write");
            }
            const auto expected = openfodder::RasterizePresentationSurface(surface->CapturePresentation());
            auto replay = openfodder::RasterizePresentationSurface(composed.surfaces[i]);
            if (expected.destination != replay.destination || expected.width != replay.width ||
                expected.height != replay.height || expected.stride != replay.stride || expected.pixels != replay.pixels) {
                if(frozenPause)return {};
                throw std::runtime_error("mission audit: composed frame differs from classic frame");
            }
            // Publish precisely the pixels just checked, not a new classic capture.
            if (publication && surface == this) *publication = std::move(replay);
        }
        // Optional complete per-command trace, after independent classic audit.
        // Capture is NOT evidence that a modern asset was published.
        const char* coverage = std::getenv("OPENFODDER_SOLDIER_COVERAGE");
        if (coverage && std::string(coverage) == "1") {
            for (size_t order = 0; order < scene.layers.size(); ++order) {
                const auto& layer = scene.layers[order];
                if (layer.operation != openfodder::MissionLayerOperation::Soldier) continue;
                const auto& p = layer.soldier; const auto& s = p.soldier;
                std::fprintf(stderr, "SOLDIER_CAPTURE: scene=%llu interval=%llu order=%zu slot=%zu generation=%llu "
                    "tick=%d type=%d person=%d sheet=%d frame=%d animation=%d direction=%d face=%d "
                    "vehicle=%d destroy=%d format=%d segment=%u resource=%llu offset=%zu palette=%u "
                    "width=%u height=%u planes=%u skip=%d crop=%td x=%d y=%d columns=%d rows=%d\n",
                    (unsigned long long)s.scene, (unsigned long long)s.interval, order, s.slot,
                    (unsigned long long)s.generation, int(s.tick), int(s.type), int(s.personType),
                    int(s.sheet), int(s.frame), int(s.animation), int(s.direction), int(s.faceDirection),
                    int(s.inVehicle), int(s.pendingDestroy), int(p.draw.format), unsigned(s.segment),
                    (unsigned long long)p.resource.generation, p.resource.offset, unsigned(p.draw.palette),
                    unsigned(p.resource.layout.width), unsigned(p.resource.layout.height), unsigned(p.resource.layout.planes),
                    int(s.geometry.rowsToSkip), p.draw.sourceOffset, int(p.draw.x), int(p.draw.y), int(p.draw.columns), int(p.draw.rows));
            }
        }
        for (const auto& layer : scene.layers) {
            if (layer.operation != openfodder::MissionLayerOperation::Soldier) continue;
            static std::atomic<uint64_t> soldierScene{0};
            const auto identity = layer.soldier.soldier.scene;
            if (soldierScene.exchange(identity) != identity)
                std::fprintf(stderr, "SOLDIER_SEMANTIC: verified original resource in mission composition scene=%llu\n",
                    static_cast<unsigned long long>(identity));
            break;
        }
        if (recording->replacePose) {
            const auto substituted = openfodder::ComposeMissionLayers(scene, true);
            // This pilot uses original artwork: both paths MUST remain identical.
            // A defect is never disguised as a missing-asset fallback.
            for (size_t i = 0; i < actual.size(); ++i) {
                if (*substituted.surfaces[i].indexed.indices != *composed.surfaces[i].indexed.indices ||
                    *substituted.saved[i].pixels != *composed.saved[i].pixels)
                    throw std::runtime_error("soldier pose: replacement differs from original");
                auto replay = openfodder::RasterizePresentationSurface(substituted.surfaces[i]);
                if (replay.pixels != openfodder::RasterizePresentationSurface(composed.surfaces[i]).pixels)
                    throw std::runtime_error("soldier pose: replacement RGB differs from original");
                if (publication && actual[i] == this) *publication = std::move(replay);
            }
            if (substituted.poseReplacements) {
                for (const auto& layer : scene.layers) {
                    if (!layer.pose) continue;
                    static std::atomic<uint64_t> poseScene{0};
                    const auto identity = layer.pose->origin.soldier.scene;
                    if (poseScene.exchange(identity) != identity)
                        std::fprintf(stderr, "SOLDIER_POSE: verified replacement scene=%llu\n",
                            static_cast<unsigned long long>(identity));
                    break;
                }
            }
        }
        if (recording->soldierArt) {
            // Entire classic scene has already passed its unchanged oracle above.
            // Fade/unsupported composition falls back; art never modifies indices.
            bool nonBlack=false;
            for (const auto& source : scene.destinations)
                if (source.initial.destination==mPresentationDestination)
                    for (auto color : source.initial.indexed.colors) nonBlack |= (color & 0xFFFFFFu)!=0;
            const auto art=openfodder::ComposeSoldierArt(scene,mPresentationDestination,!mPaletteAdjusting && nonBlack);
            if (art.replaced) {
                if (publication) *publication=art.target;
                static std::atomic<uint64_t> artScene{0};
                if (artScene.exchange(art.scene)!=art.scene)
                    std::fprintf(stderr,"SOLDIER_ART: verified bounded RGBA replacement scene=%llu\n",static_cast<unsigned long long>(art.scene));
            }
        }
        static std::atomic<bool> announced{false};
        if (!announced.exchange(true))
            std::fprintf(stderr, "MISSION_LAYER_AUDIT: verified real producer interval\n");
        return scene;
    }
    openfodder::SealedMissionFrame SealRecordedMission(cSurface* other) {
        if (!MissionPublicationEnabled()) return {};
        const auto recording = std::atomic_load(&mMissionAudit);
        bool compatible = bool(recording);
        if (recording) {
            std::lock_guard<std::mutex> lock(recording->mutex);
            for (const auto& source : recording->scene.destinations) {
                const auto& initial = source.initial;
                const cSurface* surface = initial.destination == mPresentationDestination ? this : other;
                if (!surface || surface->isLoadedImage() || !initial.backing.pixels ||
                    !surface->PresentationDestinationMatches(initial.destination,
                        initial.backing.width, initial.backing.height, initial.backing.stride,
                        initial.backing.pixels->size()) ||
                    surface->mWidth != initial.indexed.width ||
                    surface->mHeight != initial.indexed.height)
                    compatible = false;
            }
        }
        if (!compatible) {
            // Discard both aliases before the classic fallback, including same-size replacement.
            BeginMissionAudit(other, false);
            static std::atomic<bool> announced{false};
            if (!announced.exchange(true))
                std::fprintf(stderr, "MISSION_LAYER_PRESENT: classic fallback (missing or incompatible interval)\n");
            return {};
        }
        try {
            auto frame = std::make_shared<openfodder::MissionFrame>();
            frame->orders = VerifyMissionAudit(other, &frame->classic);
            if (frame->orders.destinations.empty()) return {};
            frame->interval = recording->interval;
            frame->temporalAllocationFailed=recording->temporalAllocationFailed;
            if(recording->temporal || recording->sealedTemporal) {
                // Transfer the producer alias once. Repeated seals of the same
                // interval share the same immutable input, not another state.
                std::lock_guard<std::mutex> lock(recording->mutex);
                if(recording->temporal) {
                    recording->sealedTemporal=recording->temporal;
                    recording->temporal.reset();
                }
                frame->temporal=recording->sealedTemporal;
            }
            const char* temporalCheck=std::getenv("OPENFODDER_SCR60_VALIDATE");
            if(frame->temporal && temporalCheck && std::strcmp(temporalCheck,"1")==0) {
                const auto& stamp=frame->temporal->stamp;
                const auto native=openfodder::RasterizeTemporalMission(*frame,stamp.mapX,stamp.mapY);
                if(native.pixels!=frame->classic.pixels || native.destination!=frame->classic.destination ||
                   native.width!=frame->classic.width || native.height!=frame->classic.height || native.stride!=frame->classic.stride)
                    throw std::runtime_error("SCR60 retained native endpoint differs from producer");
                static std::atomic<bool> announced{false};
                if(!announced.exchange(true))std::fprintf(stderr,"SCR60_RETAIN_VALIDATE: native endpoint verified\n");
            }
            return frame;
        } catch (const std::bad_alloc&) {
            return {}; // Extra retained-input allocation failed; classic stays independent.
        }
    }
    bool MissionFrameCurrent(const openfodder::SealedMissionFrame& frame) const {
        if (!frame) return false;
        const auto recording = std::atomic_load(&mMissionAudit);
        const auto& target=frame->classic;
        return recording && recording->interval == frame->interval &&
            PresentationDestinationMatches(target.destination,target.width,target.height,
                target.stride,target.pixels.size());
    }
    bool ApplyRecordedMission(const openfodder::SealedMissionFrame& frame) {
        if (!MissionFrameCurrent(frame)) return false;
        if (!ApplyPresentation(frame->classic)) return false;
        static std::atomic<bool> announced{false};
        if (!announced.exchange(true))
            std::fprintf(stderr, "MISSION_LAYER_PRESENT: published verified orders\n");
        return true;
    }
    bool PresentRecordedMission(cSurface* other) {
        return ApplyRecordedMission(SealRecordedMission(other));
    }
    openfodder::PresentationSurface CapturePresentation() const;
    bool isLoadedImage() const { return mIsLoadedImage; }
    bool CommitPauseBacking(const openfodder::PausePresentation& scene);
    bool ApplyPresentation(const openfodder::PresentationTarget& target);
    openfodder::IndexedLayer CaptureIndexedLayer() const;
    openfodder::RGBLayer CaptureRGBLayer() const;
    IndexedSurfaceState CaptureIndexedState() const;
    openfodder::SurfaceDraw CaptureDraw(int16 pSkipX = 16, int16 pSkipY = 16) const;
	void			surfaceSetToPalette();
	void			surfaceSetToPaletteNew();
					cSurface( size_t pWidth, size_t pHeight );
					cSurface( const cDimension& pDimension );
					~cSurface();

	void			clearBuffer(size_t pColor = 0);

	void			draw(const int16 pSkipX = 16, const int16 pSkipY = 16);						// Draw image to SDL Surface
	void			copyFrom(const cSurface* pFrom);
	void            mergeFrom(const cSurface* pFrom);
    void            mergeSurfaceBuffer(const cSurface* pFrom);

	bool            LoadPng(const std::string &pFile);

	void			Save();
	void			Restore();

	void			palette_SetToBlack();
	bool			palette_FadeTowardNew();
	void			palette_SetFromNew();

	void			paletteSet( cPalette* pPalette, uint32 pColorID = 0, uint32 pColors = g_MaxColors, bool pUseNow = false );

	void			paletteNew_SetToBlack();
	void			paletteNew_SetDimmed(uint8 pScale);

	inline SDL_Surface* GetSurface() const { return mSDLSurface; }
	inline SDL_Texture* GetTexture() const { return mTexture; };
	inline uint8*		GetSurfaceBuffer() const { return mSurfaceBuffer; }
    void CopyEffectivePalette(uint32_t* colors) const;
	inline size_t		GetSurfaceBufferSize() const { return mSurfaceBufferSize; }

	inline size_t		GetWidth() const { return mWidth; }
	inline size_t		GetHeight() const { return mHeight; }

	inline bool			isPaletteAdjusting() const { return mPaletteAdjusting; }
    inline std::array<uint32_t,255> missionPaletteTarget() const {
        std::array<uint32_t,255> colors{};
        for(size_t i=0;i<colors.size();++i)colors[i]=0xff000000u |
            (uint32_t(mPaletteNew[i].mRed<<2)<<16) |
            (uint32_t(mPaletteNew[i].mGreen<<2)<<8) | uint32_t(mPaletteNew[i].mBlue<<2);
        return colors;
    }
    // The native fade keeps its adjusting flag for one call after the last
    // component reaches the target. Read completion without advancing it.
    inline bool paletteMatchesTarget() const {
        for (size_t i = 0; i < g_MaxColors; ++i)
            if (mPalette[i].mRed != mPaletteNew[i].mRed ||
                mPalette[i].mGreen != mPaletteNew[i].mGreen ||
                mPalette[i].mBlue != mPaletteNew[i].mBlue)
                return false;
        return true;
    }
    inline void         resetPaletteAdjusting() { mPaletteAdjusting = false; }
};

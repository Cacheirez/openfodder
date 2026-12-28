// SPDX-License-Identifier: GPL-3.0-or-later
// SCROLL.NUEVO.1: autonomous presentation experiment; no game code or assets.
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include "../../../Source/Utils/NativeCameraFeed.hpp"
#include "NativeSceneSDL.hpp"
#include "NativePlaySDL.hpp"
#include "ViewportFitSDL.hpp"
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#pragma comment(lib, "psapi.lib")
#endif

namespace {
constexpr int terrainSize = 2048;
constexpr double viewW = 640, viewH = 450, speed = 96, leg = 8;
constexpr Uint64 period = 1000000000ULL / 60;
struct Sample { double interval, work, distance; int axis, w, h; bool hd=false; };
double percentile(std::vector<double> v, double q) {
    if (v.empty()) return 0;
    std::sort(v.begin(), v.end());
    return v[static_cast<size_t>(std::ceil(q * v.size())) - 1];
}
void check(bool ok) { if (!ok) throw SDL_GetError(); }

SDL_Texture* terrain(SDL_Renderer* renderer) {
    // Synthetic fixture, generated once. No game RNG or commercial resources.
    std::vector<Uint32> pixels(terrainSize * terrainSize);
    for (int y = 0; y < terrainSize; ++y) for (int x = 0; x < terrainSize; ++x) {
        const Uint32 hash = (Uint32(x) * 73856093u) ^ (Uint32(y) * 19349663u);
        const int n = int((hash ^ (hash >> 13)) % 15) - 7;
        const double road = 920 + 120 * std::sin(y / 180.0);
        const double river = 1420 + 100 * std::sin(x / 220.0);
        int r = 65 + n, g = 100 + n, b = 48 + n;
        if (((x / 128) + (y / 128)) % 2) { r += 8; g += 6; }
        if (std::abs(x - road) < 34) { r = 159 + n; g = 139 + n; b = 98 + n; }
        if (std::abs(y - river) < 43) { r = 42 + n; g = 103 + n; b = 133 + n; }
        // Stones, tufts and survey markers make subpixel motion easy to judge.
        if (hash % 109 == 0) { r += 40; g += 33; b += 27; }
        if ((x % 128 < 2 && y % 128 < 17) || (y % 128 < 2 && x % 128 < 17))
            { r = 204; g = 191; b = 132; }
        pixels[y * terrainSize + x] = 0xff000000u | (Uint32(r) << 16) | (Uint32(g) << 8) | Uint32(b);
    }
    SDL_Texture* texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888,
                                             SDL_TEXTUREACCESS_STATIC, terrainSize, terrainSize);
    check(texture != nullptr);
    if (!SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_LINEAR) ||
        !SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_NONE) ||
        !SDL_UpdateTexture(texture, nullptr, pixels.data(), terrainSize * 4)) {
        SDL_DestroyTexture(texture); throw SDL_GetError();
    }
    return texture; // CPU pixels released; no further uploads during the loop.
}

void report(const std::vector<Sample>& samples, size_t dropped, const char* renderer, int vsync, bool scene,bool art=false) {
    std::printf("\nIntervalos entre retornos de SDL_RenderPresent; NO medicion de scanout.\n");
    std::printf("renderer=%s vsync=%d %s muestras=%zu descartadas_por_limite=%zu\n",
                renderer, vsync, scene?"terreno=cache_GPU_mutable":"textura=16_MiB uploads_terreno=1", samples.size(), dropped);
    std::vector<Sample> groups;
    for (const auto& s : samples) {
        if (std::none_of(groups.begin(), groups.end(), [&](const Sample& g) {
            return s.axis == g.axis && s.w == g.w && s.h == g.h && s.hd == g.hd;
        })) groups.push_back(s);
    }
    for (const auto& group : groups) {
        const int axis = group.axis;
        std::vector<double> intervals, work, distances;
        int w = 0, h = 0, gaps33 = 0, gaps50 = 0;
        for (const auto& s : samples) if (s.axis == axis && s.w == group.w && s.h == group.h && s.hd == group.hd) {
            intervals.push_back(s.interval); work.push_back(s.work); distances.push_back(s.distance);
            gaps33 += s.interval > 33.333; gaps50 += s.interval > 50; w = s.w; h = s.h;
        }
        if(art)std::printf("%s ",group.hd?"B-HD":"A-clasico");
        std::printf("%s salida_ultima=%dx%d n=%zu intervalo_ms p50=%.3f p95=%.3f p99=%.3f >33ms=%d >50ms=%d trabajo_p95_ms=%.3f paso_mundo_p50/p95=%.3f/%.3f\n",
                    axis == 0 ? "H" : axis == 1 ? "V" : "D", w, h, intervals.size(),
                    percentile(intervals, .50), percentile(intervals, .95), percentile(intervals, .99),
                    gaps33, gaps50, percentile(work, .95), percentile(distances, .50), percentile(distances, .95));
    }
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS memory{}; memory.cb = sizeof(memory);
    if (GetProcessMemoryInfo(GetCurrentProcess(), &memory, sizeof(memory)))
        std::printf("pico_working_set_MiB=%.2f\n", memory.PeakWorkingSetSize / 1048576.0);
#endif
}
} // namespace

int main(int argc, char** argv) {
    int width = 1280, height = 900;
    double seconds = 0;
    bool fullscreen = true, forcePacing = false;
    const char* screenshot = nullptr;
    const char* cameraId = nullptr;
    const char* sceneId = nullptr;
    const char* playerArt = nullptr;
    bool enemyType5=false;
    bool continuousSession=false;
    bool retailSession=false;
    bool bloodEffects=false,fullWorldInput=false;
    const char* playId = nullptr;
    bool verifyScene = false, observerPreview = false, widePlay = false, fitViewport = false, wide = true;
    bool fitShown=false;
    uint64_t fitWorldFrames=0,fitUiFrames=0,fitWaitingFrames=0,fitCoverageFailures=0;
    uint64_t fitCameraResync=0;
    double fitShift=40;
    uint32_t pilotScene = 0;
    uint32_t pendingScene=0;
    uint64_t sessionChanges=0,sessionLastPresent=0,sessionMaxGap=0,sessionPresentations=0;
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "--window")) fullscreen = false;
        else if (!std::strcmp(argv[i], "--no-vsync")) forcePacing = true;
        else if (!std::strcmp(argv[i], "--size") && i + 2 < argc) {
            width = std::atoi(argv[++i]); height = std::atoi(argv[++i]);
        } else if (!std::strcmp(argv[i], "--seconds") && i + 1 < argc) seconds = std::atof(argv[++i]);
        else if (!std::strcmp(argv[i], "--screenshot") && i + 1 < argc) screenshot = argv[++i];
        else if (!std::strcmp(argv[i], "--camera-feed") && i + 1 < argc) cameraId = argv[++i];
        else if (!std::strcmp(argv[i], "--scene-feed") && i + 1 < argc) sceneId = argv[++i];
        else if (!std::strcmp(argv[i], "--player-art") && i + 1 < argc) playerArt = argv[++i];
        else if (!std::strcmp(argv[i], "--enemy-type5")) enemyType5=true;
        else if (!std::strcmp(argv[i], "--session")) continuousSession=true;
        else if (!std::strcmp(argv[i], "--wide-input")) fullWorldInput=true;
        else if (!std::strcmp(argv[i], "--blood-art")) bloodEffects=true;
        else if (!std::strcmp(argv[i], "--retail-session")) {continuousSession=true;retailSession=true;}
        else if (!std::strcmp(argv[i], "--play-feed") && i + 1 < argc) playId = argv[++i];
        else if (!std::strcmp(argv[i], "--verify-scene-gpu")) verifyScene = true;
        else if (!std::strcmp(argv[i], "--wide-preview")) observerPreview = true;
        else if (!std::strcmp(argv[i], "--wide-play")) widePlay = true;
        else if (!std::strcmp(argv[i], "--wide-fit")) {widePlay=true;fitViewport=true;}
        else { std::fprintf(stderr, "Uso: scroll_nuevo [--window] [--size W H] [--seconds N] [--screenshot PNG] [--no-vsync]\n"); return 2; }
    }
    if (width < 640 || height < 450 || width > 7680 || height > 4320 || seconds < 0) return 2;
    if((observerPreview || widePlay) && (!cameraId || !sceneId || !playId))return 2;
    if(playerArt && !fitViewport)return 2;
    if(enemyType5 && !playerArt)return 2;
    if(bloodEffects && !playerArt)return 2;
    if(continuousSession && !fitViewport)return 2;
    if(fullWorldInput && !fitViewport)return 2;
    if(observerPreview && widePlay)return 2;
    SDL_Window* window = nullptr; SDL_Renderer* renderer = nullptr; SDL_Texture* texture = nullptr;
    int result = 0;
    try {
        check(SDL_Init(SDL_INIT_VIDEO));
        window = SDL_CreateWindow(fitViewport ? "OpenFodder - VIEWPORT.16_9.3 - encuadre completo M2P1" : widePlay ? "OpenFodder - VIEWPORT.16_9.2 - jugar CD32 M2P1" : observerPreview ? "OpenFodder - B 16:9 SOLO VER - TAB A/B - controles en A" : playId ? "OpenFodder - SCROLL.NUEVO.4 - jugar CD32 M2P1" : sceneId ? "OpenFodder - SCROLL.NUEVO.3 - escena CD32" : cameraId ? "OpenFodder - SCROLL.NUEVO.2 - camara original" : "OpenFodder - SCROLL.NUEVO.1 - prototipo independiente", width, height,
                                  SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | (fitViewport?SDL_WINDOW_HIDDEN:0));
        check(window != nullptr);
        if (cameraId && !fullscreen) check(SDL_SetWindowPosition(window, observerPreview?1408:playId?64:0, playId?64:0));
        if (fullscreen) check(SDL_SetWindowFullscreen(window, true));
        renderer = SDL_CreateRenderer(window, nullptr); check(renderer != nullptr);
        const char* name = SDL_GetRendererName(renderer);
        if (!name || !std::strcmp(name, "software")) throw "Se necesita un renderer GPU; no se acepta software silenciosamente.";
        int vsync = 0;
        const bool sync = !forcePacing && SDL_SetRenderVSync(renderer, 1) &&
                          SDL_GetRenderVSync(renderer, &vsync) && vsync == 1;
        if (!sync) { check(SDL_SetRenderVSync(renderer, 0)); vsync = 0; }
        std::printf("%s SDL %d renderer=%s pacing=%s\n", fitViewport ? "VIEWPORT.16_9.3" : widePlay ? "VIEWPORT.16_9.2" : observerPreview ? "VIEWPORT.16_9.1 SOLO VER" : playId ? "SCROLL.NUEVO.4" : sceneId ? "SCROLL.NUEVO.3" : cameraId ? "SCROLL.NUEVO.2" : "SCROLL.NUEVO.1", SDL_GetVersion(), name,
                    sync ? "VSync confirmado por SDL (sin segundo limitador)" : "reloj monotono 60 Hz (VSync desactivado)");
        if(!sceneId)texture = terrain(renderer);
        std::unique_ptr<NativeSceneSDL> scene;
        if(sceneId)scene.reset(new NativeSceneSDL(renderer,sceneId,verifyScene,observerPreview,retailSession?false:widePlay,playerArt,enemyType5,bloodEffects));
        if(playerArt)SDL_SetWindowTitle(window,enemyType5?"OpenFodder - M2P1 - B protagonistas y enemigos tipo 5 HD - TAB A/B":"OpenFodder - ARTE.SDL3.M2P1 - B protagonistas HD - TAB A/B");
        if(continuousSession)SDL_SetWindowTitle(window,"OpenFodder - SESION.CD32.1 - M2P1 / M2P2");
        if(retailSession)SDL_SetWindowTitle(window,"OpenFodder - CD32 original - inicio y sesion");
        std::unique_ptr<NativePlaySDL> play;
        if(playId){if(!scene)throw "El juego requiere el canal de escena.";play.reset(new NativePlaySDL(renderer,window,playId,observerPreview,widePlay,fitViewport,fullWorldInput));}
        openfodder::NativeCameraFeed feed(cameraId, !observerPreview);
        if (cameraId && !feed.valid()) throw "No se pudo crear el intercambio de camara original.";
        if (cameraId) std::printf("CAMERA_FEED_READY\n");
        const SDL_DisplayMode* display = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(window));
        if (display) std::printf("pantalla=%dx%d refresh=%.3f Hz\n", display->w, display->h, display->refresh_rate);
        std::printf("%s\n", observerPreview ? "SOLO VER | controles en A | TAB encuadre clasico/16:9 | F11 | Esc cierra solo B" : playId ? "Entrada en visor | P pausa | espacio arma | F11 | Ctrl+Q salir" : cameraId ? "Entrada en ventana clasica | ESPACIO pausa solo visor | F11 ventana | ESC salir" : "TAB recorrido H/V/D | 1/2/3 eje fijo | flechas/WASD manual | R reiniciar | ESPACIO pausa | F11 ventana | ESC salir");
        std::fflush(stdout);

        std::vector<Sample> samples; samples.reserve(32768); size_t dropped = 0;
        std::vector<double> cameraAge, cameraPeriod; cameraAge.reserve(32768); cameraPeriod.reserve(32768);
        openfodder::NativeCameraBatch batch;
        uint64_t previousPublished = 0, interpolated = 0, liveFrames = 0;
        uint32_t firstLogic = 0, lastLogic = 0;
        int64_t minNativeX = INT64_MAX, maxNativeX = INT64_MIN, minNativeY = INT64_MAX, maxNativeY = INT64_MIN;
        double nativeW = viewW, nativeH = viewH;
        bool nativeActive = false;
        double x = 300, y = 300, elapsed = 0;
        bool running = true, paused = false, manual = false, focused = true;
        int selected = -1, previousAxis = -1;
        Uint64 start = SDL_GetTicksNS(), last = start, presented = 0, eligible = start + 1000000000ULL;
        Uint64 deadline = start;
        while (running) {
            const Uint64 begin = SDL_GetTicksNS();
            const double dt = (begin - last) / 1e9; last = begin;
            bool transition = false;
            SDL_Event event;
            while (SDL_PollEvent(&event)) {
                if(play && !observerPreview && !(playerArt &&
                   (event.type==SDL_EVENT_KEY_DOWN || event.type==SDL_EVENT_KEY_UP) && event.key.scancode==SDL_SCANCODE_TAB))play->event(event);
                if (event.type == SDL_EVENT_QUIT) running = false;
                if (event.type == SDL_EVENT_RENDER_DEVICE_RESET || event.type == SDL_EVENT_RENDER_TARGETS_RESET)
                    throw "El dispositivo GPU se ha reiniciado. Cierra y vuelve a abrir el prototipo.";
                if (event.type == SDL_EVENT_WINDOW_FOCUS_LOST || event.type == SDL_EVENT_WINDOW_MINIMIZED) { focused = false; transition = true; }
                if (event.type == SDL_EVENT_WINDOW_FOCUS_GAINED || event.type == SDL_EVENT_WINDOW_RESTORED) { focused = true; transition = true; }
                if (event.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED || event.type == SDL_EVENT_WINDOW_DISPLAY_CHANGED) transition = true;
                if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat) {
                    const auto key = event.key.scancode;
                    if (key == SDL_SCANCODE_ESCAPE && (!play || observerPreview)) running = false;
                    if (key == SDL_SCANCODE_TAB && observerPreview) {wide=!wide;transition=true;}
                    if (key == SDL_SCANCODE_TAB && playerArt && scene) {
                        const bool hd=scene->togglePlayers();
                        SDL_SetWindowTitle(window,continuousSession?(hd?"OpenFodder - SESION.CD32.1 - B moderno":"OpenFodder - SESION.CD32.1 - A clasico"):
                            hd?(enemyType5?"OpenFodder - M2P1 - B protagonistas y enemigos tipo 5 HD - TAB A/B":"OpenFodder - ARTE.SDL3.M2P1 - B protagonistas HD - TAB A/B"):"OpenFodder - ARTE.SDL3.M2P1 - A clasico - TAB A/B");
                        std::printf("PLAYER_AB: %s\n",hd?"B-HD":"A-clasico");transition=true;
                    }
                    if (key == SDL_SCANCODE_Q && (event.key.mod & SDL_KMOD_CTRL))running=false;
                    if (key == SDL_SCANCODE_SPACE && !play) { paused = !paused; transition = true; }
                    if (key == SDL_SCANCODE_F11) { fullscreen = !fullscreen; check(SDL_SetWindowFullscreen(window, fullscreen)); transition = true; }
                    if (!cameraId && (key == SDL_SCANCODE_R || key == SDL_SCANCODE_TAB ||
                        (key >= SDL_SCANCODE_1 && key <= SDL_SCANCODE_3))) {
                        selected = key >= SDL_SCANCODE_1 && key <= SDL_SCANCODE_3 ? int(key - SDL_SCANCODE_1) : -1;
                        elapsed = 0; x = y = 300; manual = false; transition = true;
                    }
                }
            }
            if (!running) {if(play)play->quit();break;}
            const bool* keys = SDL_GetKeyboardState(nullptr);
            double dx = int(keys[SDL_SCANCODE_RIGHT] || keys[SDL_SCANCODE_D]) - int(keys[SDL_SCANCODE_LEFT] || keys[SDL_SCANCODE_A]);
            double dy = int(keys[SDL_SCANCODE_DOWN] || keys[SDL_SCANCODE_S]) - int(keys[SDL_SCANCODE_UP] || keys[SDL_SCANCODE_W]);
            if (!cameraId && (dx || dy) && !manual) { manual = true; transition = true; }
            if (transition || dt > .100) { eligible = begin + 500000000ULL; presented = 0; deadline = begin; }
            const double oldX = x, oldY = y;
            if(scene)scene->consume();
            if(play)play->consume(scene->header().serial);
            if(play && retailSession)play->compact(scene->header().version==2 && scene->header().width==352);
            if((observerPreview || widePlay) && scene->header().camera.active){
                const auto& h=scene->header();
                if(continuousSession && h.camera.scene!=131073 && h.camera.scene!=131074 && !(retailSession && h.camera.scene==65537)){
                    std::puts("SESION.CD32.1: fin de la pareja M2P1/M2P2.");play->quit();break;
                }
                if(!pilotScene)pilotScene=h.camera.scene;
                if(h.camera.scene!=pilotScene){
                    if(!continuousSession){std::puts("VIEWPORT: fin de la escena piloto.");if(widePlay)play->quit();break;}
                    play->invalidate();pilotScene=h.camera.scene;pendingScene=0;++sessionChanges;
                    eligible=begin+500000000ULL;presented=0;
                }
                const bool compact=retailSession && h.version==2 && h.width==352;
                if((!compact && (h.width!=(fitViewport?openfodder::NativeSceneWideWidth:352u) || h.version!=(fitViewport?3u:2u))) || h.camera.width!=272 || h.camera.height!=225)throw "La vista piloto requiere su canal CD32 compatible.";
            }
            int axis = previousAxis < 0 ? 0 : previousAxis;
            bool moving = false;
            if (cameraId) {
                feed.read(batch); // Snapshot copy only; never hold the IPC mutex during draw/VSync.
                const uint64_t now = openfodder::NativeCameraFeed::nowNs();
                const auto camera = openfodder::SampleNativeCamera(batch, now);
                if(nativeActive!=camera.active)eligible=begin+500000000ULL;
                nativeActive = camera.active;
                if (camera.active && !paused) {
                    x = camera.x; y = camera.y; nativeW = camera.width; nativeH = camera.height;
                    axis = x != oldX && y != oldY ? 2 : y != oldY ? 1 : 0;
                    moving = x != oldX || y != oldY;
                    ++liveFrames; interpolated += camera.interpolated;
                    const auto& newest = batch.samples[batch.count - 1];
                    if (cameraAge.size() < cameraAge.capacity() && now >= newest.ns && now-newest.ns<=100000000) cameraAge.push_back((now - newest.ns) / 1e6);
                    if (batch.published != previousPublished) {
                        if (batch.count < 2 || !openfodder::CameraContinuous(batch.samples[batch.count - 2], newest))
                            eligible = begin + 500000000ULL;
                        if (!previousPublished) firstLogic = newest.logic;
                        lastLogic = newest.logic;
                        minNativeX = (std::min)(minNativeX, int64_t(newest.x16)); maxNativeX = (std::max)(maxNativeX, int64_t(newest.x16));
                        minNativeY = (std::min)(minNativeY, int64_t(newest.y16)); maxNativeY = (std::max)(maxNativeY, int64_t(newest.y16));
                        if (batch.count > 1 && cameraPeriod.size() < cameraPeriod.capacity()) {
                            const auto& prev = batch.samples[batch.count - 2];
                            if (openfodder::CameraContinuous(prev, newest)) cameraPeriod.push_back((newest.ns - prev.ns) / 1e6);
                        }
                        previousPublished = batch.published;
                    }
                }
            } else if (focused && !paused && !transition && dt <= .100) {
                if (manual) {
                    const double length = std::hypot(dx, dy);
                    if (length) { dx /= length; dy /= length; moving = true; }
                    axis = dx && dy ? 2 : dy ? 1 : 0;
                    x = std::clamp(x + dx * speed * dt, 0.0, terrainSize - viewW);
                    y = std::clamp(y + dy * speed * dt, 0.0, terrainSize - viewH);
                    moving = x != oldX || y != oldY;
                } else {
                    elapsed += dt;
                    const double t = std::fmod(elapsed, selected < 0 ? 6 * leg : 2 * leg);
                    axis = selected < 0 ? int(t / (2 * leg)) : selected;
                    const double local = std::fmod(t, 2 * leg);
                    const double distance = speed * (local <= leg ? local : 2 * leg - local);
                    x = 300 + (axis != 1 ? distance * (axis == 2 ? std::sqrt(.5) : 1) : 0);
                    y = 300 + (axis != 0 ? distance * (axis == 2 ? std::sqrt(.5) : 1) : 0);
                    moving = true;
                    if (int(elapsed / leg) != int((elapsed - dt) / leg)) eligible = begin + 500000000ULL;
                }
            }
            if (axis != previousAxis) { if (!cameraId) eligible = begin + 500000000ULL; previousAxis = axis; }
            int outW = 0, outH = 0; check(SDL_GetRenderOutputSize(renderer, &outW, &outH));
            if (outW <= 0 || outH <= 0 || (!focused && !cameraId)) { SDL_Delay(20); presented = 0; deadline = SDL_GetTicksNS(); continue; }
            const double logicalW=(observerPreview || widePlay)?(wide?400:320):play?play->width():nativeW,logicalH=(observerPreview || widePlay)?225:play?play->height():nativeH;
            const float scale = float(std::min(outW / logicalW, outH / logicalH));
            SDL_Rect viewport{int((outW - logicalW * scale) / 2), int((outH - logicalH * scale) / 2),
                              int(logicalW * scale), int(logicalH * scale)};
            check(SDL_SetRenderDrawColor(renderer, retailSession?0:12, retailSession?0:17, retailSession?0:20, 255)); check(SDL_RenderClear(renderer));
            check(SDL_SetRenderViewport(renderer, &viewport));
            // Fractional destination, full resident texture, hardware viewport clipping.
            // Repeat the same fixture if the real map exceeds it; never clamp the native camera to the fixture.
            const int tileX = int(std::floor(x / terrainSize)), tileY = int(std::floor(y / terrainSize));
            if(fitViewport){
                const auto& h=scene->header();
                const uint32_t sceneIdNow=batch.count?batch.samples[batch.count-1].scene:0;
                const bool nativeUI=!batch.count || !batch.samples[batch.count-1].active;
                if(continuousSession && play->valid() && play->fullUI() && nativeUI && (h.valid || !h.camera.active)){
                    // Original intermediate UI owns its scene and input. It
                    // needs no stale world from the previous mission phase.
                    if(retailSession)DrawViewportNativeUI(renderer,*play,scale);else play->drawScreen(scale,40*scale);
                    play->drawCursor(scale);++fitUiFrames;
                    if(!fitShown){check(SDL_ShowWindow(window));fitShown=true;}
                }else if(continuousSession && h.valid && sceneIdNow && h.camera.scene!=sceneIdNow){
                    if(pendingScene!=sceneIdNow){play->invalidate();pendingScene=sceneIdNow;}
                    ++fitWaitingFrames;SDL_Delay(1);continue;
                }else if(!h.valid || !play->valid()){
                    if(fitShown || (h.serial && h.camera.active)){
                        std::fprintf(stderr,"VIEWPORT_INVALID: scene_valid=%u play_valid=%u ui=%u active=%u serial=%llu camera_scene=%u canvas=%ux%u writes=%u players=%u\n",
                            h.valid,unsigned(play->valid()),unsigned(play->fullUI()),h.camera.active,(unsigned long long)h.serial,h.camera.scene,h.width,h.height,h.writeCount,h.playerCount);
                        throw "La escena panoramica no es valida; recuperar el modo clasico.";
                    }
                    ++fitWaitingFrames;
                }else{
                    if(!(retailSession && h.version==2) && AlignViewportFitCamera(h,play->fullUI(),x,y)){++fitCameraResync;eligible=begin+500000000ULL;presented=0;}
                    try{
                        if(retailSession && play->fullUI()){DrawViewportNativeUI(renderer,*play,scale);fitShift=40;}
                        else if(retailSession && h.version==2){DrawViewportCompact(renderer,*scene,*play,x,y,scale,viewport,sceneIdNow);fitShift=40;}
                        else fitShift=DrawViewportFit(renderer,*scene,*play,x,y,scale,viewport,sceneIdNow);
                    }
                    catch(const char*){++fitCoverageFailures;throw;}
                    if(play->fullUI())++fitUiFrames;else ++fitWorldFrames;
                    play->drawCursor(scale);
                    if(!fitShown){check(SDL_ShowWindow(window));fitShown=true;}
                }
            }else if(observerPreview || widePlay){
                const auto& h=scene->header();
                check(SDL_SetRenderDrawColor(renderer,0,0,0,255));check(SDL_RenderFillRect(renderer,nullptr));
                if(!play->fullUI()){
                    const double cameraX=x-(wide?32:0), offset=wide?80:48, worldWidth=wide?320:272;
                    const double left=(std::max)(0.0,double(h.camera.minX)-cameraX);
                    const double right=(std::min)(worldWidth,double(h.camera.maxX+h.camera.width)-cameraX);
                    if(right>left){
                        SDL_Rect clip{int((offset+left)*scale),0,int((right-left)*scale),viewport.h};check(SDL_SetRenderClipRect(renderer,&clip));
                        scene->draw(cameraX,y,scale,batch.count?batch.samples[batch.count-1].scene:0,float(offset)*scale);check(SDL_SetRenderClipRect(renderer,nullptr));
                    }
                    play->drawScreen(scale);
                    if(wide){
                        if(observerPreview){
                        check(SDL_SetRenderScale(renderer,scale,scale));check(SDL_SetRenderDrawColor(renderer,180,180,180,255));
                        check(SDL_RenderDebugText(renderer,48,12,"B"));check(SDL_RenderDebugText(renderer,48,28,"16:9"));
                        check(SDL_RenderDebugText(renderer,48,52,"SOLO"));check(SDL_RenderDebugText(renderer,48,68,"VER"));
                        check(SDL_SetRenderScale(renderer,1,1));
                        }
                        check(SDL_SetRenderDrawColor(renderer,180,180,180,255));
                        SDL_FRect a{112*scale-2,0,2,float(viewport.h)},b{384*scale,0,2,float(viewport.h)};
                        check(SDL_RenderFillRect(renderer,&a));check(SDL_RenderFillRect(renderer,&b));
                    }
                }else play->drawScreen(scale,wide?40*scale:0);
                if(observerPreview)play->drawObservedCursor(scale,wide,x,y);else play->drawCursor(scale);
            }else if(play){
                if(!play->fullUI()){
                    SDL_Rect clip{int(48*scale),0,viewport.w-int(48*scale),viewport.h};check(SDL_SetRenderClipRect(renderer,&clip));
                    scene->draw(x,y,scale,batch.count?batch.samples[batch.count-1].scene:0,48*scale);check(SDL_SetRenderClipRect(renderer,nullptr));
                }
                play->drawScreen(scale);play->drawCursor(scale);
            }else if(scene)scene->draw(x,y,scale,batch.count?batch.samples[batch.count-1].scene:0);
            else for (int ty = tileY; ty <= int(std::floor((y + nativeH) / terrainSize)); ++ty)
                for (int tx = tileX; tx <= int(std::floor((x + nativeW) / terrainSize)); ++tx) {
                    SDL_FRect destination{float((tx * terrainSize - x) * scale), float((ty * terrainSize - y) * scale), terrainSize * scale, terrainSize * scale};
                    check(SDL_RenderTexture(renderer, texture, nullptr, &destination));
                }
            check(SDL_SetRenderViewport(renderer, nullptr));
            if(!play){
            const float hudScale = outH >= 1800 ? 2.0f : 1.0f;
            check(SDL_SetRenderScale(renderer, hudScale, hudScale));
            check(SDL_SetRenderDrawColor(renderer, 10, 15, 18, 230));
            SDL_FRect panel{8, 8, 750, 42}; check(SDL_RenderFillRect(renderer, &panel));
            check(SDL_SetRenderDrawColor(renderer, 240, 240, 220, 255));
            check(SDL_RenderDebugTextFormat(renderer, 16, 16, "%s | %s %s | %s | %dx%d", sceneId ? "SCROLL.NUEVO.3" : cameraId ? "SCROLL.NUEVO.2" : "SCROLL.NUEVO.1",
                       paused ? "PAUSA VISOR" : cameraId ? (nativeActive ? "CAMARA ORIGINAL" : "ESPERANDO CAMARA") : manual ? "MANUAL" : "AUTO",
                       axis == 0 ? "H" : axis == 1 ? "V" : "D", sync ? "VSync" : "pacing 60", outW, outH));
            check(SDL_RenderDebugText(renderer, 16, 32, sceneId ? "Escena CD32 | Entrada en ventana clasica | Maximizar: titulo | F11 | Esc" : cameraId ? "Terreno de prueba | Entrada en ventana clasica | Espacio pausa VISOR | F11 | Esc" : "TAB auto | 1/2/3 H/V/D | Flechas/WASD | R inicio | Espacio pausa | F11 | Esc"));
            check(SDL_SetRenderScale(renderer, 1, 1));
            }
            const Uint64 ready = SDL_GetTicksNS();
            if (!sync) {
                deadline += period;
                if (ready > deadline + period) deadline = ready;
                if (ready < deadline) SDL_DelayPrecise(deadline - ready);
            }
            const bool ending = seconds > 0 && (ready - start) / 1e9 >= seconds;
            if (ending && screenshot) {
                SDL_Surface* image = SDL_RenderReadPixels(renderer, nullptr); check(image != nullptr);
                const bool saved = SDL_SavePNG(image, screenshot); SDL_DestroySurface(image); check(saved);
            }
            check(SDL_RenderPresent(renderer));
            const Uint64 end = SDL_GetTicksNS();
            if(continuousSession){
                if(sessionLastPresent)sessionMaxGap=(std::max)(sessionMaxGap,end-sessionLastPresent);
                sessionLastPresent=end;++sessionPresentations;
            }
            if(play){
                const auto& h=scene->header();
                const uint64_t now=openfodder::NativeCameraFeed::nowNs();
                play->presented(h.camera.scene,h.serial,x,y,play->matches(h.serial) && h.camera.active && now>=h.camera.ns && now-h.camera.ns<=100000000,fitViewport?fitShift:40);
            }
            if (moving && presented && begin >= eligible && !ending) {
                if (samples.size() < samples.capacity()) samples.push_back({(end - presented) / 1e6,
                    (ready - begin) / 1e6, std::hypot(x - oldX, y - oldY), axis, outW, outH,playerArt && scene->playersVisible()});
                else ++dropped;
            }
            presented = end;
            if (ending){if(play)play->quit();running = false;}
        }
        report(samples, dropped, name, vsync, sceneId!=nullptr,playerArt!=nullptr);
        if(scene)scene->report();
        if(play)play->report();
        if(continuousSession)std::printf("SESSION_CD32: changes=%llu presents=%llu longest_interval_ms=%.3f world=%llu ui=%llu waiting=%llu\n",
            (unsigned long long)sessionChanges,(unsigned long long)sessionPresentations,sessionMaxGap/1e6,
            (unsigned long long)fitWorldFrames,(unsigned long long)fitUiFrames,(unsigned long long)fitWaitingFrames);
        if(fitViewport)std::printf("VIEWPORT_COVERAGE: world=%llu ui_over_world=%llu waiting_hidden=%llu failures=%llu camera_resync=%llu canvas=400x225 hud=48 world_width=352 reserve=0 checked_each_visible_present=1\n",
            (unsigned long long)fitWorldFrames,(unsigned long long)fitUiFrames,(unsigned long long)fitWaitingFrames,(unsigned long long)fitCoverageFailures,(unsigned long long)fitCameraResync);
        if (cameraId) std::printf("NATIVE_CAMERA: published=%llu frames=%llu interpolated=%llu logic=%u..%u sample_p50/p95_ms=%.3f/%.3f age_p95_ms=%.3f range16=%lld..%lld,%lld..%lld buffer_ms=25\n",
            static_cast<unsigned long long>(previousPublished), static_cast<unsigned long long>(liveFrames), static_cast<unsigned long long>(interpolated), firstLogic, lastLogic,
            percentile(cameraPeriod, .5), percentile(cameraPeriod, .95), percentile(cameraAge, .95),
            static_cast<long long>(minNativeX), static_cast<long long>(maxNativeX), static_cast<long long>(minNativeY), static_cast<long long>(maxNativeY));
    } catch (const char* error) {
        std::fprintf(stderr, "ERROR: %s\n", error);
        if(seconds==0)SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Prototipo OpenFodder", error, window); result = 1;
    } catch (const std::exception& error) {
        std::fprintf(stderr,"ERROR: %s\n",error.what());result=1;
        if(seconds==0)SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"Prototipo OpenFodder",error.what(),window);
    }
    SDL_DestroyTexture(texture); SDL_DestroyRenderer(renderer); SDL_DestroyWindow(window); SDL_Quit();
    return result;
}

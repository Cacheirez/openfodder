// Private observer only. Read process-owned D3D11/DXGI accounting; no reservation.
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <d3d11.h>
#include <dxgi1_4.h>
static void Scr60GPUMemory(SDL_Renderer* renderer){
    if(!std::getenv("SCR60_GPU_QUERY"))return;
    auto* device=static_cast<ID3D11Device*>(SDL_GetPointerProperty(SDL_GetRendererProperties(renderer),SDL_PROP_RENDERER_D3D11_DEVICE_POINTER,nullptr));
    IDXGIDevice* dxgi=nullptr;IDXGIAdapter* adapter=nullptr;IDXGIAdapter3* memory=nullptr;
    HRESULT result=E_NOINTERFACE;
    if(device)result=device->QueryInterface(__uuidof(IDXGIDevice),reinterpret_cast<void**>(&dxgi));
    if(SUCCEEDED(result))result=dxgi->GetAdapter(&adapter);
    if(SUCCEEDED(result))result=adapter->QueryInterface(__uuidof(IDXGIAdapter3),reinterpret_cast<void**>(&memory));
    DXGI_QUERY_VIDEO_MEMORY_INFO local{},shared{};
    if(SUCCEEDED(result))result=memory->QueryVideoMemoryInfo(0,DXGI_MEMORY_SEGMENT_GROUP_LOCAL,&local);
    if(SUCCEEDED(result))result=memory->QueryVideoMemoryInfo(0,DXGI_MEMORY_SEGMENT_GROUP_NON_LOCAL,&shared);
    if(SUCCEEDED(result)){
        const auto now=uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
        Scr60Cost("gpu_local",now,double(local.CurrentUsage),double(local.Budget));
        Scr60Cost("gpu_nonlocal",now,double(shared.CurrentUsage),double(shared.Budget));
    }else{static bool reported=false;if(!reported){reported=true;std::fprintf(stderr,"SCR60_GPU_QUERY: unavailable hr=%lx\n",(unsigned long)result);}}
    if(memory)memory->Release();if(adapter)adapter->Release();if(dxgi)dxgi->Release();
}
#else
static void Scr60GPUMemory(SDL_Renderer*){}
#endif

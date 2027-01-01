// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "NativeCameraFeed.hpp"
#include "NativeScene.hpp"
namespace openfodder {
class NativeSceneFeed {
#ifdef _WIN32
    HANDLE mapping=nullptr, mutex=nullptr;
    NativeSceneFrame* data=nullptr;
#endif
public:
    uint64_t busy=0, transferred=0;
    NativeSceneFeed(const char* id,bool create) {
#ifdef _WIN32
        if(!id || !*id)return;
        const std::string name=std::string("Local\\OpenFodderScene_")+id;
        if(create) {
            mapping=CreateFileMappingA(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,sizeof(NativeSceneFrame),name.c_str());
            if(GetLastError()==ERROR_ALREADY_EXISTS) { CloseHandle(mapping); mapping=nullptr; return; }
            mutex=CreateMutexA(nullptr,FALSE,(name+"_lock").c_str());
        } else {
            mapping=OpenFileMappingA(FILE_MAP_ALL_ACCESS,FALSE,name.c_str());
            mutex=OpenMutexA(SYNCHRONIZE|MUTEX_MODIFY_STATE,FALSE,(name+"_lock").c_str());
        }
        if(mapping && mutex)data=static_cast<NativeSceneFrame*>(MapViewOfFile(mapping,FILE_MAP_ALL_ACCESS,0,0,sizeof(NativeSceneFrame)));
        if(data && create)data->h=NativeSceneHeader{};
#else
        (void)id;(void)create;
#endif
    }
    NativeSceneFeed(const NativeSceneFeed&)=delete;
    ~NativeSceneFeed() {
#ifdef _WIN32
        if(data)UnmapViewOfFile(data);
        if(mapping)CloseHandle(mapping);
        if(mutex)CloseHandle(mutex);
#endif
    }
    bool valid() const {
#ifdef _WIN32
        return data!=nullptr;
#else
        return false;
#endif
    }
    bool transfer(NativeSceneFrame& f,bool writing) {
#ifdef _WIN32
        if(!data)return false;
        const DWORD lock=WaitForSingleObject(mutex,0);
        if(lock!=WAIT_OBJECT_0 && lock!=WAIT_ABANDONED) {++busy;return false;}
        if(lock==WAIT_ABANDONED)data->h.valid=0;
        bool ok=false;
        if(writing) { CopyNativeScene(*data,f);ok=true; }
        else if(data->h.serial!=f.h.serial) {CopyNativeScene(f,*data);ok=true;}
        ReleaseMutex(mutex);transferred+=ok;return ok;
#else
        (void)f;(void)writing;return false;
#endif
    }
};
} // namespace openfodder

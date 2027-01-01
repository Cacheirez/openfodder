// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "NativePlay.hpp"
#include "NativeCameraFeed.hpp"
namespace openfodder {
class NativePlayFeed {
#ifdef _WIN32
    HANDLE mapping=nullptr,mutex=nullptr,peer=nullptr;
    NativePlayShared* data=nullptr;
    bool lock(){if(!data)return false;const auto s=WaitForSingleObject(mutex,0);if(s==WAIT_ABANDONED){data->head=data->tail;data->latest={};ReleaseMutex(mutex);return false;}return s==WAIT_OBJECT_0;}
    void unlock(){ReleaseMutex(mutex);}
#endif
public:
    NativePlayFeed(const char* id,bool create){
#ifdef _WIN32
        if(!id || !*id)return;
        const auto name=std::string("Local\\OpenFodderPlay_")+id;
        if(create){mapping=CreateFileMappingA(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,sizeof(NativePlayShared),name.c_str());
            if(GetLastError()==ERROR_ALREADY_EXISTS){CloseHandle(mapping);mapping=nullptr;return;}
            mutex=CreateMutexA(nullptr,FALSE,(name+"_lock").c_str());
        }else{mapping=OpenFileMappingA(FILE_MAP_ALL_ACCESS,FALSE,name.c_str());mutex=OpenMutexA(SYNCHRONIZE|MUTEX_MODIFY_STATE,FALSE,(name+"_lock").c_str());}
        if(mapping && mutex)data=static_cast<NativePlayShared*>(MapViewOfFile(mapping,FILE_MAP_ALL_ACCESS,0,0,sizeof(NativePlayShared)));
        if(data && create){data->version=1;data->viewerPid=GetCurrentProcessId();}
        if(data && !create)peer=OpenProcess(SYNCHRONIZE,FALSE,data->viewerPid);
#else
        (void)id;(void)create;
#endif
    }
    NativePlayFeed(const NativePlayFeed&)=delete;
    ~NativePlayFeed(){
#ifdef _WIN32
        if(data)UnmapViewOfFile(data);if(mapping)CloseHandle(mapping);if(mutex)CloseHandle(mutex);if(peer)CloseHandle(peer);
#endif
    }
    bool valid()const{
#ifdef _WIN32
        return data && data->version==1;
#else
        return false;
#endif
    }
    bool peerGone()const{
#ifdef _WIN32
        return peer && WaitForSingleObject(peer,0)==WAIT_OBJECT_0;
#else
        return false;
#endif
    }
    bool pointer(NativePlayPointer& p,bool write=false){
#ifdef _WIN32
        if(!lock())return false;if(write)data->latest=p;else p=data->latest;unlock();return true;
#else
        (void)p;(void)write;return false;
#endif
    }
    bool event(NativePlayEvent& e,bool write){
#ifdef _WIN32
        if(!lock())return false;bool ok=false;
        if(write && data->tail-data->head<64){data->events[data->tail++%64]=e;ok=true;}
        if(!write && data->head<data->tail){e=data->events[data->head++%64];ok=true;}
        unlock();return ok;
#else
        (void)e;(void)write;return false;
#endif
    }
    bool screen(NativePlayScreen& s,bool write,uint64_t frame=0){
#ifdef _WIN32
        if(!lock())return false;bool ok=false;
        if(write){s.serial=++data->screenCount;CopyNativePlayScreen(data->screens[s.serial%4],s);ok=true;}
        else{
            const NativePlayScreen* chosen=nullptr;
            for(const auto& item:data->screens)if(item.serial &&
                ((!frame || item.mode==1) || item.frame==frame) && (!chosen || item.serial>chosen->serial))chosen=&item;
            if(chosen && chosen->serial!=s.serial){CopyNativePlayScreen(s,*chosen);ok=true;}
        }
        unlock();return ok;
#else
        (void)s;(void)write;(void)frame;return false;
#endif
    }
};
} // namespace openfodder

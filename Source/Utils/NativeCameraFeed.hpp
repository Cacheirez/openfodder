// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "NativeCamera.hpp"
#include <cstdio>
#include <string>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace openfodder {
// Phase-2 Windows observer. Two processes retain their original main threads.
// Four camera samples only; no pixels, game commands, files or renderer access.
class NativeCameraFeed {
#ifdef _WIN32
    HANDLE mapping = nullptr, mutex = nullptr;
    NativeCameraBatch* data = nullptr;
    uint64_t writes = 0, skipped = 0;
#endif
public:
    NativeCameraFeed(const char* id, bool create) {
#ifdef _WIN32
        if (!id || !*id) return;
        const std::string name = std::string("Local\\OpenFodderCamera_") + id;
        if (create) {
            mapping = CreateFileMappingA(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, sizeof(NativeCameraBatch), name.c_str());
            if (GetLastError() == ERROR_ALREADY_EXISTS) { CloseHandle(mapping); mapping = nullptr; return; }
            mutex = CreateMutexA(nullptr, FALSE, (name + "_lock").c_str());
        } else {
            mapping = OpenFileMappingA(FILE_MAP_ALL_ACCESS, FALSE, name.c_str());
            mutex = OpenMutexA(SYNCHRONIZE | MUTEX_MODIFY_STATE, FALSE, (name + "_lock").c_str());
        }
        if (mapping && mutex) data = static_cast<NativeCameraBatch*>(MapViewOfFile(mapping, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(NativeCameraBatch)));
        if (data && create) *data = NativeCameraBatch{};
#else
        (void)id; (void)create;
#endif
    }
    NativeCameraFeed(const NativeCameraFeed&) = delete;
    NativeCameraFeed& operator=(const NativeCameraFeed&) = delete;
    ~NativeCameraFeed() {
#ifdef _WIN32
        if (writes || skipped) std::fprintf(stderr, "NATIVE_CAMERA_FEED: published=%llu busy=%llu bytes=%zu\n",
            static_cast<unsigned long long>(writes), static_cast<unsigned long long>(skipped), sizeof(NativeCameraBatch));
        if (data) UnmapViewOfFile(data);
        if (mapping) CloseHandle(mapping);
        if (mutex) CloseHandle(mutex);
#endif
    }
    bool valid() const {
#ifdef _WIN32
        return data != nullptr;
#else
        return false;
#endif
    }
    bool publish(const NativeCameraSample& sample) {
#ifdef _WIN32
        if (!data) return false;
        const DWORD lock = WaitForSingleObject(mutex, 0); // Never wait on the viewer.
        if (lock != WAIT_OBJECT_0 && lock != WAIT_ABANDONED) { ++skipped; return false; }
        if (lock == WAIT_ABANDONED || data->version != 1 || data->count > 4) *data = NativeCameraBatch{};
        if (data->count == 4) for (int i = 0; i < 3; ++i) data->samples[i] = data->samples[i + 1];
        else ++data->count;
        data->samples[data->count - 1] = sample;
        ++data->published; ++writes;
        ReleaseMutex(mutex); return true;
#else
        (void)sample; return false;
#endif
    }
    bool read(NativeCameraBatch& batch) {
#ifdef _WIN32
        if (!data) return false;
        const DWORD lock = WaitForSingleObject(mutex, 0);
        if (lock != WAIT_OBJECT_0 && lock != WAIT_ABANDONED) return false;
        if (lock == WAIT_ABANDONED) *data = NativeCameraBatch{};
        const bool ok = lock != WAIT_ABANDONED && data->version == 1 && data->count <= 4;
        if (ok) batch = *data;
        ReleaseMutex(mutex); return ok;
#else
        (void)batch; return false;
#endif
    }
    static uint64_t nowNs() {
#ifdef _WIN32
        LARGE_INTEGER counter, frequency;
        QueryPerformanceCounter(&counter); QueryPerformanceFrequency(&frequency);
        return uint64_t(counter.QuadPart / frequency.QuadPart) * 1000000000ULL +
            uint64_t(counter.QuadPart % frequency.QuadPart) * 1000000000ULL / uint64_t(frequency.QuadPart);
#else
        return 0;
#endif
    }
};
} // namespace openfodder

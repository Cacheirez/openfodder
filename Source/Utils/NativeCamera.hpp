// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace openfodder {
struct NativeCameraSample {
    uint64_t ns = 0;
    uint32_t scene = 0, logic = 0, irq = 0, active = 0;
    int32_t x16 = 0, y16 = 0;
    int32_t minX = 0, minY = 0, maxX = 0, maxY = 0;
    int32_t width = 0, height = 0;
};
struct NativeCameraBatch {
    uint32_t version = 1, count = 0;
    uint64_t published = 0;
    NativeCameraSample samples[4]{};
};
struct NativeCameraView {
    double x = 0, y = 0;
    int width = 0, height = 0;
    bool active = false, interpolated = false;
};
inline bool CameraContinuous(const NativeCameraSample& a, const NativeCameraSample& b) {
    return a.active && b.active && a.scene == b.scene && b.logic >= a.logic && b.irq > a.irq &&
        b.ns > a.ns && b.ns - a.ns <= 100000000 &&
        a.width == b.width && a.height == b.height && a.minX == b.minX && a.minY == b.minY &&
        a.maxX == b.maxX && a.maxY == b.maxY &&
        std::abs(double(b.x16) - a.x16) <= 16 * 65536 &&
        std::abs(double(b.y16) - a.y16) <= 16 * 65536;
}
// A 25 ms camera buffer, not a 60 ms logical step. Never extrapolate.
inline NativeCameraView SampleNativeCamera(const NativeCameraBatch& batch, uint64_t now) {
    if (batch.version != 1 || !batch.count || batch.count > 4) return {};
    const auto& newest = batch.samples[batch.count - 1];
    NativeCameraView out{newest.x16 / 65536.0, newest.y16 / 65536.0,
                         newest.width, newest.height, newest.active != 0, false};
    if (!out.active || newest.width <= 0 || newest.height <= 0) { out.active = false; return out; }
    const uint64_t target = now > 25000000 ? now - 25000000 : 0;
    // Reset immediately on cuts, pause, bounds/scene changes or missing samples.
    if (batch.count < 2 || now < newest.ns || now - newest.ns > 100000000) return out;
    uint32_t first = batch.count - 1;
    while (first && CameraContinuous(batch.samples[first - 1], batch.samples[first])) --first;
    // Older pairs must never reappear after a cut, even while the target time
    // is still before the first timestamp of the new continuous segment.
    for (uint32_t i = first + 1; i < batch.count; ++i) {
        const auto& a = batch.samples[i - 1]; const auto& b = batch.samples[i];
        if (target < a.ns || target > b.ns || !CameraContinuous(a, b) || b.scene != newest.scene) continue;
        const double t = double(target - a.ns) / double(b.ns - a.ns);
        out.x = (a.x16 + (double(b.x16) - a.x16) * t) / 65536.0;
        out.y = (a.y16 + (double(b.y16) - a.y16) * t) / 65536.0;
        out.interpolated = true;
        return out;
    }
    // Before the oldest retained sample, hold that endpoint rather than jump forward.
    if (target < batch.samples[first].ns) {
        out.x = batch.samples[first].x16 / 65536.0; out.y = batch.samples[first].y16 / 65536.0;
    }
    return out;
}
} // namespace openfodder

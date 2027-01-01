// SPDX-License-Identifier: GPL-3.0-or-later
#include "../../../Source/Utils/NativeCameraFeed.hpp"
#include <cstdlib>
#include <cstring>
#include <thread>
namespace {
int checks = 0;
void require(bool ok) { ++checks; if (!ok) { std::fprintf(stderr, "FAIL check %d\n", checks); std::exit(1); } }
openfodder::NativeCameraSample sample(uint32_t n) {
    openfodder::NativeCameraSample s;
    s.ns = 1000000000ULL + n * 20000000ULL; s.scene = 1; s.logic = n / 3; s.irq = n;
    s.active = 1; s.x16 = int32_t((10 + n) * 65536 + 16384); s.y16 = int32_t((20 + n) * 65536 + 32768);
    s.width = 272; s.height = 225; s.maxX = 2048 - s.width; s.maxY = 2048 - s.height;
    return s;
}
}
int main() {
    using namespace openfodder;
    NativeCameraBatch b; require(!SampleNativeCamera(b, 1).active);
    b.count = 4; for (unsigned i = 0; i < 4; ++i) b.samples[i] = sample(i);
    for (unsigned i = 0; i < 3; ++i) for (unsigned step = 0; step <= 20; ++step) {
        // now >= newest: test only timestamps available at the time of presentation.
        NativeCameraBatch pair; pair.count = 2; pair.samples[0] = sample(i); pair.samples[1] = sample(i + 1);
        const auto v = SampleNativeCamera(pair, pair.samples[0].ns + step * 1000000ULL + 25000000ULL);
        require(v.active && v.interpolated && std::abs(v.x - (10.25 + i + step / 20.0)) < 1e-10);
        require(std::abs(v.y - (20.5 + i + step / 20.0)) < 1e-10);
    }
    auto v = SampleNativeCamera(b, b.samples[3].ns + 500000000ULL);
    require(v.x == 13.25 && !v.interpolated); // producer stalls: hold, never extrapolate
    b.samples[3].scene = 2; v = SampleNativeCamera(b, b.samples[3].ns + 1000000);
    require(v.x == 13.25 && !v.interpolated);
    b.samples[3] = sample(3); b.samples[3].x16 += 100 * 65536;
    require(!SampleNativeCamera(b, b.samples[3].ns + 1000000).interpolated); // cut
    b.samples[3] = sample(3); b.samples[3].maxX -= 16;
    require(!SampleNativeCamera(b, b.samples[3].ns + 1000000).interpolated); // bounds
    b.samples[3] = sample(3); b.samples[3].irq = 0;
    require(!SampleNativeCamera(b, b.samples[3].ns + 1000000).interpolated); // restart
    b.samples[3] = sample(3); b.samples[3].active = 0;
    require(!SampleNativeCamera(b, b.samples[3].ns + 1000000).active); // pause/overview
    b.samples[3] = sample(3); b.samples[3].ns = b.samples[2].ns;
    require(!SampleNativeCamera(b, b.samples[3].ns + 1000000).interpolated); // duplicate time
    b.samples[3] = sample(3); b.samples[3].x16 = b.samples[2].x16;
    v = SampleNativeCamera(b, b.samples[3].ns + 15000000);
    require(v.x == 12.25 && v.interpolated); // stopped axis, no visual drift
    b.count = 5; require(!SampleNativeCamera(b, 1).active);
    b.count = 2; b.samples[0] = sample(0); b.samples[1] = sample(1);
    b.samples[0].x16 = 65536; b.samples[1].x16 = -32768;
    v = SampleNativeCamera(b, b.samples[0].ns + 35000000);
    require(v.interpolated && v.x == .25); // reversal and signed fractional coordinates
    b.samples[1].ns = b.samples[0].ns + 101000000;
    require(!SampleNativeCamera(b, b.samples[1].ns + 1).interpolated); // producer interruption
    b.count = 4; for (unsigned i = 0; i < 4; ++i) b.samples[i] = sample(i);
    b.samples[2].x16 += 100 * 65536; b.samples[3].x16 += 100 * 65536;
    // The latest pair is valid, but the delayed target is before its cut.
    // Do not return to the still-retained old segment or interpolate across it.
    v = SampleNativeCamera(b, b.samples[3].ns);
    require(v.x == 112.25 && !v.interpolated);
    v = SampleNativeCamera(b, b.samples[3].ns + 15000000);
    require(v.x == 112.75 && v.interpolated);
#ifdef _WIN32
    const std::string id = "test_" + std::to_string(GetCurrentProcessId());
    NativeCameraFeed reader(id.c_str(), true), writer(id.c_str(), false);
    require(reader.valid() && writer.valid());
    for (unsigned i = 0; i < 11; ++i) require(writer.publish(sample(i)));
    NativeCameraBatch snapshot; require(reader.read(snapshot));
    require(snapshot.count == 4 && snapshot.published == 11 && snapshot.samples[0].irq == 7 && snapshot.samples[3].irq == 10);
    // A held consumer mutex must drop a publication, not wait or modify native state.
    HANDLE mutex = OpenMutexA(SYNCHRONIZE | MUTEX_MODIFY_STATE, FALSE, ("Local\\OpenFodderCamera_" + id + "_lock").c_str());
    require(mutex != nullptr && WaitForSingleObject(mutex, 0) == WAIT_OBJECT_0);
    bool published = true;
    std::thread blocked([&] { published = writer.publish(sample(12)); }); blocked.join();
    require(!published); ReleaseMutex(mutex); CloseHandle(mutex);
    require(reader.read(snapshot) && snapshot.published == 11);
    HANDLE abandoned = OpenMutexA(SYNCHRONIZE | MUTEX_MODIFY_STATE, FALSE, ("Local\\OpenFodderCamera_" + id + "_lock").c_str());
    bool acquired = false;
    std::thread owner([&] { acquired = WaitForSingleObject(abandoned, 0) == WAIT_OBJECT_0; }); owner.join();
    require(acquired && !reader.read(snapshot)); // discard a possibly torn publication after writer death
    require(writer.publish(sample(13)) && reader.read(snapshot) && snapshot.count == 1);
    CloseHandle(abandoned);
#endif
    std::printf("PASS native camera: %d checks (16.16, interpolation, cuts, stale, pause, bounds, nonblocking feed)\n", checks);
}

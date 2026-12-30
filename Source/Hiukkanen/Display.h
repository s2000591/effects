#pragma once
#include <array>
#include <atomic>
#include <cstdint>

namespace hiu {
struct Display {
    struct Dot { float pan, speed, progress, duration, level, age; int head; };
    std::array<Dot,256> dots{};
    int count=0;
    float seconds=0, bpm=120, sampleRate=48000;
    std::array<float,1200> peaks{};
    std::array<float,2048> output{};
    std::array<std::array<uint32_t,16>,4> fabric{};
    std::array<uint32_t,4> steps{};
};

// Single producer and single UI consumer. The producer only writes on request.
// No pointers to components cross the audio thread, even during editor teardown.
class DisplayPort {
    enum Phase { idle, requested, ready };
    std::atomic<int> phase{idle};
    static_assert(std::atomic<int>::is_always_lock_free);
    Display slot;
public:
    bool poll(Display& dst) noexcept {
        const int state=phase.load(std::memory_order_acquire);
        if(state==ready) dst=slot;
        if(state!=requested) phase.store(requested,std::memory_order_release);
        return state==ready;
    }
    template<class Source> void publish(const Source& src) noexcept {
        if(phase.load(std::memory_order_acquire)!=requested) return;
        src.capture(slot);
        phase.store(ready,std::memory_order_release);
    }
};
}

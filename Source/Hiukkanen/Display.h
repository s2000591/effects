#pragma once
#include <array>
#include <atomic>
#include <cstdint>

namespace hiu {
struct Drop { int head=0; float time=-1,side=0; };
struct Display {
    struct Arc { float x=0,y=0,u=0,v=0,light=0; };
    Arc arc{};
    float potential=0;
    unsigned discharges=0;
    int young=0,hunters=0;
    unsigned births=0,catches=0;
    int clusters=0;
    unsigned impacts=0,splits=0;
    float contact=0;
    std::array<float,4> ice{},flash{};
    float heat=0,gravity=0;
    std::array<Drop,16> drops{};
    std::array<float,4> moisture{},offset{};
    struct Dot { float pan, speed, progress, duration, level, age; int head; int kind=0; float x=0,y=0,hit=0; int bond=-1; int sign=0,slot=-1,peer=-1; int generation=0,role=0,follow=-1; float hunt=0; };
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
    std::atomic<int> manual{0};
public:
    void splash(int head) noexcept { manual.fetch_or(1<<head,std::memory_order_relaxed); }
    int takeDrops() noexcept { return manual.exchange(0,std::memory_order_relaxed); }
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

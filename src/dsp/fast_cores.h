#pragma once

#include <algorithm>
#include <array>
#include <cstdio>
#include <mutex>
#include <pthread.h>
#include <sched.h>
#include <vector>

namespace fastcores {

// Keep the last fast core available to the MPC audio thread. Respect the
// affinity inherited from the host and leave homogeneous systems to Linux.
inline std::vector<int> usable()
{
    cpu_set_t allowed;
    if (sched_getaffinity(0, sizeof allowed, &allowed) != 0) return {};

    std::vector<int> fast;
    long best = 0;
    bool mixed = false;
    for (int core = 0; core < CPU_SETSIZE; ++core) {
        char path[96];
        std::snprintf(path, sizeof path, "/sys/devices/system/cpu/cpu%d/cpufreq/cpuinfo_max_freq", core);
        std::FILE* file = std::fopen(path, "r");
        if (!file) break;
        long freq = 0;
        const bool valid = std::fscanf(file, "%ld", &freq) == 1 && freq > 0;
        std::fclose(file);
        if (!valid) return {};
        if (best && freq != best) mixed = true;
        if (freq > best) {
            best = freq;
            fast.clear();
        }
        if (freq == best) fast.push_back(core);
    }
    if (!mixed) return {};
    if (fast.size() >= 3) fast.pop_back();
    fast.erase(std::remove_if(fast.begin(), fast.end(), [&](int core) {
        return !CPU_ISSET(core, &allowed);
    }), fast.end());
    return fast;
}

class Placement {
public:
    Placement()
    {
        if (cores.empty()) return;
        cpu_set_t mask;
        CPU_ZERO(&mask);
        for (int core : cores) CPU_SET(core, &mask);
        if (sched_setaffinity(0, sizeof mask, &mask) != 0) cores.clear();
    }

    Placement(const Placement&) = delete;
    Placement& operator=(const Placement&) = delete;

    ~Placement()
    {
        if (dspCore < 0) return;
        const std::lock_guard<std::mutex> lock(mutex);
        --users[dspCore];
    }

    void assign(pthread_t dsp, pthread_t microcontroller)
    {
        if (cores.empty()) return;
        const std::lock_guard<std::mutex> lock(mutex);
        const auto best = std::min_element(cores.begin(), cores.end(), [](int a, int b) {
            return users[a] < users[b];
        });
        if (!pin(dsp, *best)) return;
        dspCore = *best;
        ++users[dspCore];
        // Rotate the other two roles with the DSP slot to spread all three workers.
        const size_t slot = static_cast<size_t>(best - cores.begin());
        pin(pthread_self(), cores[(slot + 1) % cores.size()]);
        pin(microcontroller, cores[(slot + 2) % cores.size()]);
    }

private:
    static bool pin(pthread_t thread, int core)
    {
        cpu_set_t mask;
        CPU_ZERO(&mask);
        CPU_SET(core, &mask);
        return pthread_setaffinity_np(thread, sizeof mask, &mask) == 0;
    }

    inline static std::mutex mutex;
    inline static std::array<unsigned, CPU_SETSIZE> users{};
    std::vector<int> cores = usable();
    int dspCore = -1;
};

} // namespace fastcores

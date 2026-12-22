#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <vector>


// 1. ARRAY OF STRUCTS (AoS) - The traditional Object-Oriented approach
struct ParticleAoS {
    // "Hot" data: accessed every single physics frame
    float x, y;
    float vx, vy;

    // "Cold" data: realistic particle attributes NOT used during movement.
    // Even though our physics loop ignores these, AoS forces the CPU to load
    // them into the 64-byte cache line anyway!
    float r, g, b, a;      // Color (16 bytes)
    float lifetime;        // Remaining life (4 bytes)
    float mass;            // Mass (4 bytes)
    uint32_t textureId;    // Rendering ID (4 bytes)
    uint32_t flags;        // State bitmask (4 bytes)
};
// Total size of ParticleAoS = 48 bytes.
// Only 16 bytes (33%) are actually used in the physics update!


// 2. STRUCT OF ARRAYS (SoA) - The Data-Oriented Design (DOD) approach
struct ParticlesSoA {
    // Hot arrays: 100% contiguous, 100% cache-line utilization, SIMD-friendly
    std::vector<float> x, y;
    std::vector<float> vx, vy;

    // Cold arrays: sit completely untouched in RAM during the physics update
    std::vector<float> r, g, b, a;
    std::vector<float> lifetime;
    std::vector<float> mass;
    std::vector<uint32_t> textureId;
    std::vector<uint32_t> flags;

    // Constructor pre-allocates exact memory upfront (avoids reallocations)
    explicit ParticlesSoA(size_t count)
        : x(count), y(count), vx(count), vy(count),
          r(count), g(count), b(count), a(count),
          lifetime(count), mass(count), textureId(count), flags(count) {}
};

// Update functions marked 'noinline' so the compiler doesn't blend them
// into main() and distort our timing boundaries.
#if defined(_MSC_VER)
#define NOINLINE __declspec(noinline)
#else
#define NOINLINE __attribute__((noinline))
#endif

NOINLINE void updateAoS(std::vector<ParticleAoS>& particles, float dt) {
    const size_t n = particles.size();
    for (size_t i = 0; i < n; ++i) {
        particles[i].x += particles[i].vx * dt;
        particles[i].y += particles[i].vy * dt;
    }
}

NOINLINE void updateSoA(ParticlesSoA& p, float dt) {
    const size_t n = p.x.size();
    // Raw pointers with __restrict tell the compiler these arrays do NOT overlap
    // in memory, unlocking aggressive SIMD auto-vectorization.
    float* __restrict x  = p.x.data();
    float* __restrict y  = p.y.data();
    const float* __restrict vx = p.vx.data();
    const float* __restrict vy = p.vy.data();

    for (size_t i = 0; i < n; ++i) {
        x[i] += vx[i] * dt;
        y[i] += vy[i] * dt;
    }
}

int main() {
    constexpr size_t NUM_PARTICLES = 1'000'000;
    constexpr int NUM_ITERATIONS = 100; // Run 100 frames to smooth out OS jitter
    constexpr float DT = 0.016f;        // ~60 FPS delta time

    std::cout << "Benchmarking " << NUM_PARTICLES << " particles over "
              << NUM_ITERATIONS << " iterations...\n";
    std::cout << "sizeof(ParticleAoS): " << sizeof(ParticleAoS) << " bytes\n\n";

    // --- Setup AoS ---
    std::vector<ParticleAoS> aos(NUM_PARTICLES);
    for (size_t i = 0; i < NUM_PARTICLES; ++i) {
        aos[i].x  = static_cast<float>(i) * 0.001f;
        aos[i].y  = static_cast<float>(i) * 0.002f;
        aos[i].vx = 1.5f;
        aos[i].vy = -0.5f;
    }

    // --- Setup SoA ---
    ParticlesSoA soa(NUM_PARTICLES);
    for (size_t i = 0; i < NUM_PARTICLES; ++i) {
        soa.x[i]  = static_cast<float>(i) * 0.001f;
        soa.y[i]  = static_cast<float>(i) * 0.002f;
        soa.vx[i] = 1.5f;
        soa.vy[i] = -0.5f;
    }

    // --- Benchmark AoS ---
    auto startAoS = std::chrono::steady_clock::now();
    for (int iter = 0; iter < NUM_ITERATIONS; ++iter) {
        updateAoS(aos, DT);
    }
    auto endAoS = std::chrono::steady_clock::now();
    std::chrono::duration<double, std::milli> timeAoS = endAoS - startAoS;

    // --- Benchmark SoA ---
    auto startSoA = std::chrono::steady_clock::now();
    for (int iter = 0; iter < NUM_ITERATIONS; ++iter) {
        updateSoA(soa, DT);
    }
    auto endSoA = std::chrono::steady_clock::now();
    std::chrono::duration<double, std::milli> timeSoA = endSoA - startSoA;

    // --- Prevent Dead Code Elimination (DCE) ---
    // If we never observe the results, an optimizing compiler (-O3) is legally
    // allowed to delete our entire benchmark loops!
    double checksumAoS = aos[0].x + aos[NUM_PARTICLES - 1].y;
    double checksumSoA = soa.x[0] + soa.y[NUM_PARTICLES - 1];

    // --- Report Results ---
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "AoS Time: " << timeAoS.count() << " ms (checksum: " << checksumAoS << ")\n";
    std::cout << "SoA Time: " << timeSoA.count() << " ms (checksum: " << checksumSoA << ")\n";
    std::cout << "Speedup:  " << (timeAoS.count() / timeSoA.count()) << "x faster\n";

    return 0;
}
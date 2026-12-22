Reading a float from L1 Cache takes around 1 nanosecond which is roughly 4 CPU cycles. 
Reading that same float from RAM takes roughly 100 nanoseconds or 300+ CPU cycles.
To hide this latency, the CPU fetches an entire Cache Line, or almost always 64 bytes on modern x86/ARM processors
2 hardware mechanisms make Struct of Arrays (SoA) crush Array of Stucts (AoS)
Cache Utilization (avoiding cold data): During sim a Particle doesnt just have coordinates (x, y, vx, vy). 
It also has color, mass, lifetime, textureID etc, during the physics update you only need position and velocity
AoS: Everytime the CPU fetches a particles x, the 64 byte cache line drags on color, mass, and lifetime too.
Loading extra data points wastes space in your cache line leading to poor performance.
SoA: All x values sit back-to-back in memory, one 64 byte cache line holds 16 floats and 100% of them are useful.
SIMD Auto-Vectorization : modern cpus have wide vector registers (SSE/AVX2/NEON) that can add 4, 8, or 16 floats to a single CPU instruction.
SoA: Bc x[0..7] and vx[0..7] are contiguous, the compiler effortlessly generates SIMD instructions.
AoS: Bc x values are seperated by y, vx, vy (strided memory) the compiler struggles to vectorize the loop and often falls back to slow scalar math (one float at a time)


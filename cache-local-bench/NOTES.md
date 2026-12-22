- LOGIC / C++ PERFORMANCE NOTES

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


- GENERATED CODE BREAKDOWN NOTES
Block 1: Headers
<chrono> is C++'s modern time lib that gives us "steady_clock" and "duration" to measure elapsed time down to nanoseconds
<cstdint> gives us fixed width int types like "uint32_t", standard ints can technically be different sizes on different platforms, whereas "uint32_t" is guaranteed to be exactly 32 bits (4 bytes) and unsigned
<iomanip> input/output manipulators, gives us "std::fixed" and "std::setprecision(2)" so our nums print cleanly like "12.34 ms" instead of "12.3419283 ms"
<iostream> standard input/output
<vector> dynamic contiguous arrays, unlike raw C arrays (float arr[1000000]) "std::vector" allocates its memory on the heap (preventing stack overflow) and automatically frees it when it goes out of scope

Block 2: Array of Structs (ParticleAoS)
In C++, a struct is identical to a class except its members are public by default
Every float and uint32_t is 4 bytes, with 12 fields, one ParticleAoS is 48 bytes
When we create "std::vector<ParticleAoS> aos(1'000'000)", all 1,000,000 structs sit side by side in memory (~48 MB total). Every time the CPU reads aos[i].x, the other 32 bytes of "cold" data sit right next to it and clog up the 64 bytes CPU cache line

Block 3: Struct of Arrays (ParticleSoA)
"size_t" is an unsigned int type specifically designed to hold the size of any object or array index in memory
"explicit" is a C++ saftey keyword for single argument constructors, it prevents the compiler from accidentally doing an implicit conversion (ParticleSoA p = 100; wont compile, you must write ParticleSoA p(100);)
":x(count), y(count)..." is the member intializer list, this constructs each vector directly with count elements (intialized to 0.0f). if you instead resized them inside {} body, C++ would first create empty vectors and then allocate them doing unnecessary extra work

Block 4: the NOINLINE macro
These "#" lines are preprocessor directives, they run before the compiler even reads your C++
The reason we need it is because compilers love "inlining", copy pasting a functions body directly into main() to eliminate the overhead of a function call. In a benchmark, inlining can allow the compiler to merge loops or optimize across timing boundaries, skewing results
MSVC (Windows Visual Studio compiler) uses "__declspec(noinline)", while GCC and Clang use "__attribute__((noinline))", this block automatically picks the right one for whichever compiler you use

Block 5: updateAoS
"std::vector<ParticleAoS>& particles" the "&" means "pass by reference", without "&", C++ would copy the entire 48MB vector every single time the function is called BAD PERFORMANCE
"const size_t n = particles.size();" Caches the vectors size once before the loop starts
"i++" pre-increment, for ints, compilers optimize "++i" and "i++" indentically, but in C++ its standard practice to use "++i" because for complex iterators it avoids creating a temp copy
"x += vx * dt" is basic Euler integration, moving a particle by its velocity multiplied by delta time (dt)

Block 6: updateSoA
".data()" returns a raw pointer (float*) to the very first element of the vectors underlying contiguous memory array
"const float*" promises we will only read vx and xy, never modify them
"__restrict" tells the compiler that x, y, vx, and vy DO NOT point to overlapping memory addresses, without this garuntee, the comipler has to be cautious when generating SIMD vector instructions in case writing to x[i] accidentally overwrites vx[i + 1]

Block 7 & 8: main() setup, timing & checksum
"constexpr" means "constant expression" guarunteed to be evaluated at compile time, zero runtime cost
"static_cast<float>(i)" explicitly converts "size_t" (an unsigned 64bit int) to a float, doing it explicitly avoids compiler warnings about potential precision loss
"std::chrono::steady_clock::now()" grabs a timestamp from a monotonic clock that never ticks backwards
"std::chrono::duration<double, std::milli> timeAoS = endAoS - startAoS" subtracts the two timestamps and converts the raw ticks into a double measured in milliseconds (std::milli) calling ".count()" extracts that raw double so "std::cout" can print it
"checksumAoS/checksumSoA" forces the compiler to actually keep and execute the loops instead of deleting them as "unused dead code"
// Small maths kit: vectors, random numbers, value noise.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace p3 {

constexpr float kPi = 3.14159265358979f;

struct Vec3 {
    float x = 0, y = 0, z = 0;
    Vec3() = default;
    Vec3(float v) : x(v), y(v), z(v) {}
    Vec3(float a, float b, float c) : x(a), y(b), z(c) {}
    float operator[](int i) const { return i == 0 ? x : i == 1 ? y : z; }
};

inline Vec3 operator+(Vec3 a, Vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline Vec3 operator-(Vec3 a, Vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline Vec3 operator*(Vec3 a, Vec3 b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }
inline Vec3 operator*(Vec3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline Vec3 operator*(float s, Vec3 a) { return a * s; }
inline Vec3 operator/(Vec3 a, float s) { return a * (1.f / s); }
inline Vec3 operator-(Vec3 a) { return {-a.x, -a.y, -a.z}; }
inline Vec3& operator+=(Vec3& a, Vec3 b) { return a = a + b; }
inline Vec3& operator*=(Vec3& a, Vec3 b) { return a = a * b; }

inline float dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3 cross(Vec3 a, Vec3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(Vec3 a) { return std::sqrt(dot(a, a)); }
inline Vec3 normalize(Vec3 a) { float l = length(a); return l > 0 ? a / l : a; }
inline Vec3 reflect(Vec3 d, Vec3 n) { return d - n * (2.f * dot(d, n)); }
inline Vec3 mix(Vec3 a, Vec3 b, float t) { return a * (1.f - t) + b * t; }
inline float mix(float a, float b, float t) { return a * (1.f - t) + b * t; }
inline Vec3 vmin(Vec3 a, Vec3 b) { return {std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z)}; }
inline Vec3 vmax(Vec3 a, Vec3 b) { return {std::max(a.x, b.x), std::max(a.y, b.y), std::max(a.z, b.z)}; }
inline float luminance(Vec3 c) { return 0.2126f * c.x + 0.7152f * c.y + 0.0722f * c.z; }
inline float smoothstep(float a, float b, float x) { x = std::clamp((x - a) / (b - a), 0.f, 1.f); return x * x * (3.f - 2.f * x); }

// Integer hash. The same input gives the same output on every machine, so every frame can be repeated.
inline uint32_t hash32(uint32_t x) {
    x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16;
    return x;
}
inline float hash01(int a, int b, int c = 0) {
    return (hash32(uint32_t(a) * 73856093U ^ hash32(uint32_t(b) * 19349663U ^ hash32(uint32_t(c) * 83492791U))) >> 8) * (1.f / 16777216.f);
}

// PCG random number generator, one per pixel.
struct Rng {
    uint64_t state;
    explicit Rng(uint64_t seed) : state(seed * 6364136223846793005ULL + 1442695040888963407ULL) { next(); next(); }
    uint32_t next() {
        uint64_t s = state;
        state = s * 6364136223846793005ULL + 1442695040888963407ULL;
        uint32_t x = uint32_t(((s >> 18) ^ s) >> 27), r = uint32_t(s >> 59);
        return (x >> r) | (x << ((32 - r) & 31));
    }
    float uniform() { return (next() >> 8) * (1.f / 16777216.f); }
};

// Smooth value noise in 2D, and several octaves of it.
inline float noise2(float x, float y, int seed = 0) {
    int ix = int(std::floor(x)), iy = int(std::floor(y));
    float fx = x - ix, fy = y - iy;
    fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
    float a = hash01(ix, iy, seed), b = hash01(ix + 1, iy, seed), c = hash01(ix, iy + 1, seed), d = hash01(ix + 1, iy + 1, seed);
    return mix(mix(a, b, fx), mix(c, d, fx), fy);
}
inline float fbm(float x, float y, int octaves, int seed = 0) {
    float sum = 0, amp = 0.5f;
    for (int i = 0; i < octaves; ++i) { sum += amp * noise2(x, y, seed + i); x *= 2.03f; y *= 2.03f; amp *= 0.5f; }
    return sum;
}

}  // namespace p3

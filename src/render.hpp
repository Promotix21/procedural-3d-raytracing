// Three ways to draw the same world.
//
//   raster : project every triangle onto the screen and keep the nearest one per pixel. No rays at all.
//   ray    : one ray per sample finds the surface, one shadow ray asks for the sun, mirrors are followed. No bounced light.
//   path   : rays keep bouncing at random. Bounced light, soft shadows and colour bleeding appear by themselves, with noise.
//
// All three run on the processor (CPU). None of them uses a graphics card.
#pragma once
#include <vector>
#include "bvh.hpp"
#include "camera.hpp"
#include "world.hpp"

namespace p3 {

enum class Mode { Raster, Ray, Path, Clay, Wire, Depth };
struct RenderSettings {
    int width = 640, height = 360;
    Mode mode = Mode::Path;
    int samples = 32;     // rays per pixel
    int bounces = 5;      // longest path, path mode only
    int threads = 0;      // 0 = all
    uint64_t seed = 1;
    bool denoise = false; // path mode only
    float exposure = 1.f;
};
struct Image {
    int width = 0, height = 0;
    std::vector<Vec3> pixels;
    Image() = default;
    Image(int w, int h) : width(w), height(h), pixels(size_t(w) * h) {}
};
struct RenderStats { double seconds = 0; uint64_t rays = 0; };

Image render(const World& world, const std::vector<Triangle>& triangles, const Bvh& bvh, const Camera& camera, float time, const RenderSettings& s, RenderStats* stats = nullptr);

void toneMap(Image& image, float exposure);                    // from light to display values (0 to 1)
bool writePng(const Image& image, const std::string& path);    // 8-bit PNG, no library needed
bool writePpm(const Image& image, std::FILE* out);             // for piping into FFmpeg

}  // namespace p3

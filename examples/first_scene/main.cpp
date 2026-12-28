// First scene: a small white tower on a round board. One file, no libraries.
// g++ -std=c++20 -O3 -pthread main.cpp -o shot && ./shot 36 640 > frame36.ppm
// Copyright (c) 2026 WebX Expert, Rajesh Kumar. MIT licence, see LICENSE.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <thread>
#include <vector>

struct V { double x = 0, y = 0, z = 0; };
V operator+(V a, V b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
V operator-(V a, V b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
V operator*(V a, double s) { return {a.x * s, a.y * s, a.z * s}; }
V operator*(V a, V b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }
double dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
V norm(V a) { return a * (1 / std::sqrt(dot(a, a))); }
V cross(V a, V b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }

constexpr double kPi = 3.14159265358979;
constexpr int kFrames = 96;   // four seconds at 24 frames a second

// ---------------------------------------------------------------- shapes
double cylinder(V p, double r, double y0, double y1) {
    double dx = std::hypot(p.x, p.z) - r, dy = std::max(y0 - p.y, p.y - y1);
    return std::min(std::max(dx, dy), 0.0) + std::hypot(std::max(dx, 0.0), std::max(dy, 0.0));
}
double box(V p, V c, V h) {
    V q = p - c; q = {std::abs(q.x) - h.x, std::abs(q.y) - h.y, std::abs(q.z) - h.z};
    return std::hypot(std::max(q.x, 0.0), std::max(q.y, 0.0), std::max(q.z, 0.0)) + std::min(std::max({q.x, q.y, q.z}), 0.0);
}
double ring(V p, double y, double r, double thick) { return std::hypot(std::hypot(p.x, p.z) - r, p.y - y) - thick; }

struct Hit { double d; V color; };
double gRise = 0, gTurn = 0;   // the moving parts, set once per frame

Hit scene(V p) {
    Hit h{1e9, {}};
    auto add = [&](double d, V c) { if (d < h.d) h = {d, c}; };
    const V white{.86, .87, .88}, gold{.90, .62, .22}, blue{.20, .62, .72}, base{.42, .47, .54};
    add(p.y, base * .8);                                   // the table
    add(cylinder(p, 5.2, 0, .30), white);                  // the round board
    add(ring(p, .30, 5.0, .07), gold);
    for (int i = 0; i < 3; ++i) {                          // three floors rise one after the other
        double up = std::clamp(gRise * 3 - i, 0.0, 1.0); up = up * up * (3 - 2 * up);
        double y = .3 + 1.55 * i, r = 1.25 - .24 * i;
        add(cylinder(p, r, .3, .31 + (y + 1.45 - .3) * up), white);
        add(ring(p, .3 + (y + 1.45 - .3) * up, r + .03, .06), gold);
    }
    double a = std::atan2(p.z, p.x), rad = std::hypot(p.x, p.z);   // eight equal houses around it
    double k = std::round((a - .39) / (kPi / 4)) * kPi / 4 + .39, q = a - k;
    V l{rad * std::cos(q), p.y, rad * std::sin(q)}; int id = int(std::lround((k - .39) / (kPi / 4))) & 7;
    double tall = .55 + .28 * ((id * 5) % 4);
    add(box(l, {3.7, .3 + tall, 0}, {.48, tall, .62}), white);
    add(box(l, {3.7, .3 + tall * 2 + .03, 0}, {.40, .04, .54}), blue);
    V s{p.x * std::cos(gTurn) - p.z * std::sin(gTurn), p.y - 5.9, p.x * std::sin(gTurn) + p.z * std::cos(gTurn)};
    if (gRise > .98) { V t{s.x, s.z, s.y}; add(ring(t, 0, .62, .045), gold); add(std::sqrt(dot(s, s)) - .24, blue); }
    return h;
}
V normal(V p) {
    const double e = 1e-3; double d = scene(p).d;
    return norm({scene(p + V{e, 0, 0}).d - d, scene(p + V{0, e, 0}).d - d, scene(p + V{0, 0, e}).d - d});
}
V shade(V o, V d) {
    const V sky{.30, .37, .45}; double t = 0;
    for (int i = 0; i < 160 && t < 60; ++i) {
        Hit h = scene(o + d * t);
        if (h.d < 5e-4 * (1 + t)) {
            V p = o + d * t, n = normal(p), sun = norm({.75, .8, -.15}); double lit = 1, s = .03;
            for (int j = 0; j < 70 && s < 14; ++j) { double q = scene(p + n * .01 + sun * s).d; lit = std::min(lit, 10 * q / s); if (lit < .01) break; s += std::clamp(q * .7, .03, .25); }
            double open = 0; for (int j = 1; j <= 4; ++j) open += (.12 * j - scene(p + n * (.12 * j)).d) / (1 << j);
            double ao = std::clamp(1 - 1.7 * open, 0.0, 1.0);
            V c = h.color * (V{1.25, 1.12, .95} * (std::max(0.0, dot(n, sun)) * std::clamp(lit, 0.0, 1.0)) + V{.30, .36, .44} * (ao * (.6 + .4 * n.y)));
            double fog = 1 - std::exp(-t * t / 1400); return c * (1 - fog) + sky * fog;
        }
        t += h.d * .6;
    }
    return sky;
}
int main(int argc, char** argv) {
    int frame = argc > 1 ? std::atoi(argv[1]) : 36, W = argc > 2 ? std::atoi(argv[2]) : 640, H = W * 9 / 16;
    double u = double(frame) / kFrames; gRise = std::min(1.0, u * 1.5); gTurn = u * 2 * kPi;
    // ------------------------------------------------ the camera: change these lines first
    double angle = .5 + 1.1 * u, dist = 12.5 - 2.5 * u, height = 3.0 + 2.2 * u, lens = 1.55;
    V eye{dist * std::cos(angle), height, dist * std::sin(angle)}, look{0, 2.5, 0};
    V f = norm(look - eye), r = norm(cross(f, {0, 1, 0})), up = cross(r, f);
    std::vector<unsigned char> out(size_t(W) * H * 3);
    auto rows = [&](int first, int step) {
        for (int y = first; y < H; y += step) for (int x = 0; x < W; ++x) {
            V c; for (int s = 0; s < 4; ++s) {   // four samples soften the edges
                double px = (x + .25 + .5 * (s & 1) - W * .5) / (H * .5), py = (H * .5 - y - .25 - .5 * (s >> 1)) / (H * .5);
                c = c + shade(eye, norm(f * lens + r * px + up * py)) * .25;
            }
            double v[3] = {c.x, c.y, c.z};
            for (int k = 0; k < 3; ++k) out[(size_t(y) * W + x) * 3 + k] = (unsigned char)(255 * std::pow(std::clamp(v[k], 0.0, 1.0), 1 / 2.2) + .5);
        }
    };
    int n = std::max(1u, std::thread::hardware_concurrency()); std::vector<std::thread> pool;
    for (int i = 0; i < n; ++i) pool.emplace_back(rows, i, n);
    for (auto& t : pool) t.join();
    std::printf("P6\n%d %d\n255\n", W, H); std::fwrite(out.data(), 1, out.size(), stdout);
}

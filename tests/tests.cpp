// Small checks that need no test library. Every check prints only when it fails.
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include "camera.hpp"
#include "render.hpp"
#include "world.hpp"
using namespace p3;
static int checks = 0, failed = 0;
#define CHECK(x) do { ++checks; if (!(x)) { ++failed; std::printf("FAILED line %d: %s\n", __LINE__, #x); } } while (0)

static Config config(const char* camera = "0 -30 14 -34  0 6 0  38") {
    std::string file = (std::filesystem::temp_directory_path() / "p3rt_test.cfg").string();
    { std::ofstream f(file); f << "seed = 3 # comment\nbuildings = 30\ntrees = 30\nterrain_detail = 40\ntrain_carriages = 2\nrail_radius = 24\ncamera = " << camera << "\ncamera = 4  30 14 -34  0 6 0  38\n"; }
    Config c; std::string e; CHECK(c.load(file, &e)); std::filesystem::remove(file); return c;
}
static Bvh tree(const std::vector<Triangle>& t) { Bvh b; b.build(t); return b; }

int main() {
    // A ray against one triangle, with the answer known by hand.
    Triangle one{{0, 0, 5}, {1, 0, 5}, {0, 1, 5}, 0}; Bvh single = tree({one});
    Hit h = single.closest({{0.25f, 0.25f, 0}, {0, 0, 1}}); CHECK(h); CHECK(std::abs(h.t - 5) < 1e-5f);
    CHECK(!single.closest({{0.8f, 0.8f, 0}, {0, 0, 1}})); CHECK(!single.closest({{0.25f, 0.25f, 0}, {0, 0, -1}}));
    CHECK(single.occluded({{0.25f, 0.25f, 0}, {0, 0, 1}})); CHECK(!Bvh().closest({{0, 0, 0}, {0, 0, 1}}));

    // The search tree must give the same answer as trying every triangle.
    Config c = config(); World world(c); auto tris = world.at(1.5f); Bvh bvh = tree(tris); Rng rng(11); CHECK(tris.size() > 5000);
    for (int i = 0; i < 300; ++i) {
        Ray r{{rng.uniform() * 60 - 30, rng.uniform() * 25 + 1, rng.uniform() * 60 - 30}, normalize(Vec3(rng.uniform() - .5f, rng.uniform() - .7f, rng.uniform() - .5f))}; float best = 1e30f;
        for (const Triangle& t : tris) {  // slow and simple on purpose: written differently from the renderer
            Vec3 n = cross(t.b - t.a, t.c - t.a); float d = dot(n, r.d); if (std::abs(d) < 1e-12f) continue;
            float k = dot(n, t.a - r.o) / d; Vec3 p = r.o + r.d * k; if (k <= 1e-4f || k >= best) continue;
            if (dot(cross(t.b - t.a, p - t.a), n) >= 0 && dot(cross(t.c - t.b, p - t.b), n) >= 0 && dot(cross(t.a - t.c, p - t.c), n) >= 0) best = k;
        }
        Hit got = bvh.closest(r); CHECK(got ? std::abs(got.t - best) < 1e-2f * std::max(1.f, best) : best > 1e29f); CHECK(bvh.occluded(r) == bool(got));
    }

    // The world is the same every time, has no broken numbers, and moves.
    CHECK(!std::memcmp(tris.data(), World(c).at(1.5f).data(), 1000 * sizeof(Triangle)));
    bool finite = true; for (auto& t : tris) for (Vec3 p : {t.a, t.b, t.c}) finite &= std::isfinite(p.x + p.y + p.z); CHECK(finite);
    auto later = world.at(2.5f); CHECK(later.size() == tris.size()); CHECK(length(later.back().a - tris.back().a) > 0.5f);  // the last triangles belong to the train
    CHECK(length(later.front().a - tris.front().a) == 0);                                                                  // the first belong to the ground

    // The camera path meets its keys, has no jumps and keeps clear of walls.
    CameraPath path(c); CHECK(length(path.at(0).eye - Vec3(-30, 14, -34)) < 1e-4f); CHECK(length(path.at(4).eye - Vec3(30, 14, -34)) < 1e-4f); CHECK(length(path.at(99).eye - path.at(4).eye) == 0);
    for (int i = 0; i < 96; ++i) CHECK(length(path.at((i + 1) / 24.f).eye - path.at(i / 24.f).eye) < 1.2f);
    CHECK(clearance(bvh, path.at(2).eye) > 0.5f);
    bool refused = false; try { CameraPath bad(config("9  1 1 1  0 0 0  40")); } catch (const std::exception&) { refused = true; } CHECK(refused);  // keys out of order

    // Pictures: the same result with 1 and 5 threads, no broken pixels, and light that settles instead of growing.
    RenderSettings s; s.width = 96; s.height = 54; s.samples = 4; Camera cam = path.camera(1.5f);
    for (Mode m : {Mode::Raster, Mode::Ray, Mode::Path, Mode::Clay, Mode::Wire, Mode::Depth}) {
        s.mode = m; s.threads = 1; Image a = render(world, tris, bvh, cam, 1.5f, s); s.threads = 5; Image b = render(world, tris, bvh, cam, 1.5f, s);
        bool same = true, good = true; for (size_t i = 0; i < a.pixels.size(); ++i) { Vec3 p = a.pixels[i], q = b.pixels[i]; same &= p.x == q.x && p.y == q.y && p.z == q.z; good &= std::isfinite(p.x + p.y + p.z) && std::min(p.x, std::min(p.y, p.z)) >= 0; }
        CHECK(same); CHECK(good);
    }
    auto mean = [&](int bounces, bool clean) { s.mode = Mode::Path; s.samples = 32; s.bounces = bounces; s.denoise = clean; Image im = render(world, tris, bvh, cam, 1.5f, s); double sum = 0; for (Vec3 p : im.pixels) sum += luminance(p); return sum / im.pixels.size(); };
    double b0 = mean(0, false), b3 = mean(3, false), b8 = mean(8, false), clean = mean(8, true);
    CHECK(b3 > b0 * 1.02); CHECK(std::abs(b8 - b3) < 0.06 * b3); CHECK(std::abs(clean - b8) < 0.05 * b8);  // bounces add light, then settle; cleaning noise keeps the brightness

    // The PNG writer: signature, size, and a file length that fits uncompressed data.
    Image im(300, 90); for (size_t i = 0; i < im.pixels.size(); ++i) im.pixels[i] = Vec3(float(i % 300) / 300); std::string file = (std::filesystem::temp_directory_path() / "p3rt_test.png").string(); CHECK(writePng(im, file));
    { std::ifstream f(file, std::ios::binary); std::string d((std::istreambuf_iterator<char>(f)), {}); CHECK(d.substr(1, 3) == "PNG"); CHECK((unsigned char)d[18] == 1 && (unsigned char)d[19] == 44); CHECK((unsigned char)d[23] == 90); CHECK(d.size() > 300 * 90 * 3); CHECK(d.substr(d.size() - 8, 4) == "IEND"); }
    std::filesystem::remove(file);
    std::printf("%d checks, %d failed\n", checks, failed); return failed != 0;
}

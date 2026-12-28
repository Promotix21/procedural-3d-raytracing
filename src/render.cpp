#include <atomic>
#include <chrono>
#include <cstdio>
#include <functional>
#include <thread>
#include "render.hpp"

namespace p3 {
namespace {

// Rows of the picture are handed out to all threads. A pixel's random numbers depend only on its own position,
// so the result is identical with one thread or with sixty-four.
void parallelRows(int rows, int threads, const std::function<void(int)>& f) {
    if (threads <= 0) threads = std::max(1u, std::thread::hardware_concurrency());
    std::atomic<int> next{0}; std::vector<std::thread> pool;
    for (int i = 0; i < threads; ++i) pool.emplace_back([&] { for (int y; (y = next++) < rows;) f(y); });
    for (auto& t : pool) t.join();
}

void basis(Vec3 n, Vec3& a, Vec3& b) {
    float s = n.z >= 0 ? 1.f : -1.f, u = -1.f / (s + n.z), v = n.x * n.y * u;
    a = {1 + s * n.x * n.x * u, s * v, -s * n.x}; b = {v, s + n.y * n.y * u, -n.y};
}
Vec3 cosineDirection(Vec3 n, Rng& r) {  // more likely near the normal, exactly as a matt surface scatters light
    float u = r.uniform(), a = 2 * kPi * r.uniform(), q = std::sqrt(u); Vec3 x, y; basis(n, x, y);
    return normalize(x * (q * std::cos(a)) + y * (q * std::sin(a)) + n * std::sqrt(std::max(0.f, 1 - u)));
}

struct Surface { Vec3 p, normal, face, colour, glow; float roughness, metal; bool water; };

struct Scene {
    const World& world; const Bvh& bvh; float time;

    Surface surface(const Ray& r, const Hit& h) const {
        const Triangle& q = bvh.triangle(h.tri); const Material& m = world.materials()[q.material]; Surface s;
        s.p = r.o + r.d * h.t; s.face = normalize(cross(q.b - q.a, q.c - q.a)); if (dot(s.face, r.d) > 0) s.face = -s.face;
        s.normal = s.face; s.colour = m.colour; s.glow = m.colour * m.glow; s.roughness = m.roughness; s.metal = m.metal; s.water = m.ripple > 0;
        if (s.water) {  // ripples only bend the normal; far away they are faded out so the sea does not flicker
            float k = m.ripple / (1 + h.t * 0.012f), e = 0.05f; auto w = [&](float x, float z) { return fbm(x * 0.9f + time * 0.35f, z * 0.9f, 3, 3) + 0.6f * noise2(x * 3.1f, z * 3.1f - time * 0.8f, 9); };
            float c = w(s.p.x, s.p.z); s.normal = normalize(Vec3(-(w(s.p.x + e, s.p.z) - c) / e * k, 1, -(w(s.p.x, s.p.z + e) - c) / e * k));
        } else if (m.metal < 0.5f && m.glow == 0) s.colour *= Vec3(0.86f + 0.28f * fbm(s.p.x * 1.7f + s.p.y, s.p.z * 1.7f + s.p.y * 1.3f, 3, q.material));  // uneven paint
        return s;
    }
    // Share of light that is mirrored (Schlick's approximation of Fresnel): water is a mirror at flat angles and clear from above.
    static Vec3 fresnel(const Surface& s, float cosine) {
        Vec3 f0 = mix(Vec3(0.04f), s.colour, s.metal); return f0 + (Vec3(1) - f0) * std::pow(1 - std::clamp(cosine, 0.f, 1.f), 5.f) * (1 - 0.85f * s.roughness);
    }
    Vec3 haze(Vec3 c, Vec3 d, float t) const { return mix(world.sky().colour(normalize(Vec3(d.x, 0.02f, d.z))), c, std::exp(-t * 0.0032f)); }

    // ------------------------------------------------ ray tracing: direct light and mirrors only
    Vec3 whitted(Ray r, int depth, uint64_t& rays) const {
        ++rays; Hit h = bvh.closest(r); const Sky& sky = world.sky();
        if (!h) return sky.colour(r.d);
        Surface s = surface(r, h); Vec3 out = s.glow; const float facing = dot(s.normal, sky.sunDirection);
        Vec3 ambient = mix(Vec3(0.10f, 0.09f, 0.08f), sky.zenith * 0.75f + sky.horizon * 0.25f, 0.5f + 0.5f * s.normal.y) * 0.55f;  // a guess for all bounced light
        Vec3 light = ambient; ++rays;
        if (facing > 0 && !bvh.occluded({s.p + s.face * 1e-3f, sky.sunDirection})) light += sky.sunColour * (facing / kPi);
        Vec3 F = fresnel(s, -dot(r.d, s.normal)); out += s.colour * light * (Vec3(1) - F) * (1 - s.metal);
        if (depth > 0 && s.roughness < 0.4f) out += F * whitted({s.p + s.face * 1e-3f, reflect(r.d, s.normal)}, depth - 1, rays);
        else if (s.metal > 0) out += F * sky.colour(reflect(r.d, s.normal)) * 0.6f;
        return haze(out, r.d, h.t);
    }

    // ------------------------------------------------ path tracing
    Vec3 path(Ray r, int bounces, Rng& rng, uint64_t& rays) const {
        Vec3 light(0), weight(1); const Sky& sky = world.sky(); float firstDistance = 0; Vec3 firstDirection = r.d; bool scattered = false;
        for (int b = 0; b <= bounces; ++b) {
            ++rays; Hit h = bvh.closest(r);
            if (!h) { light += weight * sky.colour(r.d); break; }
            if (!b) firstDistance = h.t;
            Surface s = surface(r, h); light += weight * s.glow;
            Vec3 F = fresnel(s, -dot(r.d, s.normal));
            // Choose at random between the mirror part and the matt part, and correct the weight for the choice.
            float mirror = s.metal > 0.5f ? 1.f : std::clamp(luminance(F) * (1.f - s.roughness * s.roughness), 0.f, 0.95f);
            if (rng.uniform() < mirror) {
                Vec3 d = reflect(r.d, s.normal), a, c; basis(d, a, c);  // rough metal: a cone around the mirror direction
                float spread = s.roughness * s.roughness, q = spread * std::sqrt(rng.uniform()), t = 2 * kPi * rng.uniform();
                d = normalize(d + a * (q * std::cos(t)) + c * (q * std::sin(t))); if (dot(d, s.face) <= 0) d = reflect(d, s.face);
                // The sun is a tiny bright spot, so rough mirrors look for it directly.
                if (spread > 0.02f && !scattered) { ++rays; Vec3 m = reflect(r.d, s.normal); float off = std::acos(std::clamp(dot(m, sky.sunDirection), -1.f, 1.f));
                    if (off < spread && dot(s.face, sky.sunDirection) > 0 && !bvh.occluded({s.p + s.face * 1e-3f, sky.sunDirection})) light += weight * F / mirror * sky.sunColour * std::min(4.f, 0.02f / (spread * spread)); }
                weight *= F / mirror; r = {s.p + s.face * 1e-3f, d};
            } else {
                weight *= s.colour * (Vec3(1) - F) / (1 - mirror);
                // Direct light: one shadow ray towards a random point of the sun, which gives soft shadow edges.
                Vec3 a, c; basis(sky.sunDirection, a, c); float q = sky.sunRadius * std::sqrt(rng.uniform()), t = 2 * kPi * rng.uniform();
                Vec3 toSun = normalize(sky.sunDirection + a * (q * std::cos(t)) + c * (q * std::sin(t))); float facing = dot(s.normal, toSun);
                if (facing > 0 && dot(s.face, toSun) > 0) { ++rays; if (!bvh.occluded({s.p + s.face * 1e-3f, toSun})) light += weight * sky.sunColour * (facing / kPi); }
                r = {s.p + s.face * 1e-3f, cosineDirection(s.normal, rng)};  // carry on: this is where bounced light comes from
                scattered = true;     // from here on, sun glints on metal are left out: they are rare, very bright and show up as white dots
            }
            if (b > 1) {  // Russian roulette: end dim paths early without changing the average
                float keep = std::clamp(std::max(weight.x, std::max(weight.y, weight.z)), 0.05f, 0.95f); if (rng.uniform() > keep) break; weight = weight / keep;
            }
        }
        float peak = std::max(light.x, std::max(light.y, light.z)); if (peak > 14) light = light * (14 / peak);  // tames single white dots, at the price of a little lost light
        return firstDistance > 0 ? haze(light, firstDirection, firstDistance) : light;
    }
};

// ------------------------------------------------ rasterization: triangles to pixels with a depth buffer
Image rasterize(const World& world, const std::vector<Triangle>& tris, const Camera& cam, const RenderSettings& s) {
    Image im(s.width, s.height); std::vector<float> depth(im.pixels.size(), 1e30f); const Sky& sky = world.sky(); const float aspect = float(s.width) / s.height, near = 0.05f;
    parallelRows(s.height, s.threads, [&](int y) { for (int x = 0; x < s.width; ++x) im.pixels[size_t(y) * s.width + x] = sky.colour(cam.ray(x + 0.5f, y + 0.5f, s.width, s.height).d); });
    // One pass per screen band, so that threads never write to the same pixel.
    const int bands = 64; auto view = [&](Vec3 p) { Vec3 d = p - cam.eye; return Vec3(dot(d, cam.right), dot(d, cam.up), dot(d, cam.forward)); };
    struct V { Vec3 p[3]; }; std::vector<V> vs(tris.size()); parallelRows(int(tris.size() / 4096) + 1, s.threads, [&](int b) { for (size_t i = size_t(b) * 4096; i < std::min(tris.size(), size_t(b + 1) * 4096); ++i) vs[i] = {{view(tris[i].a), view(tris[i].b), view(tris[i].c)}}; });
    parallelRows(bands, s.threads, [&](int band) {
        const int y0 = s.height * band / bands, y1 = s.height * (band + 1) / bands;
        for (size_t i = 0; i < tris.size(); ++i) {
            Vec3 poly[4]; int n = 0; const V& v = vs[i];  // cut the triangle at the near plane
            for (int k = 0; k < 3; ++k) { Vec3 a = v.p[k], b = v.p[(k + 1) % 3]; if (a.z > near) poly[n++] = a; if ((a.z > near) != (b.z > near)) poly[n++] = mix(a, b, (near - a.z) / (b.z - a.z)); }
            for (int f = 0; f + 2 < n; ++f) {
                Vec3 c[3] = {poly[0], poly[f + 1], poly[f + 2]}; double X[3], Y[3];  // double: triangles that are cut near the camera become very large on the screen
                for (int k = 0; k < 3; ++k) { X[k] = (c[k].x / (c[k].z * cam.tanHalf * aspect) + 1) * 0.5f * s.width; Y[k] = (1 - c[k].y / (c[k].z * cam.tanHalf)) * 0.5f * s.height; }
                const int ya = std::max(y0, int(std::floor(std::min({Y[0], Y[1], Y[2]})))), yb = std::min(y1 - 1, int(std::ceil(std::max({Y[0], Y[1], Y[2]}))));
                if (ya > yb) continue;
                const double det = (X[1] - X[0]) * (Y[2] - Y[0]) - (X[2] - X[0]) * (Y[1] - Y[0]); if (std::abs(det) < 1e-9) continue;
                const int xa = std::max(0, int(std::floor(std::min({X[0], X[1], X[2]})))), xb = std::min(s.width - 1, int(std::ceil(std::max({X[0], X[1], X[2]}))));
                const Triangle& q = tris[i]; const Material& m = world.materials()[q.material]; Vec3 N = normalize(cross(q.b - q.a, q.c - q.a)); if (dot(N, q.a - cam.eye) > 0) N = -N;
                Vec3 light = mix(Vec3(0.10f, 0.09f, 0.08f), sky.zenith * 0.75f + sky.horizon * 0.25f, 0.5f + 0.5f * N.y) * 0.55f + sky.sunColour * (std::max(0.f, dot(N, sky.sunDirection)) / kPi);
                Vec3 col = m.colour * light + m.colour * m.glow;  // light on this triangle alone: it cannot know what stands in the way
                for (int y = ya; y <= yb; ++y) for (int x = xa; x <= xb; ++x) {
                    double px = x + 0.5, py = y + 0.5, w1 = ((px - X[0]) * (Y[2] - Y[0]) - (X[2] - X[0]) * (py - Y[0])) / det, w2 = ((X[1] - X[0]) * (py - Y[0]) - (px - X[0]) * (Y[1] - Y[0])) / det, w0 = 1 - w1 - w2;
                    if (w0 < 0 || w1 < 0 || w2 < 0) continue;
                    float z = float(1 / (w0 / c[0].z + w1 / c[1].z + w2 / c[2].z)); size_t at = size_t(y) * s.width + x;
                    if (z < depth[at]) { depth[at] = z; im.pixels[at] = col; }
                }
            }
        }
    });
    parallelRows(s.height, s.threads, [&](int y) { for (int x = 0; x < s.width; ++x) { size_t i = size_t(y) * s.width + x; if (depth[i] < 1e29f) { Vec3 d = cam.ray(x + 0.5f, y + 0.5f, s.width, s.height).d; im.pixels[i] = mix(sky.colour(normalize(Vec3(d.x, 0.02f, d.z))), im.pixels[i], std::exp(-depth[i] * 0.0032f)); } } });
    return im;
}

// Edge-stopping "a trous" filter: averages neighbours that show the same kind of surface. Removes grain, and some fine detail with it.
void filterNoise(Image& im, const std::vector<Vec3>& normal, const std::vector<Vec3>& colour, const std::vector<float>& depth, int samples, int threads) {
    for (size_t i = 0; i < im.pixels.size(); ++i) im.pixels[i] = {im.pixels[i].x / colour[i].x, im.pixels[i].y / colour[i].y, im.pixels[i].z / colour[i].z};
    const float k[3] = {3 / 8.f, 1 / 4.f, 1 / 16.f}; float tolerance = std::clamp(2.6f / std::sqrt(float(samples)), 0.08f, 1.3f);  // few samples: brightness is unreliable, so smooth more. Many: keep shadow edges.
    for (int step = 1; step <= 8; step *= 2, tolerance *= 0.6f) {
        Image out(im.width, im.height);
        parallelRows(im.height, threads, [&](int y) { for (int x = 0; x < im.width; ++x) {
            size_t i = size_t(y) * im.width + x; Vec3 sum(0); float total = 0; const float l = std::log1p(luminance(im.pixels[i]));
            for (int dy = -2; dy <= 2; ++dy) for (int dx = -2; dx <= 2; ++dx) {
                int X = x + dx * step, Y = y + dy * step; if (X < 0 || Y < 0 || X >= im.width || Y >= im.height) continue; size_t j = size_t(Y) * im.width + X;
                float w = k[std::abs(dx)] * k[std::abs(dy)] * std::pow(std::max(0.f, dot(normal[i], normal[j])), 48.f) * std::exp(-std::abs(depth[i] - depth[j]) / (0.02f * depth[i] * step + 1e-3f)) * std::exp(-std::abs(l - std::log1p(luminance(im.pixels[j]))) / tolerance);
                if (i == j) w = std::max(w, 1e-4f);
                sum += im.pixels[j] * w; total += w;
            }
            out.pixels[i] = sum / total;
        } });
        im = std::move(out);
    }
    for (size_t i = 0; i < im.pixels.size(); ++i) im.pixels[i] *= colour[i];
}
}  // namespace

Image render(const World& world, const std::vector<Triangle>& tris, const Bvh& bvh, const Camera& cam, float time, const RenderSettings& s, RenderStats* stats) {
    auto start = std::chrono::steady_clock::now(); std::atomic<uint64_t> total{0}; Image im;
    if (s.mode == Mode::Raster) im = rasterize(world, tris, cam, s);
    else {
        im = Image(s.width, s.height); Scene scene{world, bvh, time}; const int n = std::max(1, s.samples); const bool clean = s.denoise && s.mode == Mode::Path;
        std::vector<Vec3> normal(clean ? im.pixels.size() : 0), colour(normal.size()); std::vector<float> depth(normal.size());
        parallelRows(s.height, s.threads, [&](int y) {
            uint64_t rays = 0;
            for (int x = 0; x < s.width; ++x) {
                size_t i = size_t(y) * s.width + x; Rng rng(hash32(uint32_t(i)) ^ (s.seed << 32) ^ hash32(uint32_t(time * 1000 + 0.5f))); Vec3 sum(0);
                for (int k = 0; k < n; ++k) {
                    // Samples sit on a jittered grid inside the pixel, which smooths edges faster than pure chance.
                    int g = std::max(1, int(std::sqrt(float(n)))); float jx = k < g * g ? (k % g + rng.uniform()) / g : rng.uniform(), jy = k < g * g ? (k / g + rng.uniform()) / g : rng.uniform();
                    Ray r = cam.ray(x + jx, y + jy, s.width, s.height);
                    if (s.mode == Mode::Path) sum += scene.path(r, s.bounces, rng, rays);
                    else if (s.mode == Mode::Ray) sum += scene.whitted(r, 3, rays);
                    else {
                        ++rays; Hit h = bvh.closest(r); if (!h) { sum += s.mode == Mode::Clay ? Vec3(0.62f, 0.68f, 0.76f) : Vec3(0.012f, 0.016f, 0.024f); continue; }
                        Surface q = scene.surface(r, h); float shade = 0.25f + 0.75f * std::max(0.f, dot(q.face, normalize(Vec3(0.4f, 0.8f, -0.3f) - r.d * 0.5f)));
                        if (s.mode == Mode::Clay) sum += scene.haze(Vec3(0.72f, 0.69f, 0.64f) * shade, r.d, h.t);
                        else if (s.mode == Mode::Depth) sum += Vec3(std::exp(-h.t * 0.022f));
                        else { const Triangle& tr = bvh.triangle(h.tri); float w = std::min(h.u, std::min(h.v, 1 - h.u - h.v)) * std::sqrt(length(cross(tr.b - tr.a, tr.c - tr.a))) / (h.t * cam.tanHalf * 2 / s.height);
                            sum += Vec3(0.16f, 0.75f, 0.68f) * ((1 - smoothstep(0.5f, 1.4f, w)) * std::exp(-h.t * 0.012f)) + Vec3(0.02f, 0.035f, 0.045f) * shade; }
                    }
                }
                im.pixels[i] = sum / float(n);
                if (clean) { Ray r = cam.ray(x + 0.5f, y + 0.5f, s.width, s.height); Hit h = bvh.closest(r); if (h) { Surface q = scene.surface(r, h); normal[i] = q.normal; colour[i] = q.metal > 0.5f || q.water || luminance(q.glow) > 0 ? Vec3(1) : vmax(q.colour, Vec3(0.02f)); depth[i] = h.t; } else { normal[i] = {0, 1, 0}; colour[i] = Vec3(1); depth[i] = 1e4f; } }
            }
            total += rays;
        });
        if (clean) filterNoise(im, normal, colour, depth, n, s.threads);
    }
    if (stats) { stats->seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count(); stats->rays = total; }
    return im;
}

void toneMap(Image& im, float exposure) {
    for (Vec3& p : im.pixels) {
        auto f = [&](float v) {  // ACES-like film curve (Narkowicz fit), then the sRGB curve of a normal display
            v = std::max(0.f, v * exposure * 0.8f); v = std::clamp(v * (2.51f * v + 0.03f) / (v * (2.43f * v + 0.59f) + 0.14f), 0.f, 1.f);
            return v <= 0.0031308f ? 12.92f * v : 1.055f * std::pow(v, 1 / 2.4f) - 0.055f;
        };
        p = {f(p.x), f(p.y), f(p.z)};
    }
}

static std::vector<uint8_t> bytes(const Image& im, bool filterByte) {
    std::vector<uint8_t> r; r.reserve(im.pixels.size() * 3 + im.height);
    for (int y = 0; y < im.height; ++y) { if (filterByte) r.push_back(0); for (int x = 0; x < im.width; ++x) { const Vec3& p = im.pixels[size_t(y) * im.width + x]; for (int c = 0; c < 3; ++c) r.push_back(uint8_t(std::clamp(p[c], 0.f, 1.f) * 255 + 0.5f)); } }
    return r;
}
bool writePpm(const Image& im, std::FILE* f) { auto b = bytes(im, false); std::fprintf(f, "P6\n%d %d\n255\n", im.width, im.height); return std::fwrite(b.data(), 1, b.size(), f) == b.size(); }

bool writePng(const Image& im, const std::string& path) {
    static const auto table = [] { std::vector<uint32_t> t(256); for (uint32_t i = 0; i < 256; ++i) { uint32_t c = i; for (int k = 0; k < 8; ++k) c = c & 1 ? 0xEDB88320U ^ (c >> 1) : c >> 1; t[i] = c; } return t; }();
    std::FILE* f = std::fopen(path.c_str(), "wb"); if (!f) return false;
    auto be = [](std::vector<uint8_t>& v, uint32_t x) { for (int s = 24; s >= 0; s -= 8) v.push_back(uint8_t(x >> s)); };
    auto chunk = [&](const char* type, const std::vector<uint8_t>& data) {
        std::vector<uint8_t> v; be(v, uint32_t(data.size())); for (int i = 0; i < 4; ++i) v.push_back(uint8_t(type[i])); v.insert(v.end(), data.begin(), data.end());
        uint32_t c = ~0U; for (size_t i = 4; i < v.size(); ++i) c = table[(c ^ v[i]) & 255] ^ (c >> 8); be(v, ~c); std::fwrite(v.data(), 1, v.size(), f);
    };
    const uint8_t magic[8] = {137, 80, 78, 71, 13, 10, 26, 10}; std::fwrite(magic, 1, 8, f);
    std::vector<uint8_t> head; be(head, uint32_t(im.width)); be(head, uint32_t(im.height)); head.insert(head.end(), {8, 2, 0, 0, 0}); chunk("IHDR", head);
    // The PNG format needs a zlib stream. "Stored" blocks are allowed and need no compressor, so files are large but simple.
    std::vector<uint8_t> raw = bytes(im, true), z{0x78, 0x01}; uint32_t a = 1, b = 0;
    for (size_t i = 0; i < raw.size(); i += 65535) { size_t n = std::min<size_t>(65535, raw.size() - i); z.push_back(i + n == raw.size()); z.push_back(uint8_t(n)); z.push_back(uint8_t(n >> 8)); z.push_back(uint8_t(~n)); z.push_back(uint8_t(~n >> 8)); z.insert(z.end(), raw.begin() + i, raw.begin() + i + n); }
    for (uint8_t v : raw) { a = (a + v) % 65521; b = (b + a) % 65521; } be(z, (b << 16) | a);
    chunk("IDAT", z); chunk("IEND", {}); return std::fclose(f) == 0;
}

}  // namespace p3

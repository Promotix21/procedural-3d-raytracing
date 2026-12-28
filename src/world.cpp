#include "world.hpp"
#include <fstream>
#include <sstream>

namespace p3 {

// ---------------------------------------------------------------- configuration
static std::string trim(std::string s) {
    size_t a = s.find_first_not_of(" \t\r"), b = s.find_last_not_of(" \t\r");
    return a == std::string::npos ? "" : s.substr(a, b - a + 1);
}
bool Config::load(const std::string& path, std::string* error) {
    std::ifstream in(path);
    if (!in) { if (error) *error = "cannot open " + path; return false; }
    std::string line; int n = 0;
    while (std::getline(in, line)) {
        ++n; line = trim(line.substr(0, line.find('#')));
        if (line.empty()) continue;
        size_t e = line.find('=');
        if (e == std::string::npos) { if (error) *error = path + ": line " + std::to_string(n) + " has no '='"; return false; }
        std::string k = trim(line.substr(0, e)), v = trim(line.substr(e + 1));
        values_[k] = v; lists_[k].push_back(v);
    }
    return true;
}
float Config::number(const std::string& k, float f) const { used_[k] = true; auto i = values_.find(k); return i == values_.end() ? f : std::stof(i->second); }
std::string Config::text(const std::string& k, const std::string& f) const { used_[k] = true; auto i = values_.find(k); return i == values_.end() ? f : i->second; }
Vec3 Config::vec3(const std::string& k, Vec3 f) const {
    used_[k] = true; auto i = values_.find(k);
    if (i == values_.end()) return f;
    std::istringstream s(i->second); Vec3 v; s >> v.x >> v.y >> v.z; return v;
}
std::vector<std::string> Config::list(const std::string& k) const { used_[k] = true; auto i = lists_.find(k); return i == lists_.end() ? std::vector<std::string>{} : i->second; }
std::vector<std::string> Config::unused() const { std::vector<std::string> r; for (auto& v : values_) if (!used_.count(v.first)) r.push_back(v.first); return r; }

// ---------------------------------------------------------------- sky
Vec3 Sky::colour(Vec3 d) const {
    float up = std::max(d.y, 0.f), toSun = std::max(dot(d, sunDirection), 0.f);
    Vec3 c = mix(horizon, zenith, std::pow(up, 0.55f));
    return c + sunColour * (0.035f * std::pow(toSun, 8.f) + 0.09f * std::pow(toSun, 90.f));  // haze around the sun
}

// ---------------------------------------------------------------- world
World::World(const Config& c) {
    seed_ = int(c.number("seed", 7)); buildings_ = int(c.number("buildings", 260)); trees_ = int(c.number("trees", 900));
    detail_ = int(c.number("terrain_detail", 180)); carriages_ = int(c.number("train_carriages", 5));
    railRadius_ = c.number("rail_radius", 30); trainSpeed_ = c.number("train_speed", 5); towerHeight_ = c.number("tower_height", 17);
    gearSpeed_ = c.number("gear_speed", 0.6f); hills_ = c.number("hill_height", 17);

    float az = c.number("sun_azimuth", 215) * kPi / 180, el = c.number("sun_elevation", 21) * kPi / 180;
    sky_.sunDirection = {std::cos(el) * std::cos(az), std::sin(el), std::cos(el) * std::sin(az)};
    sky_.sunColour = c.vec3("sun_colour", {11.f, 7.6f, 4.6f}); sky_.sunRadius = c.number("sun_radius", 0.02f);
    sky_.zenith = c.vec3("sky_zenith", {0.10f, 0.23f, 0.52f}); sky_.horizon = c.vec3("sky_horizon", {0.80f, 0.60f, 0.42f});

    auto add = [&](const char* name, Vec3 col, float rough, float metal = 0, float glow = 0, float ripple = 0) {
        materials_.push_back({name, c.vec3(std::string("colour_") + name, col), c.number(std::string("roughness_") + name, rough), metal, glow, ripple});
    };
    add("grass", {0.17f, 0.24f, 0.08f}, 0.95f); add("rock", {0.33f, 0.30f, 0.27f}, 0.95f); add("sand", {0.62f, 0.52f, 0.37f}, 0.95f);
    add("stone", {0.58f, 0.53f, 0.45f}, 0.85f); add("plaster", {0.80f, 0.74f, 0.64f}, 0.85f); add("roof", {0.47f, 0.17f, 0.09f}, 0.7f);
    add("copper", {0.86f, 0.44f, 0.27f}, 0.32f, 1); add("brass", {0.93f, 0.69f, 0.32f}, 0.20f, 1); add("steel", {0.62f, 0.65f, 0.70f}, 0.28f, 1);
    add("glass", {0.05f, 0.09f, 0.14f}, 0.05f); add("window", {1.0f, 0.62f, 0.26f}, 0.4f, 0, c.number("window_glow", 1.6f)); add("wood", {0.26f, 0.16f, 0.09f}, 0.8f);
    add("leaf", {0.08f, 0.17f, 0.06f}, 0.9f); add("water", {0.02f, 0.10f, 0.13f}, 0.03f, 0, 0, c.number("water_ripple", 0.05f)); add("road", {0.30f, 0.27f, 0.24f}, 0.9f);

    terrain(); water(); town(); tower(); railway(); forest();
}

float World::height(float x, float z) const {
    float r = std::sqrt(x * x + z * z), shore = 1 - smoothstep(38, 60, r + 9 * fbm(x * 0.07f, z * 0.07f, 3, seed_));
    float away = smoothstep(26, 44, r), back = smoothstep(-0.3f, 0.8f, (x * 0.35f + z * 0.94f) / std::max(r, 1.f));  // hills stand behind the town
    float h = 2.2f + away * back * hills_ * (0.25f + 1.2f * fbm(x * 0.06f, z * 0.06f, 5, seed_ + 20)) + away * 1.2f * noise2(x * 0.3f, z * 0.3f, seed_ + 5);
    return h * shore - 3.0f * (1 - shore);
}

void World::terrain() {
    const float size = 66; const int n = detail_;
    auto p = [&](int i, int j) { float x = -size + 2 * size * i / n, z = -size + 2 * size * j / n; return Vec3(x, height(x, z), z); };
    for (int j = 0; j < n; ++j) for (int i = 0; i < n; ++i) {
        Vec3 a = p(i, j), b = p(i + 1, j), c = p(i, j + 1), d = p(i + 1, j + 1);
        if (std::max(std::max(a.y, b.y), std::max(c.y, d.y)) < -0.6f) continue;  // under water, never seen
        auto choose = [&](Vec3 u, Vec3 v, Vec3 w) {
            float slope = normalize(cross(v - u, w - u)).y, h = (u.y + v.y + w.y) / 3, r = length(Vec3(u.x, 0, u.z));
            if (h < 0.75f) return int(kSand);
            if (std::abs(slope) < 0.80f) return int(kRock);
            return r < 26 ? int(kRoad) : int(kGrass);
        };
        still_.tri(a, c, b, choose(a, c, b)); still_.tri(b, c, d, choose(b, c, d));
    }
}

void World::water() { const float s = 900; still_.quad({-s, 0, -s}, {-s, 0, s}, {s, 0, s}, {s, 0, -s}, kWater); }

void World::town() {
    // Houses stand on rings around the square, with streets between the rings and four avenues to the centre.
    int made = 0;
    for (int ring = 0; ring < 7 && made < buildings_; ++ring) {
        float radius = 8.2f + ring * 2.7f; int slots = int(2 * kPi * radius / 1.9f);
        for (int i = 0; i < slots && made < buildings_; ++i) {
            float a = 2 * kPi * (i + 0.5f * (ring & 1)) / slots, turn = std::fmod(a + kPi / 8, kPi / 2) - kPi / 8;
            if (std::abs(turn) * radius < 1.15f || hash01(ring, i, seed_) < 0.06f) continue;  // an avenue, or a garden
            float x = std::cos(a) * radius, z = std::sin(a) * radius, y = height(x, z);
            float w = 0.62f + 0.25f * hash01(ring, i, seed_ + 1), d = 0.66f + 0.3f * hash01(ring, i, seed_ + 2);
            float h = 1.3f + 2.6f * hash01(ring, i, seed_ + 3) * (1.25f - ring * 0.1f);
            int wall = hash01(ring, i, seed_ + 4) < 0.7f ? kPlaster : kStone;
            Mesh m = box({0, h / 2 - 0.4f, 0}, {d, h / 2 + 0.4f, w}, wall);
            m.append(box({0, h + 0.04f, 0}, {d + 0.09f, 0.05f, w + 0.09f}, kStone));  // cornice
            if (hash01(ring, i, seed_ + 5) < 0.12f) m.append(cylinder({0, h, 0}, std::min(w, d) * 0.8f, 0, 1.5f, 10, kCopper));
            else m.append(roof({0, h + 0.08f, 0}, d + 0.12f, w + 0.12f, 0.55f + 0.35f * hash01(ring, i, seed_ + 6), kRoofTile));
            for (int f = 0; f < int(h / 0.75f); ++f) for (int s = -1; s <= 1; s += 2) for (int e = -1; e <= 1; e += 2) {  // windows
                int lit = hash01(i * 7 + f, ring * 3 + s, e + seed_) < 0.35f ? kWindow : kGlass; float wy = 0.45f + f * 0.75f;
                m.append(box({e * (d + 0.005f), wy, s * w * 0.45f}, {0.02f, 0.17f, 0.10f}, lit));
                m.append(box({s * d * 0.45f, wy, e * (w + 0.005f)}, {0.10f, 0.17f, 0.02f}, lit));
            }
            still_.append(transformed(m, Transform::translate({x, y, z}) * Transform::rotate({0, 1, 0}, -a)));
            ++made;
        }
    }
}

void World::tower() {
    const float y = height(0, 0), H = towerHeight_;
    still_.append(cylinder({0, y - 1, 0}, 5.6f, 5.3f, 1.4f, 48, kStone)); still_.append(cylinder({0, y, 0}, 4.3f, 4.1f, 0.9f, 48, kStone));
    still_.append(cylinder({0, y + 0.8f, 0}, 2.3f, 1.75f, H * 0.62f, 12, kPlaster));
    for (int i = 0; i < 12; ++i) {  // brass ribs and tall windows
        float a = 2 * kPi * i / 12; Transform t = Transform::translate({0, y, 0}) * Transform::rotate({0, 1, 0}, -a);
        still_.append(transformed(box({2.06f, H * 0.33f + 0.8f, 0}, {0.17f, H * 0.31f, 0.09f}, kBrass), t));
        Transform w = Transform::translate({0, y, 0}) * Transform::rotate({0, 1, 0}, -a - kPi / 12);
        for (int f = 0; f < 4; ++f) still_.append(transformed(box({2.12f - 0.09f * f, 2.4f + f * H * 0.13f, 0}, {0.06f, 0.55f, 0.16f}, f % 2 ? kGlass : kWindow), w));
    }
    const float g = y + 0.8f + H * 0.62f;
    still_.append(cylinder({0, g, 0}, 2.5f, 2.5f, 0.35f, 32, kBrass)); still_.append(cylinder({0, g + 0.35f, 0}, 1.5f, 1.3f, 1.9f, 16, kStone));
    still_.append(dome({0, g + 2.2f, 0}, 1.55f, 32, 10, kCopper)); still_.append(cylinder({0, g + 3.6f, 0}, 0.12f, 0.02f, 2.6f, 8, kBrass));
    // Moving parts. Neighbouring gears turn in opposite directions, at speeds set by their tooth counts.
    parts_.push_back({gear(3.3f, 0.35f, 36, 0.28f, kBrass), {0, 1, 0}, gearSpeed_ * 0.5f, 0, Transform::translate({0, y + 1.6f, 0})});
    for (int i = 0; i < 4; ++i) {
        float a = kPi / 4 + kPi / 2 * i, d = 3.3f + 0.28f + 1.1f;
        parts_.push_back({gear(1.1f, 0.35f, 12, 0.28f, i % 2 ? kSteel : kCopper), {0, 1, 0}, -gearSpeed_ * 1.5f, a, Transform::translate({std::cos(a) * d, y + 1.6f, std::sin(a) * d})});
        still_.append(cylinder({std::cos(a) * d, y - 0.5f, std::sin(a) * d}, 0.2f, 0.2f, 2.5f, 10, kSteel));
    }
    const float ringY = g + 4.0f;  // an armillary sphere: rings that turn on different axes
    parts_.push_back({torus(2.7f, 0.09f, 72, 8, kBrass), {1, 0, 0.2f}, gearSpeed_, 0.4f, Transform::translate({0, ringY, 0})});
    parts_.push_back({torus(2.35f, 0.08f, 72, 8, kCopper), {0.2f, 0, 1}, -gearSpeed_ * 1.3f, 1.1f, Transform::translate({0, ringY, 0})});
    parts_.push_back({torus(2.0f, 0.07f, 72, 8, kSteel), {1, 0.3f, 1}, gearSpeed_ * 1.7f, 2.0f, Transform::translate({0, ringY, 0})});
    parts_.push_back({transformed(dome({0, 0, 0}, 0.5f, 20, 8, kWindow), Transform::scale(1)), {0, 1, 0}, 0.2f, 0, Transform::translate({0, ringY, 0})});
}

void World::railway() {
    const float R = railRadius_, y = height(0, 0) + 2.6f; const int n = 120;
    for (int i = 0; i < n; ++i) {
        float a = 2 * kPi * i / n; Transform t = Transform::rotate({0, 1, 0}, -a); float half = kPi * R / n * 1.04f;
        still_.append(transformed(box({R, y - 0.18f, 0}, {0.75f, 0.16f, half}, kStone), t));
        for (int s = -1; s <= 1; s += 2) still_.append(transformed(box({R + s * 0.36f, y + 0.02f, 0}, {0.04f, 0.05f, half}, kSteel), t));
        if (i % 3 == 0) { float g = height(R * std::cos(a), R * std::sin(a)); still_.append(transformed(box({R, (g + y) / 2 - 0.7f, 0}, {0.42f, (y - g) / 2 + 0.5f, 0.3f}, kStone), t)); }
    }
    carriage_ = box({0, 0.62f, 0}, {0.46f, 0.42f, 1.15f}, kSteel);
    carriage_.append(box({0, 0.72f, 0}, {0.47f, 0.15f, 1.0f}, kWindow)); carriage_.append(box({0, 1.07f, 0}, {0.38f, 0.05f, 1.1f}, kBrass)); carriage_.append(box({0, 0.15f, 0}, {0.36f, 0.09f, 1.0f}, kGlass));
}

void World::forest() {
    for (int i = 0, made = 0; i < trees_ * 12 && made < trees_; ++i) {
        float a = 2 * kPi * hash01(i, 1, seed_), r = 27 + 28 * hash01(i, 2, seed_), x = r * std::cos(a), z = r * std::sin(a), y = height(x, z);
        float e = 0.6f, slope = std::abs(height(x + e, z) - y) + std::abs(height(x, z + e) - y);
        if (y < 1.2f || slope > 0.75f || std::abs(r - railRadius_) < 1.7f || fbm(x * 0.11f, z * 0.11f, 3, seed_ + 40) < 0.38f) continue;
        still_.append(tree({x, y, z}, 1.1f + 1.4f * hash01(i, 3, seed_), i, kWood, kLeaf)); ++made;
    }
}

std::vector<Triangle> World::at(float seconds) const {
    std::vector<Triangle> r = still_.tris;
    auto add = [&](const Mesh& m) { r.insert(r.end(), m.tris.begin(), m.tris.end()); };
    for (const Part& p : parts_) add(transformed(p.mesh, p.place * Transform::rotate(p.axis, p.phase + p.speed * seconds)));
    const float y = height(0, 0) + 2.65f;
    for (int i = 0; i < carriages_; ++i) {
        float a = (trainSpeed_ * seconds - 2.5f * i) / railRadius_ + 3.6f;
        add(transformed(carriage_, Transform::translate({railRadius_ * std::cos(a), y, railRadius_ * std::sin(a)}) * Transform::rotate({0, 1, 0}, -a)));
    }
    return r;
}

}  // namespace p3

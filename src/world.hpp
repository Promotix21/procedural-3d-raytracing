// The procedural world: a small island with a town, a clock tower, turning gears and a train.
#pragma once
#include <map>
#include <string>
#include <vector>
#include "mesh.hpp"

namespace p3 {

// Plain "key = value" text files. '#' starts a comment. Unknown keys are reported, so typing mistakes are found.
class Config {
public:
    bool load(const std::string& path, std::string* error = nullptr);
    void set(const std::string& key, const std::string& value) { values_[key] = value; }
    float number(const std::string& key, float fallback) const;
    Vec3 vec3(const std::string& key, Vec3 fallback) const;
    std::string text(const std::string& key, const std::string& fallback) const;
    std::vector<std::string> list(const std::string& key) const;  // for keys that may repeat, such as "camera"
    std::vector<std::string> unused() const;

private:
    std::map<std::string, std::string> values_;
    std::map<std::string, std::vector<std::string>> lists_;
    mutable std::map<std::string, bool> used_;
};

struct Material {
    std::string name;
    Vec3 colour{0.5f};
    float roughness = 0.8f;  // 0 = mirror, 1 = chalk
    float metal = 0;         // 1 = metal: the reflection takes the material's colour
    float glow = 0;          // light given off, in multiples of the colour
    float ripple = 0;        // strength of the water ripples
};
enum MaterialId { kGrass, kRock, kSand, kStone, kPlaster, kRoofTile, kCopper, kBrass, kSteel, kGlass, kWindow, kWood, kLeaf, kWater, kRoad, kMaterialCount };

struct Sky {
    Vec3 sunDirection, sunColour, zenith, horizon;
    float sunRadius = 0.02f;                // angular radius in radians: larger gives softer shadows
    Vec3 colour(Vec3 direction) const;      // the sky without the sun disc
};

class World {
public:
    explicit World(const Config& c);
    std::vector<Triangle> at(float seconds) const;  // all triangles, with the moving parts in place for this moment
    const std::vector<Material>& materials() const { return materials_; }
    const Sky& sky() const { return sky_; }
    float height(float x, float z) const;           // ground height

private:
    struct Part { Mesh mesh; Vec3 axis; float speed, phase; Transform place; };  // turns around "axis", then moves to "place"
    void terrain(); void town(); void tower(); void railway(); void forest(); void water();
    Mesh still_; std::vector<Part> parts_; Mesh carriage_;
    std::vector<Material> materials_; Sky sky_;
    int seed_, buildings_, trees_, detail_, carriages_;
    float railRadius_, trainSpeed_, towerHeight_, gearSpeed_, hills_;
};

}  // namespace p3

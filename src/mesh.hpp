// Procedural geometry. Everything in the world is made of triangles written by these functions; no model files.
#pragma once
#include <vector>
#include "vec.hpp"

namespace p3 {

struct Triangle {
    Vec3 a, b, c;
    int material = 0;
};

struct Mesh {
    std::vector<Triangle> tris;
    void tri(Vec3 a, Vec3 b, Vec3 c, int m) { tris.push_back({a, b, c, m}); }
    void quad(Vec3 a, Vec3 b, Vec3 c, Vec3 d, int m) { tri(a, b, c, m); tri(a, c, d, m); }
    void append(const Mesh& o) { tris.insert(tris.end(), o.tris.begin(), o.tris.end()); }
};

// Rotation, then uniform scale, then translation.
struct Transform {
    Vec3 x{1, 0, 0}, y{0, 1, 0}, z{0, 0, 1}, t{0, 0, 0};
    Vec3 operator()(Vec3 p) const { return x * p.x + y * p.y + z * p.z + t; }
    static Transform translate(Vec3 t);
    static Transform rotate(Vec3 axis, float angle);  // radians
    static Transform scale(float s);
};
Transform operator*(const Transform& a, const Transform& b);  // apply b, then a
Mesh transformed(const Mesh& m, const Transform& t);

Mesh box(Vec3 centre, Vec3 half, int material);
Mesh cylinder(Vec3 base, float r0, float r1, float height, int sides, int material, bool caps = true);  // r1 = 0 gives a cone
Mesh dome(Vec3 base, float radius, int sides, int rings, int material);
Mesh torus(float radius, float tube, int segments, int sides, int material);          // around the y axis
Mesh gear(float radius, float thickness, int teeth, float toothDepth, int material);  // around the y axis, with a hub hole
Mesh roof(Vec3 centre, float halfX, float halfZ, float height, int material);         // hipped roof
Mesh tree(Vec3 base, float height, int seed, int trunk, int leaves);

}  // namespace p3

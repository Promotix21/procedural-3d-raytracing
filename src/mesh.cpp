#include "mesh.hpp"

namespace p3 {

Transform Transform::translate(Vec3 t) { Transform r; r.t = t; return r; }
Transform Transform::scale(float s) { Transform r; r.x = {s, 0, 0}; r.y = {0, s, 0}; r.z = {0, 0, s}; return r; }
Transform Transform::rotate(Vec3 k, float a) {
    k = normalize(k);
    float c = std::cos(a), s = std::sin(a);
    auto turn = [&](Vec3 v) { return v * c + cross(k, v) * s + k * (dot(k, v) * (1 - c)); };  // Rodrigues' formula
    Transform r; r.x = turn({1, 0, 0}); r.y = turn({0, 1, 0}); r.z = turn({0, 0, 1});
    return r;
}
Transform operator*(const Transform& a, const Transform& b) {
    Transform r;
    Vec3 o = a(Vec3(0));
    r.x = a(b.x) - o; r.y = a(b.y) - o; r.z = a(b.z) - o; r.t = a(b.t);
    return r;
}
Mesh transformed(const Mesh& m, const Transform& t) {
    Mesh r; r.tris.reserve(m.tris.size());
    for (const Triangle& q : m.tris) r.tris.push_back({t(q.a), t(q.b), t(q.c), q.material});
    return r;
}

Mesh box(Vec3 c, Vec3 h, int m) {
    Mesh r; Vec3 p[8];
    for (int i = 0; i < 8; ++i) p[i] = c + Vec3(i & 1 ? h.x : -h.x, i & 2 ? h.y : -h.y, i & 4 ? h.z : -h.z);
    r.quad(p[0], p[2], p[3], p[1], m); r.quad(p[4], p[5], p[7], p[6], m);
    r.quad(p[0], p[4], p[6], p[2], m); r.quad(p[1], p[3], p[7], p[5], m);
    r.quad(p[2], p[6], p[7], p[3], m); r.quad(p[0], p[1], p[5], p[4], m);
    return r;
}

Mesh cylinder(Vec3 b, float r0, float r1, float h, int n, int m, bool caps) {
    Mesh r; Vec3 top = b + Vec3(0, h, 0);
    for (int i = 0; i < n; ++i) {
        float a0 = 2 * kPi * i / n, a1 = 2 * kPi * (i + 1) / n;
        Vec3 d0(std::cos(a0), 0, std::sin(a0)), d1(std::cos(a1), 0, std::sin(a1));
        r.tri(b + d0 * r0, top + d0 * r1, b + d1 * r0, m);
        if (r1 > 0) r.tri(top + d0 * r1, top + d1 * r1, b + d1 * r0, m);
        if (caps && r1 > 0) r.tri(top, top + d1 * r1, top + d0 * r1, m);
        if (caps) r.tri(b, b + d0 * r0, b + d1 * r0, m);
    }
    return r;
}

Mesh dome(Vec3 b, float R, int n, int rings, int m) {
    Mesh r;
    auto p = [&](int i, int j) {
        float a = 2 * kPi * i / n, e = 0.5f * kPi * j / rings;
        return b + Vec3(std::cos(a) * std::cos(e), std::sin(e), std::sin(a) * std::cos(e)) * R;
    };
    for (int j = 0; j < rings; ++j)
        for (int i = 0; i < n; ++i) {
            r.tri(p(i, j), p(i, j + 1), p(i + 1, j), m);
            if (j + 1 < rings) r.tri(p(i, j + 1), p(i + 1, j + 1), p(i + 1, j), m);
        }
    return r;
}

Mesh torus(float R, float tube, int seg, int sides, int m) {
    Mesh r;
    auto p = [&](int i, int j) {
        float a = 2 * kPi * i / seg, b = 2 * kPi * j / sides, q = R + tube * std::cos(b);
        return Vec3(std::cos(a) * q, tube * std::sin(b), std::sin(a) * q);
    };
    for (int i = 0; i < seg; ++i)
        for (int j = 0; j < sides; ++j) r.quad(p(i, j), p(i, j + 1), p(i + 1, j + 1), p(i + 1, j), m);
    return r;
}

Mesh gear(float R, float th, int teeth, float depth, int m) {
    // The outline steps between two radii; a ring of quads joins it to the hub hole.
    std::vector<Vec3> outline;
    for (int i = 0; i < teeth; ++i) {
        const float step = 2 * kPi / teeth, at[4] = {0.05f, 0.18f, 0.42f, 0.55f}, rad[4] = {R, R + depth, R + depth, R};
        for (int k = 0; k < 4; ++k) { float a = (i + at[k]) * step; outline.push_back({std::cos(a) * rad[k], 0, std::sin(a) * rad[k]}); }
    }
    Mesh r; const Vec3 up(0, th * 0.5f, 0); const int n = int(outline.size()); const float hole = R * 0.62f;
    for (int i = 0; i < n; ++i) {
        Vec3 a = outline[i], b = outline[(i + 1) % n], ia = normalize(a) * hole, ib = normalize(b) * hole;
        r.quad(a + up, ia + up, ib + up, b + up, m); r.quad(a - up, b - up, ib - up, ia - up, m);
        r.quad(a - up, a + up, b + up, b - up, m); r.quad(ia - up, ib - up, ib + up, ia + up, m);
    }
    for (int k = 0; k < 3; ++k)  // spokes
        r.append(transformed(box({hole * 0.5f, 0, 0}, {hole * 0.52f, th * 0.35f, R * 0.07f}, m), Transform::rotate({0, 1, 0}, 2 * kPi * k / 3)));
    r.append(cylinder({0, -th * 0.8f, 0}, R * 0.16f, R * 0.16f, th * 1.6f, 16, m));
    return r;
}

Mesh roof(Vec3 c, float hx, float hz, float h, int m) {
    Mesh r; bool alongX = hx > hz; float ridge = std::abs(hx - hz);
    Vec3 a = c + Vec3(-hx, 0, -hz), b = c + Vec3(hx, 0, -hz), d = c + Vec3(hx, 0, hz), e = c + Vec3(-hx, 0, hz);
    Vec3 p = c + (alongX ? Vec3(-ridge, h, 0) : Vec3(0, h, -ridge)), q = c + (alongX ? Vec3(ridge, h, 0) : Vec3(0, h, ridge));
    if (alongX) { r.quad(a, p, q, b, m); r.tri(b, q, d, m); r.quad(d, q, p, e, m); r.tri(e, p, a, m); }
    else { r.tri(a, p, b, m); r.quad(b, p, q, d, m); r.tri(d, q, e, m); r.quad(e, q, p, a, m); }
    return r;
}

Mesh tree(Vec3 b, float h, int seed, int trunk, int leaves) {
    Mesh r = cylinder(b - Vec3(0, 0.3f, 0), h * 0.05f, h * 0.03f, h * 0.35f, 5, trunk, false);
    for (int i = 0; i < 4; ++i) {
        float u = i / 4.f, w = h * (0.26f - 0.17f * u) * (0.85f + 0.3f * hash01(seed, i));
        r.append(cylinder(b + Vec3(0, h * (0.18f + 0.62f * u), 0), w, 0, h * 0.36f, 7, leaves));
    }
    return r;
}

}  // namespace p3

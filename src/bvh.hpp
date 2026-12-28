// Bounding volume hierarchy: the search tree that makes ray tracing practical.
// Without it, every ray would have to be tested against every triangle.
#pragma once
#include <vector>
#include "mesh.hpp"

namespace p3 {

struct Ray {
    Vec3 o, d;
    float tmin = 1e-3f, tmax = 1e30f;
};
struct Hit {
    float t = 1e30f, u = 0, v = 0;
    int tri = -1;
    explicit operator bool() const { return tri >= 0; }
};

class Bvh {
public:
    void build(const std::vector<Triangle>& triangles);
    Hit closest(const Ray& ray) const;    // what does this ray see first?
    bool occluded(const Ray& ray) const;  // is anything in the way? (stops at the first hit)
    const Triangle& triangle(int i) const { return tris_[i]; }
    size_t triangleCount() const { return tris_.size(); }
    size_t nodeCount() const { return nodes_.size(); }

private:
    struct Node { Vec3 lo; int first; Vec3 hi; int count; };  // count > 0: leaf. Otherwise first = left child, right child follows it.
    std::vector<Node> nodes_;
    std::vector<Triangle> tris_;
};

bool intersect(const Triangle& t, const Ray& r, float tmax, Hit& hit);  // Moeller-Trumbore test

}  // namespace p3

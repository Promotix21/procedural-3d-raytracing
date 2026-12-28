#include "bvh.hpp"
#include <numeric>

namespace p3 {

bool intersect(const Triangle& q, const Ray& r, float tmax, Hit& hit) {
    Vec3 e1 = q.b - q.a, e2 = q.c - q.a, p = cross(r.d, e2);
    float det = dot(e1, p);
    if (std::abs(det) < 1e-12f) return false;
    float inv = 1.f / det;
    Vec3 s = r.o - q.a;
    float u = dot(s, p) * inv;
    if (u < 0 || u > 1) return false;
    Vec3 k = cross(s, e1);
    float v = dot(r.d, k) * inv;
    if (v < 0 || u + v > 1) return false;
    float t = dot(e2, k) * inv;
    if (t <= r.tmin || t >= tmax) return false;
    hit.t = t; hit.u = u; hit.v = v;
    return true;
}

namespace {
float area(Vec3 lo, Vec3 hi) { Vec3 d = hi - lo; return d.x * d.y + d.y * d.z + d.z * d.x; }

// Distance at which the ray enters the box, or a huge number if it misses.
inline float enter(Vec3 lo, Vec3 hi, Vec3 o, Vec3 inv, float tmin, float tmax) {
    float x0 = (lo.x - o.x) * inv.x, x1 = (hi.x - o.x) * inv.x, y0 = (lo.y - o.y) * inv.y, y1 = (hi.y - o.y) * inv.y,
          z0 = (lo.z - o.z) * inv.z, z1 = (hi.z - o.z) * inv.z;
    float a = std::max(std::max(std::min(x0, x1), std::min(y0, y1)), std::max(std::min(z0, z1), tmin));
    float b = std::min(std::min(std::max(x0, x1), std::max(y0, y1)), std::min(std::max(z0, z1), tmax));
    return a <= b ? a : 1e30f;
}
Vec3 inverse(Vec3 d) {
    auto f = [](float v) { return std::abs(v) > 1e-12f ? 1.f / v : (v < 0 ? -1e12f : 1e12f); };
    return {f(d.x), f(d.y), f(d.z)};
}
}  // namespace

void Bvh::build(const std::vector<Triangle>& in) {
    const int n = int(in.size());
    nodes_.clear(); tris_.clear();
    if (!n) return;
    std::vector<Vec3> lo(n), hi(n), mid(n);
    for (int i = 0; i < n; ++i) {
        lo[i] = vmin(in[i].a, vmin(in[i].b, in[i].c)); hi[i] = vmax(in[i].a, vmax(in[i].b, in[i].c));
        mid[i] = (lo[i] + hi[i]) * 0.5f;
    }
    std::vector<int> id(n);
    std::iota(id.begin(), id.end(), 0);
    nodes_.reserve(2 * n);
    nodes_.push_back({{}, 0, {}, n});
    std::vector<int> todo{0};
    constexpr int kBins = 16;
    while (!todo.empty()) {
        const int at = todo.back(); todo.pop_back();
        const int first = nodes_[at].first, count = nodes_[at].count;
        Vec3 bl(1e30f), bh(-1e30f), cl(1e30f), ch(-1e30f);
        for (int i = first; i < first + count; ++i) {
            bl = vmin(bl, lo[id[i]]); bh = vmax(bh, hi[id[i]]);
            cl = vmin(cl, mid[id[i]]); ch = vmax(ch, mid[id[i]]);
        }
        nodes_[at].lo = bl; nodes_[at].hi = bh;
        if (count <= 2) continue;
        // Surface area heuristic: pick the split for which a random ray is expected to do the least work.
        float best = float(count) * area(bl, bh); int axis = -1, split = 0;
        for (int ax = 0; ax < 3; ++ax) {
            const float width = ch[ax] - cl[ax];
            if (width < 1e-6f) continue;
            struct Bin { Vec3 lo{1e30f}, hi{-1e30f}; int n = 0; } bin[kBins];
            for (int i = first; i < first + count; ++i) {
                Bin& b = bin[std::min(kBins - 1, int((mid[id[i]][ax] - cl[ax]) / width * kBins))];
                b.lo = vmin(b.lo, lo[id[i]]); b.hi = vmax(b.hi, hi[id[i]]); ++b.n;
            }
            float right[kBins]; Vec3 l(1e30f), h(-1e30f); int c = 0;
            for (int k = kBins - 1; k > 0; --k) { l = vmin(l, bin[k].lo); h = vmax(h, bin[k].hi); c += bin[k].n; right[k] = c ? c * area(l, h) : 0; }
            l = Vec3(1e30f); h = Vec3(-1e30f); c = 0;
            for (int k = 0; k < kBins - 1; ++k) {
                l = vmin(l, bin[k].lo); h = vmax(h, bin[k].hi); c += bin[k].n;
                if (!c || c == count) continue;
                float cost = c * area(l, h) + right[k + 1] + 0.5f * area(bl, bh);
                if (cost < best) { best = cost; axis = ax; split = k; }
            }
        }
        if (axis < 0) continue;  // splitting would not pay: keep the leaf
        const float a0 = cl[axis], width = ch[axis] - a0;
        auto* m = std::partition(id.data() + first, id.data() + first + count,
                                 [&](int i) { return std::min(kBins - 1, int((mid[i][axis] - a0) / width * kBins)) <= split; });
        const int leftCount = int(m - (id.data() + first)), child = int(nodes_.size());
        nodes_.push_back({{}, first, {}, leftCount});
        nodes_.push_back({{}, first + leftCount, {}, count - leftCount});
        nodes_[at].first = child; nodes_[at].count = 0;
        todo.push_back(child); todo.push_back(child + 1);
    }
    tris_.reserve(n);
    for (int i : id) tris_.push_back(in[i]);
}

Hit Bvh::closest(const Ray& r) const {
    Hit best; best.t = r.tmax;
    if (nodes_.empty()) return best;
    const Vec3 inv = inverse(r.d);
    int stack[96], top = 0; stack[top++] = 0;
    while (top) {
        const Node& n = nodes_[stack[--top]];
        if (enter(n.lo, n.hi, r.o, inv, r.tmin, best.t) >= 1e30f) continue;
        if (n.count) {
            for (int i = n.first; i < n.first + n.count; ++i)
                if (intersect(tris_[i], r, best.t, best)) best.tri = i;
        } else {  // visit the nearer child first
            const Node &a = nodes_[n.first], &b = nodes_[n.first + 1];
            float ta = enter(a.lo, a.hi, r.o, inv, r.tmin, best.t), tb = enter(b.lo, b.hi, r.o, inv, r.tmin, best.t);
            int near = n.first, far = n.first + 1;
            if (tb < ta) { std::swap(near, far); std::swap(ta, tb); }
            if (tb < 1e30f) stack[top++] = far;
            if (ta < 1e30f) stack[top++] = near;
        }
    }
    return best;
}

bool Bvh::occluded(const Ray& r) const {
    if (nodes_.empty()) return false;
    const Vec3 inv = inverse(r.d);
    int stack[96], top = 0; stack[top++] = 0; Hit h;
    while (top) {
        const Node& n = nodes_[stack[--top]];
        if (enter(n.lo, n.hi, r.o, inv, r.tmin, r.tmax) >= 1e30f) continue;
        if (n.count) {
            for (int i = n.first; i < n.first + n.count; ++i) if (intersect(tris_[i], r, r.tmax, h)) return true;
        } else { stack[top++] = n.first; stack[top++] = n.first + 1; }
    }
    return false;
}

}  // namespace p3

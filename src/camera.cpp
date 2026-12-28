#include "camera.hpp"
#include <sstream>
#include <stdexcept>

namespace p3 {

CameraPath::CameraPath(const Config& c) {
    for (const std::string& line : c.list("camera")) {
        std::istringstream s(line); CameraKey k;
        if (!(s >> k.time >> k.eye.x >> k.eye.y >> k.eye.z >> k.target.x >> k.target.y >> k.target.z >> k.fov)) throw std::runtime_error("bad camera line: " + line);
        if (!keys_.empty() && k.time <= keys_.back().time) throw std::runtime_error("camera times must increase: " + line);
        keys_.push_back(k);
    }
    if (keys_.empty()) throw std::runtime_error("the configuration has no camera line");
}

CameraKey CameraPath::at(float t) const {
    const int n = int(keys_.size());
    if (t <= keys_.front().time) return keys_.front();
    if (t >= keys_.back().time) return keys_.back();
    int i = 0; while (keys_[i + 1].time < t) ++i;
    const CameraKey &a = keys_[std::max(i - 1, 0)], &b = keys_[i], &c = keys_[i + 1], &d = keys_[std::min(i + 2, n - 1)];
    const float h = c.time - b.time, u = (t - b.time) / h, u2 = u * u, u3 = u2 * u;
    // Hermite form. The tangents take uneven key spacing into account, so the speed does not jump at a key.
    auto curve = [&](Vec3 pa, Vec3 pb, Vec3 pc, Vec3 pd) {
        Vec3 m0 = i > 0 ? (pc - pa) * (h / (c.time - a.time)) : Vec3(0), m1 = i + 2 < n ? (pd - pb) * (h / (d.time - b.time)) : Vec3(0);
        return pb * (2 * u3 - 3 * u2 + 1) + m0 * (u3 - 2 * u2 + u) + pc * (-2 * u3 + 3 * u2) + m1 * (u3 - u2);
    };
    return {t, curve(a.eye, b.eye, c.eye, d.eye), curve(a.target, b.target, c.target, d.target), curve(a.fov, b.fov, c.fov, d.fov).x};
}

Camera CameraPath::camera(float t) const {
    CameraKey k = at(t); Camera r;
    r.eye = k.eye; r.forward = normalize(k.target - k.eye); r.right = normalize(cross(r.forward, {0, 1, 0})); r.up = cross(r.right, r.forward);
    r.tanHalf = std::tan(k.fov * kPi / 360);
    return r;
}

float clearance(const Bvh& bvh, Vec3 eye) {
    float best = 1e30f;
    for (int x = -1; x <= 1; ++x) for (int y = -1; y <= 1; ++y) for (int z = -1; z <= 1; ++z)
        if (x || y || z) best = std::min(best, bvh.closest({eye, normalize(Vec3(float(x), float(y), float(z)))}).t);
    return best;
}

}  // namespace p3

// Camera path: a few key positions, joined by a smooth curve.
#pragma once
#include <string>
#include <vector>
#include "bvh.hpp"
#include "world.hpp"

namespace p3 {

struct CameraKey { float time; Vec3 eye, target; float fov; };  // seconds, position, look-at point, vertical field of view in degrees

struct Camera {
    Vec3 eye, right, up, forward;
    float tanHalf = 0.5f;
    Ray ray(float px, float py, int width, int height) const {  // px, py in pixels, (0, 0) at the top left
        float x = (2 * px / width - 1) * tanHalf * width / height, y = (1 - 2 * py / height) * tanHalf;
        return {eye, normalize(forward + right * x + up * y)};
    }
};

class CameraPath {
public:
    explicit CameraPath(const Config& c);  // reads every "camera = time  ex ey ez  tx ty tz  fov" line
    CameraKey at(float seconds) const;     // Catmull-Rom spline through the keys, with an even start and end
    Camera camera(float seconds) const;
    float duration() const { return keys_.back().time; }

private:
    std::vector<CameraKey> keys_;
};

// The smallest distance from the camera to any surface, tested in 26 directions. Finds cameras that fly through walls.
float clearance(const Bvh& bvh, Vec3 eye);

}  // namespace p3

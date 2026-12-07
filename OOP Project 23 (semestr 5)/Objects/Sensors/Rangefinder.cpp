#include "Rangefinder.h"
#include <cmath>

Rangefinder::Rangefinder(Vec3 f, Vec3 dir, Vec3 u, int w, int h, double fov_rad)
    : ProjectiveCamera(f, dir, u, w, h, fov_rad) {
}

double Rangefinder::getDistance(const Vec3& point) const {
    Vec3 offset = point - getFocus();
    return std::hypot(offset.x, offset.y, offset.z);
}

double Rangefinder::operator[](const Vec3& point) const {
    return getDistance(point);
}

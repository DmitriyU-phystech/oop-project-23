#include "ProjectiveCamera.h"
#include <cmath>

ProjectiveCamera::ProjectiveCamera(Vec3 f, Vec3 dir, Vec3 u, int w, int h, double fov_rad)
    : focus(f), forward(normalize(dir)), width(w), height(h), fov(fov_rad) {
    Vec3 up = normalize(u);
    validOrientation = dot(forward, forward) > 0.0 && dot(up, up) > 0.0
        && std::fabs(dot(forward, up)) <= 1e-6;
    right = normalize(cross(up, forward));
    trueUp = cross(forward, right);
}

double ProjectiveCamera::focalLength() const {
    return (width / 2.0) / std::tan(fov / 2.0);
}

Vec3 ProjectiveCamera::getFocus() const {
    return focus;
}

Vec3 ProjectiveCamera::frameCoordinates(const Vec3& offset) const {
    return { dot(offset, right), dot(offset, trueUp), dot(offset, forward) };
}

Vec3 ProjectiveCamera::frameVector(double x, double y, double z) const {
    return {
        x * right.x + y * trueUp.x + z * forward.x,
        x * right.y + y * trueUp.y + z * forward.y,
        x * right.z + y * trueUp.z + z * forward.z
    };
}

bool ProjectiveCamera::inFrame(const Vec2& pixel) const {
    return pixel.u >= 0.0 && pixel.u <= width && pixel.v >= 0.0 && pixel.v <= height;
}

Vec2 ProjectiveCamera::getPixel(const Vec3& point, ProjectionStatus* status) const {
    if (!isCorrect()) {
        if (status) *status = ProjectionStatus::InvalidSensor;
        return { -1.0, -1.0 };
    }

    Vec3 local = frameCoordinates(point - focus);
    if (local.z <= 0.0) {
        if (status) *status = ProjectionStatus::BehindCamera;
        return { -1.0, -1.0 };
    }

    double f = focalLength();
    Vec2 pixel = { f * (local.x / local.z) + width / 2.0,
                   f * (local.y / local.z) + height / 2.0 };
    if (!std::isfinite(local.z) || !inFrame(pixel)) {
        if (status) *status = ProjectionStatus::OutsideFrame;
        return { -1.0, -1.0 };
    }

    if (status) *status = ProjectionStatus::Visible;
    return pixel;
}

Vec2 ProjectiveCamera::operator()(const Vec3& point, ProjectionStatus* status) const {
    return getPixel(point, status);
}

bool ProjectiveCamera::getRay(const Vec2& pixel, Vec3& origin, Vec3& dir) const {
    if (!isCorrect() || !inFrame(pixel)) return false;

    double f = focalLength();
    double x = (pixel.u - width / 2.0) / f;
    double y = (pixel.v - height / 2.0) / f;
    Vec3 direction = normalize(frameVector(x, y, 1.0));
    if (dot(direction, direction) == 0.0) return false;

    origin = focus;
    dir = direction;
    return true;
}

int ProjectiveCamera::getWidth() const {
    return width;
}

int ProjectiveCamera::getHeight() const {
    return height;
}

bool ProjectiveCamera::isCorrect() const {
    if (width < 2 || width > 100000 || height < 2 || height > 100000) return false;
    if (!(fov > 0.0 && fov < PI) || !validOrientation) return false;

    double f = focalLength();
    return f > 0.0 && std::isfinite(f) && std::isfinite(focus.x)
        && std::isfinite(focus.y) && std::isfinite(focus.z);
}

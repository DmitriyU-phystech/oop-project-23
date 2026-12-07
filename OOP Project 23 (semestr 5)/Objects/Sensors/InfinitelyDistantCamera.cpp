#include "InfinitelyDistantCamera.h"
#include <cmath>

InfinitelyDistantCamera::InfinitelyDistantCamera(Vec3 dir, Vec3 u, int w, int h, double hsize)
    : ProjectiveCamera({ 0, 0, 0 }, dir, u, w, h, PI / 2.0), horizontalSize(hsize) {
}

Vec2 InfinitelyDistantCamera::getPixel(const Vec3& point, ProjectionStatus* status) const {
    if (!isCorrect()) {
        if (status) *status = ProjectionStatus::InvalidSensor;
        return { -1.0, -1.0 };
    }

    Vec3 local = frameCoordinates(point);
    double scale = getWidth() / horizontalSize;
    Vec2 pixel = { local.x * scale + getWidth() / 2.0,
                   local.y * scale + getHeight() / 2.0 };
    if (!inFrame(pixel)) {
        if (status) *status = ProjectionStatus::OutsideFrame;
        return { -1.0, -1.0 };
    }

    if (status) *status = ProjectionStatus::Visible;
    return pixel;
}

bool InfinitelyDistantCamera::getRay(const Vec2& pixel, Vec3& origin, Vec3& dir) const {
    if (!isCorrect() || !inFrame(pixel)) return false;

    double scale = getWidth() / horizontalSize;
    double x = (pixel.u - getWidth() / 2.0) / scale;
    double y = (pixel.v - getHeight() / 2.0) / scale;

    // Пиксель задаёт точку на плоскости кадра, а все прямые параллельны оси.
    origin = frameVector(x, y, 0.0);
    dir = frameVector(0.0, 0.0, 1.0);
    return true;
}

bool InfinitelyDistantCamera::isCorrect() const {
    return ProjectiveCamera::isCorrect() && horizontalSize > 0.0
        && std::isfinite(horizontalSize) && std::isfinite(getWidth() / horizontalSize);
}

#pragma once
#include "ProjectiveCamera.h"

class InfinitelyDistantCamera : public ProjectiveCamera {
private:
    double horizontalSize;

public:
    InfinitelyDistantCamera(Vec3 dir, Vec3 u, int w, int h, double hsize);

    Vec2 getPixel(const Vec3& point, ProjectionStatus* status = nullptr) const override;
    bool getRay(const Vec2& pixel, Vec3& origin, Vec3& dir) const override;
    bool isCorrect() const override;
};

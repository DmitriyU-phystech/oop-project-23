#pragma once
#include "ProjectiveCamera.h"

class Rangefinder : public ProjectiveCamera {
public:
    Rangefinder(Vec3 f, Vec3 dir, Vec3 u, int w, int h, double fov_rad);

    double operator[](const Vec3& point) const;
    double getDistance(const Vec3& point) const override;
};

#pragma once
#include "Geometry.h"

enum class ProjectionStatus {
    Visible,
    BehindCamera,
    OutsideFrame,
    InvalidSensor
};

class Sensor {
public:
    virtual ~Sensor() = default;

    virtual bool canSee(const Vec3& point) const {
        ProjectionStatus status;
        getPixel(point, &status);
        return status == ProjectionStatus::Visible;
    }

    virtual Vec2 getPixel(const Vec3& point, ProjectionStatus* status = nullptr) const = 0;

    // Направление должно быть единичным. Для удалённой камеры это прямая.
    virtual bool getRay(const Vec2& pixel, Vec3& origin, Vec3& dir) const = 0;

    virtual double getDistance(const Vec3&) const {
        return -1.0;
    }
};

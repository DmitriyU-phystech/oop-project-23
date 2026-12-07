#pragma once
#include "Sensor.h"

class ProjectiveCamera : public Sensor {
private:
    Vec3 focus;
    Vec3 forward, right, trueUp;
    int width, height;
    double fov;
    bool validOrientation;

    double focalLength() const;

protected:
    Vec3 getFocus() const;
    Vec3 frameCoordinates(const Vec3& offset) const;
    Vec3 frameVector(double x, double y, double z) const;
    bool inFrame(const Vec2& pixel) const;

public:
    ProjectiveCamera(Vec3 f, Vec3 dir, Vec3 u, int w, int h, double fov_rad);

    Vec2 operator()(const Vec3& point, ProjectionStatus* status = nullptr) const;
    Vec2 getPixel(const Vec3& point, ProjectionStatus* status = nullptr) const override;
    bool getRay(const Vec2& pixel, Vec3& origin, Vec3& dir) const override;

    int getWidth() const;
    int getHeight() const;
    virtual bool isCorrect() const;
};

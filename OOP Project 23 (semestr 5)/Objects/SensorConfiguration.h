#pragma once
#include "Sensor.h"
#include <memory>
#include <vector>

struct Observation {
    std::size_t sensorIndex;
    ProjectionStatus status;
    Vec2 pixel;
    double distance;
};

class SensorConfiguration {
private:
    std::vector<std::unique_ptr<Sensor>> sensors;

public:
    void add(std::unique_ptr<Sensor> sensor);
    std::vector<Observation> observe(const Vec3& point) const;
    std::vector<Vec2> observeAll(const Vec3& point) const;
    bool estimatePosition(const std::vector<Observation>& observations, Vec3& position) const;
};

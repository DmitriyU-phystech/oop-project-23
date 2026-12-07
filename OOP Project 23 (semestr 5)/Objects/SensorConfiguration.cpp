#include "SensorConfiguration.h"
#include <cmath>
#include <utility>

void SensorConfiguration::add(std::unique_ptr<Sensor> sensor) {
    if (sensor) sensors.push_back(std::move(sensor));
}

std::vector<Observation> SensorConfiguration::observe(const Vec3& point) const {
    std::vector<Observation> observations;
    for (std::size_t i = 0; i < sensors.size(); ++i) {
        ProjectionStatus status;
        Vec2 pixel = sensors[i]->getPixel(point, &status);
        double distance = status == ProjectionStatus::Visible
            ? sensors[i]->getDistance(point) : -1.0;
        observations.push_back({ i, status, pixel, distance });
    }
    return observations;
}

std::vector<Vec2> SensorConfiguration::observeAll(const Vec3& point) const {
    std::vector<Vec2> pixels;
    for (const Observation& observation : observe(point)) {
        if (observation.status == ProjectionStatus::Visible) {
            pixels.push_back(observation.pixel);
        }
    }
    return pixels;
}

bool SensorConfiguration::estimatePosition(
    const std::vector<Observation>& observations, Vec3& position) const {
    double matrix[3][3] = {};
    double rhs[3] = {};

    for (const Observation& observation : observations) {
        if (observation.status != ProjectionStatus::Visible) continue;
        if (observation.sensorIndex >= sensors.size()) return false;

        Vec3 origin, direction;
        if (!sensors[observation.sensorIndex]->getRay(observation.pixel, origin, direction)) {
            return false;
        }

        double dir[3] = { direction.x, direction.y, direction.z };
        double target[3] = { origin.x, origin.y, origin.z };
        bool hasDistance = observation.distance != -1.0;
        if (hasDistance) {
            if (!std::isfinite(observation.distance) || observation.distance < 0.0) return false;
            for (int i = 0; i < 3; ++i) {
                target[i] += observation.distance * dir[i];
            }
        }

        // Камера задаёт прямую: I - d*d^T измеряет отклонение поперёк неё.
        // Дальномер задаёт точку, поэтому учитываем отклонение по всем трём осям.
        for (int row = 0; row < 3; ++row) {
            for (int col = 0; col < 3; ++col) {
                double coefficient = row == col ? 1.0 : 0.0;
                if (!hasDistance) coefficient -= dir[row] * dir[col];
                matrix[row][col] += coefficient;
                rhs[row] += coefficient * target[col];
            }
        }
    }

    return solveSymmetric3x3(matrix[0][0], matrix[0][1], matrix[0][2],
        matrix[1][1], matrix[1][2], matrix[2][2],
        { rhs[0], rhs[1], rhs[2] }, position);
}

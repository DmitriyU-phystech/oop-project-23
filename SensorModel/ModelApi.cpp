#include "SensorConfiguration.h"
#include "ProjectiveCamera.h"
#include "InfinitelyDistantCamera.h"
#include "Rangefinder.h"
#include <cmath>
#include <utility>

struct SensorInput {
    int kind;
    int width;
    int height;
    Vec3 focus;
    Vec3 direction;
    Vec3 up;
    double angle;
    double horizontalSize;
};

struct SensorOutput {
    int status;
    double u;
    double v;
    double distance;
};

enum ResultCode {
    Ok,
    InsufficientData,
    InvalidInput,
    CalculationError
};

enum SensorKind {
    PerspectiveCamera,
    DistantCamera,
    DistanceSensor
};

// Python allocates the input and output arrays with the same number of entries.
extern "C" __declspec(dllexport) int __cdecl calculate_scene(
    const SensorInput* inputs, int count, const Vec3* point, SensorOutput* output,
    Vec3* estimated, double* error) {
    if (!inputs || count <= 0 || !point || !output || (estimated == nullptr) != (error == nullptr)) {
        return InvalidInput;
    }
    if (!std::isfinite(point->x) || !std::isfinite(point->y) || !std::isfinite(point->z)) {
        return InvalidInput;
    }

    try {
        SensorConfiguration configuration;
        for (int i = 0; i < count; ++i) {
            const SensorInput& s = inputs[i];
            std::unique_ptr<ProjectiveCamera> sensor;
            switch (s.kind) {
            case PerspectiveCamera:
                sensor.reset(new ProjectiveCamera(s.focus, s.direction, s.up, s.width, s.height, s.angle));
                break;
            case DistantCamera:
                sensor.reset(new InfinitelyDistantCamera(s.direction, s.up, s.width, s.height, s.horizontalSize));
                break;
            case DistanceSensor:
                sensor.reset(new Rangefinder(s.focus, s.direction, s.up, s.width, s.height, s.angle));
                break;
            default:
                return InvalidInput;
            }
            if (!sensor->isCorrect()) return InvalidInput;
            configuration.add(std::move(sensor));
        }

        std::vector<Observation> observations = configuration.observe(*point);
        for (const Observation& observation : observations) {
            if (!std::isfinite(observation.distance)) return CalculationError;
            output[observation.sensorIndex] = { static_cast<int>(observation.status),
                observation.pixel.u, observation.pixel.v, observation.distance };
        }

        if (estimated) {
            Vec3 position;
            if (!configuration.estimatePosition(observations, position)) return InsufficientData;
            Vec3 delta = position - *point;
            double distance = std::hypot(delta.x, delta.y, delta.z);
            if (!std::isfinite(distance)) return CalculationError;
            *estimated = position;
            *error = distance;
        }
        return Ok;
    } catch (...) {
        return CalculationError;
    }
}

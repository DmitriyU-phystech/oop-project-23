#include "ProjectiveCamera.h"
#include "InfinitelyDistantCamera.h"
#include "Rangefinder.h"
#include "SensorConfiguration.h"
#include "tests.h"
#include <cmath>
#include <iostream>
#include <windows.h>

void printPoint(const Vec3& point) {
    std::cout << '(' << point.x << ", " << point.y << ", " << point.z << ')';
}

void showResult(const SensorConfiguration& configuration, const Vec3& truePoint) {
    std::cout << "\nИсходная точка: ";
    printPoint(truePoint);
    std::cout << '\n';

    std::vector<Observation> observations = configuration.observe(truePoint);
    for (const Observation& observation : observations) {
        std::cout << "  Сенсор " << observation.sensorIndex + 1 << ": ";
        switch (observation.status) {
        case ProjectionStatus::Visible:
            std::cout << "кадр (" << observation.pixel.u << ", " << observation.pixel.v << ')';
            if (observation.distance >= 0.0) {
                std::cout << ", расстояние " << observation.distance;
            }
            break;
        case ProjectionStatus::BehindCamera:
            std::cout << "точка позади камеры";
            break;
        case ProjectionStatus::OutsideFrame:
            std::cout << "точка вне кадра";
            break;
        case ProjectionStatus::InvalidSensor:
            std::cout << "неверные параметры сенсора";
            break;
        }
        std::cout << '\n';
    }

    Vec3 estimate;
    if (!configuration.estimatePosition(observations, estimate)) {
        std::cout << "Недостаточно данных для однозначного восстановления.\n";
        return;
    }

    Vec3 error = estimate - truePoint;
    std::cout << "Восстановленная точка: ";
    printPoint(estimate);
    std::cout << "\nОшибка восстановления: " << std::hypot(error.x, error.y, error.z) << '\n';
}

int main() {
    SetConsoleOutputCP(1251);
    runAllTests();

    SensorConfiguration configuration;
    configuration.add(std::unique_ptr<Sensor>(new ProjectiveCamera(
        { 0, 0, 0 }, { 0, 0, 1 }, { 0, 1, 0 }, 1920, 1080, PI / 2.0)));
    configuration.add(std::unique_ptr<Sensor>(new ProjectiveCamera(
        { 5, 0, 0 }, { 0, 0, 1 }, { 0, 1, 0 }, 1920, 1080, PI / 2.0)));
    configuration.add(std::unique_ptr<Sensor>(new InfinitelyDistantCamera(
        { 0, 0, 1 }, { 0, 1, 0 }, 1920, 1080, 10.0)));
    configuration.add(std::unique_ptr<Sensor>(new Rangefinder(
        { 0, 0, 0 }, { 0, 0, 1 }, { 0, 1, 0 }, 1920, 1080, PI / 2.0)));

    showResult(configuration, { 1, 1, 10 });
    showResult(configuration, { 2, 3, 15 });
    showResult(configuration, { 100, 100, -10 });
}

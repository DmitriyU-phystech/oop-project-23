#include "ProjectiveCamera.h"
#include "InfinitelyDistantCamera.h"
#include "Rangefinder.h"
#include <iostream>
#include "SensorConfiguration.h"

#undef NDEBUG
#include <cassert>
#include <cmath>

// Вспомогательная функция сравнения double
bool almostEqual(double a, double b, double eps = 1e-9) {
    return std::fabs(a - b) < eps;
}

// 1. Конструктор
void testConstructor() {
    ProjectiveCamera cam({ 1, 2, 3 }, { 0, 0, 1 }, { 0, 1, 0 }, 800, 600, 1.0);
    assert(cam.getWidth() == 800);
    assert(cam.getHeight() == 600);
    std::cout << "testConstructor passed\n";
}

// 2. Точка на оптической оси -> центр кадра
void testCenterProjection() {
    ProjectiveCamera cam({ 0, 0, 0 }, { 0, 0, 1 }, { 0, 1, 0 }, 1920, 1080, PI / 2.0);
    Vec3 point = { 0, 0, 5 };
    Vec2 pixel = cam(point);
    assert(almostEqual(pixel.u, 960.0));
    assert(almostEqual(pixel.v, 540.0));
    std::cout << "testCenterProjection passed\n";
}

// 3. Точка выше оси -> v > 540
void testUpProjection() {
    ProjectiveCamera cam({ 0, 0, 0 }, { 0, 0, 1 }, { 0, 1, 0 }, 1920, 1080, PI / 2.0);
    Vec3 point = { 0, 1, 5 }; // y_c = 1, z_c = 5
    Vec2 pixel = cam(point);
    // f_px = 960, v = 960*(1/5)+540 = 732
    assert(almostEqual(pixel.u, 960.0));
    assert(almostEqual(pixel.v, 732.0));
    std::cout << "testUpProjection passed\n";
}

// 4. Точка справа (X > 0) -> u > 960 (right = (1,0,0))
void testRightProjection() {
    ProjectiveCamera cam({ 0, 0, 0 }, { 0, 0, 1 }, { 0, 1, 0 }, 1920, 1080, PI / 2.0);
    Vec3 point = { 1, 0, 5 }; // x_c = 1, z_c = 5
    Vec2 pixel = cam(point);
    // f_px = 960, u = 960*(1/5)+960 = 1152
    assert(almostEqual(pixel.u, 1152.0));
    assert(almostEqual(pixel.v, 540.0));
    std::cout << "testRightProjection passed\n";
}

// 5. Точка позади камеры -> (-1, -1)
void testBehindCamera() {
    ProjectiveCamera cam({ 0, 0, 0 }, { 0, 0, 1 }, { 0, 1, 0 }, 1920, 1080, PI / 2.0);
    Vec3 point = { 0, 0, -5 };
    Vec2 pixel = cam(point);
    assert(almostEqual(pixel.u, -1.0));
    assert(almostEqual(pixel.v, -1.0));
    std::cout << "testBehindCamera passed\n";
}

// 6. Точка в фокусе -> (-1, -1)
void testAtFocus() {
    ProjectiveCamera cam({ 0, 0, 0 }, { 0, 0, 1 }, { 0, 1, 0 }, 1920, 1080, PI / 2.0);
    Vec3 point = { 0, 0, 0 };
    Vec2 pixel = cam(point);
    assert(almostEqual(pixel.u, -1.0));
    assert(almostEqual(pixel.v, -1.0));
    std::cout << "testAtFocus passed\n";
}

// 7. Камера не в начале координат
void testFocusOffset() {
    ProjectiveCamera cam({ 1, 2, 3 }, { 0, 0, 1 }, { 0, 1, 0 }, 1920, 1080, PI / 2.0);
    Vec3 point = { 1, 2, 8 }; // to_point = (0,0,5)
    Vec2 pixel = cam(point);
    assert(almostEqual(pixel.u, 960.0));
    assert(almostEqual(pixel.v, 540.0));
    std::cout << "testFocusOffset passed\n";
}

// 11. Дальномер: расстояние до точки
void testRangefinderDistance() {
    // Дальномер с фокусом в (0,0,0), смотрит вдоль Z
    Rangefinder rf({ 0, 0, 0 }, { 0, 0, 1 }, { 0, 1, 0 }, 1920, 1080, PI / 2.0);
    Vec3 point = { 3, 4, 0 }; // Расстояние = sqrt(3^2 + 4^2) = 5
    double dist = rf.getDistance(point);
    assert(almostEqual(dist, 5.0));
    std::cout << "testRangefinderDistance passed\n";
}

// 12. Дальномер: проекция (наследуется от ProjectiveCamera)
void testRangefinderProjection() {
    Rangefinder rf({ 0, 0, 0 }, { 0, 0, 1 }, { 0, 1, 0 }, 1920, 1080, PI / 2.0);
    // Точка на оптической оси, глубина 10
    Vec3 p1 = { 0, 0, 10 };
    Vec2 pixel1 = rf.getPixel(p1);
    assert(almostEqual(pixel1.u, 960.0));
    assert(almostEqual(pixel1.v, 540.0));

    // Точка смещена вправо и вверх
    Vec3 p2 = { 1, 1, 10 };
    Vec2 pixel2 = rf.getPixel(p2);
    // f_px = 960; u = 960*(1/10)+960 = 1056, v = 960*(1/10)+540 = 636
    assert(almostEqual(pixel2.u, 1056.0));
    assert(almostEqual(pixel2.v, 636.0));
    std::cout << "testRangefinderProjection passed\n";
}

// 13. Дальномер: статусы (позади камеры, вне кадра)
void testRangefinderStatus() {
    Rangefinder rf({ 0, 0, 0 }, { 0, 0, 1 }, { 0, 1, 0 }, 1920, 1080, PI / 2.0);
    ProjectionStatus status;

    // Точка позади камеры
    Vec3 behind = { 0, 0, -5 };
    rf.getPixel(behind, &status);
    assert(status == ProjectionStatus::BehindCamera);

    // Точка вне кадра (слишком далеко в сторону)
    Vec3 outside = { 100, 100, 10 };
    rf.getPixel(outside, &status);
    assert(status == ProjectionStatus::OutsideFrame);

    // Точка видна
    Vec3 visible = { 0, 0, 10 };
    rf.getPixel(visible, &status);
    assert(status == ProjectionStatus::Visible);

    std::cout << "testRangefinderStatus passed\n";
}

// 14. Бесконечно удалённая камера: параллельная проекция
void testInfinitelyDistantCameraProjection() {
    // horizontal_size = 10, ширина 1920 => scale = 192 пикселей на единицу
    InfinitelyDistantCamera cam({ 0, 0, 1 }, { 0, 1, 0 }, 1920, 1080, 10.0);
    // Точка с координатами (1, 1) должна дать смещение 192, 192 от центра
    Vec3 point = { 1, 1, 100 }; // Z не влияет
    Vec2 pixel = cam.getPixel(point);
    assert(almostEqual(pixel.u, 1.0 * 192 + 960)); // 1152
    assert(almostEqual(pixel.v, 1.0 * 192 + 540)); // 732

    // Проверим, что при изменении Z координаты не меняются
    Vec3 point2 = { 1, 1, 5 };
    Vec2 pixel2 = cam.getPixel(point2);
    assert(almostEqual(pixel2.u, 1152.0));
    assert(almostEqual(pixel2.v, 732.0));

    std::cout << "testInfinitelyDistantCameraProjection passed\n";
}

// 15. Бесконечно удалённая камера: статусы и видимость
void testInfinitelyDistantCameraStatus() {
    InfinitelyDistantCamera cam({ 0, 0, 1 }, { 0, 1, 0 }, 1920, 1080, 10.0);
    ProjectionStatus status;

    // Точка в кадре
    Vec3 visible = { 1, 1, 100 };
    cam.getPixel(visible, &status);
    assert(status == ProjectionStatus::Visible);
    assert(cam.canSee(visible) == true);

    // Точка вне кадра по X
    Vec3 outsideX = { 100, 0, 100 };
    cam.getPixel(outsideX, &status);
    assert(status == ProjectionStatus::OutsideFrame);
    assert(cam.canSee(outsideX) == false);

    // Точка вне кадра по Y
    Vec3 outsideY = { 0, 100, 100 };
    cam.getPixel(outsideY, &status);
    assert(status == ProjectionStatus::OutsideFrame);
    assert(cam.canSee(outsideY) == false);

    std::cout << "testInfinitelyDistantCameraStatus passed\n";
}


void testMixedObservations() {
    SensorConfiguration configuration;
    configuration.add(std::unique_ptr<Sensor>(new ProjectiveCamera(
        { 0, 0, 0 }, { 0, 0, -1 }, { 0, 1, 0 }, 800, 600, PI / 2.0)));
    configuration.add(std::unique_ptr<Sensor>(new InfinitelyDistantCamera(
        { 0, 0, 1 }, { 0, 1, 0 }, 800, 600, 8)));
    configuration.add(std::unique_ptr<Sensor>(new Rangefinder(
        { 0, 0, 0 }, { 0, 0, 1 }, { 0, 1, 0 }, 800, 600, PI / 2.0)));

    Vec3 point = { 1, 2, 10 };
    std::vector<Observation> observations = configuration.observe(point);
    assert(observations.size() == 3);
    assert(observations[0].status == ProjectionStatus::BehindCamera);
    assert(observations[0].distance == -1.0);
    assert(observations[1].sensorIndex == 1 && observations[1].distance == -1.0);
    assert(observations[2].sensorIndex == 2 && almostEqual(observations[2].distance, std::sqrt(105.0)));
    std::vector<Vec2> pixels = configuration.observeAll(point);
    assert(pixels.size() == 2);
    assert(almostEqual(pixels[0].u, 500.0) && almostEqual(pixels[0].v, 500.0));
    assert(almostEqual(pixels[1].u, 440.0) && almostEqual(pixels[1].v, 380.0));
    std::cout << "testMixedObservations passed\n";
}

void testStereoReconstruction() {
    SensorConfiguration configuration;
    configuration.add(std::unique_ptr<Sensor>(new ProjectiveCamera(
        { 0, 0, 0 }, { 0, 0, 1 }, { 0, 1, 0 }, 800, 600, PI / 2.0)));
    configuration.add(std::unique_ptr<Sensor>(new ProjectiveCamera(
        { 4, 0, 0 }, { 0, 0, 1 }, { 0, 1, 0 }, 800, 600, PI / 2.0)));
    std::vector<Observation> observations = {
        { 0, ProjectionStatus::Visible, { 440, 380 }, -1 },
        { 1, ProjectionStatus::Visible, { 280, 380 }, -1 }
    };

    Vec3 estimate = {};
    assert(configuration.estimatePosition(observations, estimate));
    assert(almostEqual(estimate.x, 1.0) && almostEqual(estimate.y, 2.0) && almostEqual(estimate.z, 10.0));
    std::cout << "testStereoReconstruction passed\n";
}

void testParallelCameraReconstruction() {
    SensorConfiguration configuration;
    for (int i = 0; i < 2; ++i) {
        configuration.add(std::unique_ptr<Sensor>(new InfinitelyDistantCamera(
            { 0, 0, 1 }, { 0, 1, 0 }, 800, 600, 20)));
    }

    Vec3 point = { 1, 2, 4 };
    Vec3 estimate = { 9, 9, 9 };
    assert(!configuration.estimatePosition({}, estimate));
    assert(!configuration.estimatePosition(configuration.observe(point), estimate));
    assert(estimate.x == 9.0 && estimate.y == 9.0 && estimate.z == 9.0);

    configuration.add(std::unique_ptr<Sensor>(new InfinitelyDistantCamera(
        { 1, 0, 0 }, { 0, 1, 0 }, 800, 600, 20)));
    std::vector<Observation> observations = configuration.observe(point);
    assert(configuration.estimatePosition(observations, estimate));
    assert(almostEqual(estimate.x, 1.0) && almostEqual(estimate.y, 2.0) && almostEqual(estimate.z, 4.0));

    observations[2].pixel.v += 120.0;
    assert(configuration.estimatePosition(observations, estimate));
    assert(almostEqual(estimate.y, 3.0));
    std::cout << "testParallelCameraReconstruction passed\n";
}

void testSingleRangefinderReconstruction() {
    SensorConfiguration configuration;
    configuration.add(std::unique_ptr<Sensor>(new Rangefinder(
        { 3, 0, 0 }, { 0, 0, 1 }, { 0, 1, 0 }, 800, 600, PI / 2.0)));
    std::vector<Observation> observations = {
        { 0, ProjectionStatus::Visible, { 400, 300 }, 5 }
    };
    Vec3 estimate = {};
    assert(configuration.estimatePosition(observations, estimate));
    assert(almostEqual(estimate.x, 3.0) && almostEqual(estimate.y, 0.0) && almostEqual(estimate.z, 5.0));

    observations[0].distance = 7.0;
    assert(configuration.estimatePosition(observations, estimate));
    assert(almostEqual(estimate.z, 7.0));
    assert(!configuration.estimatePosition(configuration.observe({ 3, 0, -5 }), estimate));
    std::cout << "testSingleRangefinderReconstruction passed\n";
}

void testInvalidSensor() {
    ProjectiveCamera camera({ 0, 0, 0 }, { 0, 0, 1 }, { 0, 0, 1 }, 800, 600, PI / 2.0);
    InfinitelyDistantCamera distant({ 0, 0, 1 }, { 0, 1, 0 }, 800, 600, 0);
    ProjectionStatus status;
    Vec3 origin, direction;
    distant.getPixel({ 0, 0, 5 }, &status);
    assert(status == ProjectionStatus::InvalidSensor);
    assert(!camera.canSee({ 0, 0, 5 }));
    assert(!distant.getRay({ 400, 300 }, origin, direction));
    std::cout << "testInvalidSensor passed\n";
}

void runAllTests() {
    testConstructor();
    testCenterProjection();
    testUpProjection();
    testRightProjection();
    testBehindCamera();
    testAtFocus();
    testFocusOffset();
    testRangefinderDistance();
    testRangefinderProjection();
    testRangefinderStatus();
    testInfinitelyDistantCameraProjection();
    testInfinitelyDistantCameraStatus();
    testMixedObservations();
    testStereoReconstruction();
    testParallelCameraReconstruction();
    testSingleRangefinderReconstruction();
    testInvalidSensor();

    std::cout << "All tests passed!\n";
}
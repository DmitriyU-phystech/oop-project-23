#include "Geometry.h"
#include <cmath>

Vec3 Vec3::operator-(const Vec3& other) const {
    return { x - other.x, y - other.y, z - other.z };
}

double dot(const Vec3& a, const Vec3& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vec3 cross(const Vec3& a, const Vec3& b) {
    return {
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
}

Vec3 normalize(const Vec3& v) {
    double len = std::hypot(v.x, v.y, v.z);
    if (len == 0.0 || !std::isfinite(len)) return { 0, 0, 0 };
    return { v.x / len, v.y / len, v.z / len };
}

// Решаем симметричную систему 3x3 через определитель и дополнения.
bool solveSymmetric3x3(double a, double b, double c,
    double d, double e, double f, const Vec3& rhs, Vec3& out) {
    double det = a * (d * f - e * e) - b * (b * f - c * e) + c * (b * e - c * d);
    if (std::fabs(det) < 1e-9) return false;

    Vec3 result = {
        ((d * f - e * e) * rhs.x + (c * e - b * f) * rhs.y + (b * e - c * d) * rhs.z) / det,
        ((c * e - b * f) * rhs.x + (a * f - c * c) * rhs.y + (b * c - a * e) * rhs.z) / det,
        ((b * e - c * d) * rhs.x + (b * c - a * e) * rhs.y + (a * d - b * b) * rhs.z) / det
    };
    if (!std::isfinite(result.x) || !std::isfinite(result.y) || !std::isfinite(result.z)) {
        return false;
    }
    out = result;
    return true;
}

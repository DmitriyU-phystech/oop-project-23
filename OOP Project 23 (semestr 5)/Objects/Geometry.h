#pragma once

inline constexpr double PI = 3.14159265358979323846;

struct Vec3 {
    double x, y, z;
    Vec3 operator-(const Vec3& other) const;
};

struct Vec2 {
    double u, v;
};

double dot(const Vec3& a, const Vec3& b);
Vec3 cross(const Vec3& a, const Vec3& b);
Vec3 normalize(const Vec3& v);

bool solveSymmetric3x3(double a, double b, double c,
    double d, double e, double f, const Vec3& rhs, Vec3& out);

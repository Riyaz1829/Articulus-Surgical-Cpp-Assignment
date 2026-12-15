#ifndef Geometry_h
#define Geometry_h

#include <cmath>

//! \file Geometry.h
//! Minimal double-precision 2D geometry vocabulary shared by every module.
//! Deliberately free of any OpenGL/GLUT dependency so the algorithms can be unit tested.

//! Mathematical constant pi.
constexpr double kPi = 3.14159265358979323846;

//! A 2D point or vector.
struct Vec2
{
    double x = 0.0;
    double y = 0.0;

    constexpr Vec2() = default;
    constexpr Vec2(double xValue, double yValue) : x(xValue), y(yValue) {}
};

inline Vec2 operator+(const Vec2& a, const Vec2& b) { return Vec2(a.x + b.x, a.y + b.y); }
inline Vec2 operator-(const Vec2& a, const Vec2& b) { return Vec2(a.x - b.x, a.y - b.y); }
inline Vec2 operator*(const Vec2& v, double s) { return Vec2(v.x * s, v.y * s); }
inline Vec2 operator*(double s, const Vec2& v) { return v * s; }
inline Vec2 operator/(const Vec2& v, double s) { return Vec2(v.x / s, v.y / s); }

//! Euclidean length of a vector.
inline double length(const Vec2& v) { return std::hypot(v.x, v.y); }
//! Euclidean distance between two points.
inline double distance(const Vec2& a, const Vec2& b) { return length(a - b); }
//! True when both coordinates are finite numbers (neither NaN nor infinite).
inline bool isFinite(const Vec2& v) { return std::isfinite(v.x) && std::isfinite(v.y); }

//! A circle given by its center and radius.
struct Circle
{
    Vec2 center;
    double radius = 0.0;
};

#endif // Geometry_h

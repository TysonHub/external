#pragma once
#include <cmath>

struct Vector2 {
    float x, y;
    Vector2(float x = 0, float y = 0) : x(x), y(y) {}
};

struct Vector3 {
    float x, y, z;
    Vector3(float x = 0, float y = 0, float z = 0) : x(x), y(y), z(z) {}

    Vector3 operator-(const Vector3& o) const {
        return Vector3(x - o.x, y - o.y, z - o.z);
    }

    Vector3 operator+(const Vector3& o) const {
        return Vector3(x + o.x, y + o.y, z + o.z);
    }

    float Distance(const Vector3& o) const {
        return std::sqrt((x-o.x)*(x-o.x) + (y-o.y)*(y-o.y) + (z-o.z)*(z-o.z));
    }
};
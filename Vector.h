#pragma once
#include <cmath>

struct Vec2 { float x, y; };

struct Vec3 {
    float x, y, z;
    Vec3 operator-(const Vec3& o) const { return { x - o.x, y - o.y, z - o.z }; }
    float Distance(const Vec3& o) const {
        float dx = x - o.x, dy = y - o.y, dz = z - o.z;
        return std::sqrt(dx*dx + dy*dy + dz*dz);
    }
};

struct Matrix4x4 { float m[4][4]; };

inline bool WorldToScreen(const Vec3& world, Vec2& out, const Matrix4x4& vm, int sw, int sh) {
    float w = vm.m[3][0]*world.x + vm.m[3][1]*world.y + vm.m[3][2]*world.z + vm.m[3][3];
    if (w < 0.01f) return false;
    float x = vm.m[0][0]*world.x + vm.m[0][1]*world.y + vm.m[0][2]*world.z + vm.m[0][3];
    float y = vm.m[1][0]*world.x + vm.m[1][1]*world.y + vm.m[1][2]*world.z + vm.m[1][3];
    out.x = (sw / 2.0f) * (1.0f + x / w);
    out.y = (sh / 2.0f) * (1.0f - y / w);
    return true;
}

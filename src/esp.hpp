// language: C++, file: src/esp.hpp, target: Android arm64
#pragma once
#include <vector>
#include "memory.hpp"
#include "offsets.hpp"

struct EspEntity {
    uintptr_t ptr;
    Vec3      pos;
    float     health;
    bool      dead;
    bool      local;
};

static Vec3 get_position(GameMem& m, uintptr_t player) {
    uintptr_t tr = m.read<uintptr_t>(player + cf::off::PC_TRANSFORM);
    if (!m.ok(tr)) return {};
    return m.read<Vec3>(tr + cf::off::TR_POSITION);
}

struct Matrix4 { float m[16]; };

static bool world_to_screen(const Vec3& w, const Matrix4& vp, int sw, int sh, float& sx, float& sy) {
    float x = w.x * vp.m[0] + w.y * vp.m[4] + w.z * vp.m[8]  + vp.m[12];
    float y = w.x * vp.m[1] + w.y * vp.m[5] + w.z * vp.m[9]  + vp.m[13];
    float z = w.x * vp.m[2] + w.y * vp.m[6] + w.z * vp.m[10] + vp.m[14];
    float ww= w.x * vp.m[3] + w.y * vp.m[7] + w.z * vp.m[11] + vp.m[15];
    if (ww < 0.01f) return false;
    float inv = 1.0f / ww;
    sx = (sw * 0.5f) * (1.0f + x * inv);
    sy = (sh * 0.5f) * (1.0f - y * inv);
    return true;
}

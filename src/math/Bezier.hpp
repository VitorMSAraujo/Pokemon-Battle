#pragma once

#include "math/Math3D.hpp"

// Calcula um ponto de uma curva de Bezier cubica
inline Vec3 bezier(
    const Vec3& p0,
    const Vec3& p1,
    const Vec3& p2,
    const Vec3& p3,
    float t
) {
    float u = 1.0f - t;

    return p0 * (u * u * u)
         + p1 * (3.0f * u * u * t)
         + p2 * (3.0f * u * t * t)
         + p3 * (t * t * t);
}
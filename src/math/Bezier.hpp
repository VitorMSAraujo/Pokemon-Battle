/*
 * Bezier.hpp - Avaliação analítica de curvas paramétricas de Bézier cúbicas.
 *
 * Responsabilidades:
 *   - calcular pontos ao longo de um segmento de Bézier cúbico definido por quatro
 *     pontos de controle (p0, p1, p2, p3) através dos polinômios de Bernstein
 *     para o parâmetro normalizado t em [0, 1].
 */
#pragma once

#include "math/Math3D.hpp"

// Avalia B(t) = (1-t)^3*p0 + 3*(1-t)^2*t*p1 + 3*(1-t)*t^2*p2 + t^3*p3.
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

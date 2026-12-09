/*
 * Math3D.hpp - Tipos e operações matemáticas 3D fundamentais do motor gráfico.
 *
 * Responsabilidades:
 *   - definir vetores 2D e 3D (Vec2, Vec3) com operações algébricas básicas;
 *   - representar rotações espaciais via quaternions (Quat) extraídos de glTF;
 *   - implementar matrizes afins 4x4 (Mat4) em layout column-major (compatível
 *     diretamente com o pipeline OpenGL) para pontos (w = 1) e direções (w = 0);
 *   - fornecer interpolação linear (lerp) para vetores e esférica (slerp) para
 *     rotações suaves sem gimbal lock.
 */
#pragma once

#include <cmath>

// -----------------------------------------------------------------------------
// Vetores geométricos (2D e 3D)
// -----------------------------------------------------------------------------

// Vetor bidimensional usado principalmente para coordenadas de textura (UV).
struct Vec2 { float x{0}, y{0}; };

// Vetor tridimensional para posições, direções, velocidades e escalas.
struct Vec3 {
    float x{0}, y{0}, z{0};
    Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
    Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
    Vec3 operator*(float s) const { return {x * s, y * s, z * s}; }
    Vec3& operator+=(const Vec3& o) { x += o.x; y += o.y; z += o.z; return *this; }
};

// -----------------------------------------------------------------------------
// Quaternions (rotações 3D)
// -----------------------------------------------------------------------------

// Quaternion unitário na convenção (x, y, z, w), idêntica à especificação glTF.
struct Quat {
    float x{0}, y{0}, z{0}, w{1};
    float norm() const { return std::sqrt(x*x + y*y + z*z + w*w); }
    Quat normalized() const {
        float n = norm();
        return (n > 0.0f) ? Quat{x/n, y/n, z/n, w/n} : Quat{};
    }
    Quat operator*(float s) const { return {x*s, y*s, z*s, w*s}; }
    Quat operator+(const Quat& o) const { return {x+o.x, y+o.y, z+o.z, w+o.w}; }
};

// -----------------------------------------------------------------------------
// Matriz de transformação 4x4 (layout column-major)
// -----------------------------------------------------------------------------

// Matriz 4x4 armazenada por colunas (m[coluna * 4 + linha]), seguindo o padrão OpenGL.
struct Mat4 {
    float m[16]{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
    static Mat4 identity() { return Mat4(); }

    // Multiplicação matricial padrão (res = this * o)
    Mat4 operator*(const Mat4& o) const {
        Mat4 res;
        for (int c = 0; c < 4; ++c) {
            for (int r = 0; r < 4; ++r) {
                float sum = 0.0f;
                for (int k = 0; k < 4; ++k)
                    sum += m[k * 4 + r] * o.m[c * 4 + k];
                res.m[c * 4 + r] = sum;
            }
        }
        return res;
    }

    // Aplica a matriz a um ponto em coordenadas homogêneas (inclui translação, w = 1)
    Vec3 transformPoint(const Vec3& p) const {
        return {
            m[0]*p.x + m[4]*p.y + m[8]*p.z  + m[12],
            m[1]*p.x + m[5]*p.y + m[9]*p.z  + m[13],
            m[2]*p.x + m[6]*p.y + m[10]*p.z + m[14]
        };
    }

    // Aplica apenas a parte linear 3x3 a um vetor/normal (ignora translação, w = 0)
    Vec3 transformVector(const Vec3& v) const {
        return {
            m[0]*v.x + m[4]*v.y + m[8]*v.z,
            m[1]*v.x + m[5]*v.y + m[9]*v.z,
            m[2]*v.x + m[6]*v.y + m[10]*v.z
        };
    }
};

// -----------------------------------------------------------------------------
// Funções de interpolação (LERP e SLERP)
// -----------------------------------------------------------------------------

// Interpolação linear entre dois vetores 3D para o parâmetro t em [0, 1].
inline Vec3 lerp(const Vec3& a, const Vec3& b, float t) { return a + (b - a) * t; }

// Interpolação esférica linear (SLERP) entre dois quaternions unitários.
inline Quat slerp(const Quat& a, Quat b, float t) {
    float dot = a.x*b.x + a.y*b.y + a.z*b.z + a.w*b.w;

    // Garante o caminho mais curto na hiperesfera invertendo o sinal quando dot < 0
    if (dot < 0.0f) { dot = -dot; b = {-b.x, -b.y, -b.z, -b.w}; }

    // Para ângulos muito pequenos, recorre à interpolação linear normalizada (NLERP)
    if (dot > 0.9995f) return (a * (1.0f - t) + b * t).normalized();

    float theta = std::acos(dot);
    float sinTheta = std::sin(theta);
    float wa = std::sin((1.0f - t) * theta) / sinTheta;
    float wb = std::sin(t * theta) / sinTheta;
    return (a * wa + b * wb).normalized();
}

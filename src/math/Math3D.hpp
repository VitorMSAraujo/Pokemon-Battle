/*
 * Math3D.hpp - Tipos matemáticos 3D usados em todo o projeto.
 *
 *   Vec2 / Vec3 ... vetores
 *   Quat .......... quaternions (rotações vindas da animação glTF)
 *   Mat4 .......... matriz 4x4 em ordem de coluna (mesmo layout do OpenGL)
 *   lerp / slerp .. interpolação linear (vetores) e esférica (quaternions)
 */
#pragma once

#include <cmath>

struct Vec2 { float x{0}, y{0}; };

struct Vec3 {
    float x{0}, y{0}, z{0};
    Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
    Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
    Vec3 operator*(float s) const { return {x * s, y * s, z * s}; }
    Vec3& operator+=(const Vec3& o) { x += o.x; y += o.y; z += o.z; return *this; }
};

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

struct Mat4 {
    float m[16]{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
    static Mat4 identity() { return Mat4(); }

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

    // Aplica a matriz a um ponto (usa a translação, w = 1)
    Vec3 transformPoint(const Vec3& p) const {
        return {
            m[0]*p.x + m[4]*p.y + m[8]*p.z  + m[12],
            m[1]*p.x + m[5]*p.y + m[9]*p.z  + m[13],
            m[2]*p.x + m[6]*p.y + m[10]*p.z + m[14]
        };
    }

    // Aplica a matriz a um vetor/direção (ignora a translação, w = 0)
    Vec3 transformVector(const Vec3& v) const {
        return {
            m[0]*v.x + m[4]*v.y + m[8]*v.z,
            m[1]*v.x + m[5]*v.y + m[9]*v.z,
            m[2]*v.x + m[6]*v.y + m[10]*v.z
        };
    }
};

inline Vec3 lerp(const Vec3& a, const Vec3& b, float t) { return a + (b - a) * t; }

inline Quat slerp(const Quat& a, Quat b, float t) {
    float dot = a.x*b.x + a.y*b.y + a.z*b.z + a.w*b.w;
    if (dot < 0.0f) { dot = -dot; b = {-b.x, -b.y, -b.z, -b.w}; }
    if (dot > 0.9995f) return (a * (1.0f - t) + b * t).normalized();

    float theta = std::acos(dot);
    float sinTheta = std::sin(theta);
    float wa = std::sin((1.0f - t) * theta) / sinTheta;
    float wb = std::sin(t * theta) / sinTheta;
    return (a * wa + b * wb).normalized();
}

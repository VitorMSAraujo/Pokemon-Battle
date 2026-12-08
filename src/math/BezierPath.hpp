/*
 * BezierPath.hpp - Caminho suave por vários pontos, feito de segmentos de Bézier cúbica (prática 06).
 *
 * Dados N pontos de passagem (waypoints), o caminho é formado por N-1 curvas de Bézier cúbicas
 * emendadas: o último ponto de controle de um segmento é o primeiro do seguinte (P4 = P1 do próximo).
 * Os dois pontos de controle internos de cada segmento são escolhidos pela tangente de Catmull-Rom
 * (diferença entre os vizinhos), então a direção também é contínua na emenda: o caminho não "quebra".
 *
 * Uso:   BezierPath path;  path.build({A, B, C, D});  Vec3 p = path.evaluate(s);   // s de 0 a 1
 */
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

#include "math/Bezier.hpp"
#include "math/Math3D.hpp"

class BezierPath {
public:
    // Calcula os segmentos a partir dos pontos de passagem (precisa de pelo menos 2).
    void build(const std::vector<Vec3>& waypoints) {
        segments.clear();
        const int n = static_cast<int>(waypoints.size());
        if (n < 2) return;

        // Tangente em cada ponto: média entre o vizinho anterior e o seguinte (nas pontas, a diferença simples)
        std::vector<Vec3> tangent(n);
        for (int i = 0; i < n; ++i) {
            if (i == 0)            tangent[i] = waypoints[1] - waypoints[0];
            else if (i == n - 1)   tangent[i] = waypoints[n - 1] - waypoints[n - 2];
            else                   tangent[i] = (waypoints[i + 1] - waypoints[i - 1]) * 0.5f;
        }

        // Cada trecho vira uma Bézier cúbica: P0 e P3 são os pontos de passagem,
        // P1 e P2 saem das tangentes (Hermite -> Bézier divide a tangente por 3)
        for (int i = 0; i + 1 < n; ++i) {
            segments.push_back({
                waypoints[i],
                waypoints[i] + tangent[i] * (1.0f / 3.0f),
                waypoints[i + 1] - tangent[i + 1] * (1.0f / 3.0f),
                waypoints[i + 1]
            });
        }
    }

    // Ponto do caminho: s = 0 é o começo e s = 1 é o fim (os segmentos dividem o intervalo igualmente).
    Vec3 evaluate(float s) const {
        if (segments.empty()) return {};
        s = std::clamp(s, 0.0f, 1.0f);

        const float u = s * static_cast<float>(segments.size());
        const int i = std::min(static_cast<int>(u), static_cast<int>(segments.size()) - 1);
        const float t = u - static_cast<float>(i);

        const auto& seg = segments[i];
        return bezier(seg[0], seg[1], seg[2], seg[3], t);
    }

    int segmentCount() const { return static_cast<int>(segments.size()); }

private:
    std::vector<std::array<Vec3, 4>> segments;
};

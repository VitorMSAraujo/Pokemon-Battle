/*
 * BezierPath.hpp - Trajetória suave composta por segmentos de Bézier cúbicos emendados.
 *
 * Responsabilidades:
 *   - construir uma spline C1 contínua a partir de uma sequência de N pontos de passagem
 *     (waypoints), gerando N-1 segmentos cúbicos conectados;
 *   - estimar tangentes nos pontos internos pelo método de Catmull-Rom (diferença
 *     centrada entre vizinhos) e converter a formulação de Hermite em pontos de
 *     controle de Bézier (dividindo as tangentes por 3);
 *   - avaliar a posição ao longo de toda a trajetória para um parâmetro global s in [0, 1].
 *
 * Exemplo de uso:
 *     BezierPath path;
 *     path.build({A, B, C, D});
 *     Vec3 p = path.evaluate(s);   // s = 0 no início, s = 1 no fim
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
    // Constrói os segmentos cúbicos a partir de uma lista de waypoints (mínimo de 2 pontos).
    void build(const std::vector<Vec3>& waypoints) {
        segments.clear();
        const int n = static_cast<int>(waypoints.size());
        if (n < 2) return;

        // Calcula o vetor tangente em cada waypoint: diferença simples nas extremidades
        // e média centrada (Catmull-Rom) nos pontos intermediários para continuidade C1.
        std::vector<Vec3> tangent(n);
        for (int i = 0; i < n; ++i) {
            if (i == 0)            tangent[i] = waypoints[1] - waypoints[0];
            else if (i == n - 1)   tangent[i] = waypoints[n - 1] - waypoints[n - 2];
            else                   tangent[i] = (waypoints[i + 1] - waypoints[i - 1]) * 0.5f;
        }

        // Converte cada trecho [i, i+1] para a base de Bézier cúbica:
        // P0 e P3 coincidem com os waypoints; P1 e P2 deslocam-se por tangent / 3.
        for (int i = 0; i + 1 < n; ++i) {
            segments.push_back({
                waypoints[i],
                waypoints[i] + tangent[i] * (1.0f / 3.0f),
                waypoints[i + 1] - tangent[i + 1] * (1.0f / 3.0f),
                waypoints[i + 1]
            });
        }
    }

    // Avalia o ponto da trajetória para s in [0, 1] (cada segmento ocupa uma fração 1/N).
    Vec3 evaluate(float s) const {
        if (segments.empty()) return {};
        s = std::clamp(s, 0.0f, 1.0f);

        const float u = s * static_cast<float>(segments.size());
        const int i = std::min(static_cast<int>(u), static_cast<int>(segments.size()) - 1);
        const float t = u - static_cast<float>(i);

        const auto& seg = segments[i];
        return bezier(seg[0], seg[1], seg[2], seg[3], t);
    }

    // Retorna a quantidade de curvas de Bézier cúbicas que compõem o caminho.
    int segmentCount() const { return static_cast<int>(segments.size()); }

private:
    std::vector<std::array<Vec3, 4>> segments;
};

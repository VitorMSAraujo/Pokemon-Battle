/*
 * MoveVisuals.hpp - Desenho do efeito visual de cada tipo de golpe.
 *
 * É AQUI que a "modelagem" dos golpes vive: uma função de desenho por MoveKind
 * (Melee, Projectile, Bolt, Shockwave), guiada pelos parâmetros do MoveDef
 * (cor, tamanho, trajetória...). Para mudar a aparência de UM golpe, mexa nos
 * parâmetros dele em MoveData.cpp; para criar um tipo de efeito novo, acrescente
 * um MoveKind e as funções correspondentes em MoveVisuals.cpp.
 *
 * O desenho é feito em dois passes (prática 03), chamados pela Application via Battle:
 *   drawOpaque()       partes sólidas (núcleo da esfera, pedras)
 *   drawTranslucent()  brilhos, rastros, raios e anéis (blend aditivo, sem escrever no z-buffer)
 */
#pragma once

#include "game/MoveData.hpp"
#include "math/Math3D.hpp"

// Tudo o que o desenho precisa saber sobre o golpe em andamento.
struct MoveFxContext {
    const MoveDef* def{nullptr};
    float t{0.0f};      // progresso do golpe, de 0 a 1
    float time{0.0f};   // segundos desde o início do golpe (para pulsar e piscar)
    Vec3 origin;        // posição do atacante (no chão)
    Vec3 target;        // posição do alvo (no chão)
    Vec3 p0, p1, p2, p3;   // curva de Bézier do projétil (p0 = saída, p3 = alvo)
};

namespace MoveVisuals {

void drawOpaque(const MoveFxContext& ctx);
void drawTranslucent(const MoveFxContext& ctx);

// Clarão da troca de Pokémon (saída e entrada). progress vai de 0 a 1.
void drawSwitchFlash(const Vec3& center, float progress, const Rgb& color);

}  // namespace MoveVisuals

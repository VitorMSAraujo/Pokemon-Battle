/*
 * MoveVisuals.hpp - Desenho procedural do efeito visual de cada tipo de golpe.
 *
 * Centraliza a renderização por categoria de ataque (MoveKind: Melee, Projectile,
 * Bolt, Shockwave), guiada pelos parâmetros definidos em MoveData.cpp (cor,
 * tamanho, trajetória, brilho).
 *
 * O desenho ocorre em dois passes (prática 03), chamados pela Application via Battle:
 *   drawOpaque()       partes sólidas (núcleo da esfera de energia, pedras)
 *   drawTranslucent()  brilhos, rastros, raios e anéis (blend aditivo, sem escrever no Z-Buffer)
 */
#pragma once

#include "game/MoveData.hpp"
#include "math/Math3D.hpp"

// Contexto com todos os dados necessários para desenhar o golpe no quadro atual
struct MoveFxContext {
    const MoveDef* def{nullptr}; // Definição do golpe (cor, brilho, tamanho e tempos)
    float t{0.0f};               // Progresso normalizado do golpe, de 0.0 a 1.0
    float time{0.0f};            // Tempo decorrido em segundos desde o início (para pulsar e piscar)
    Vec3 origin;                 // Posição do atacante (no chão)
    Vec3 target;                 // Posição do alvo (no chão)
    Vec3 p0, p1, p2, p3;         // Pontos de controle da curva de Bézier cúbica do projétil (prática 06)
};

namespace MoveVisuals {

// Passe 1: renderiza geometrias sólidas dos golpes (prática 03)
void drawOpaque(const MoveFxContext& ctx);

// Passe 2: renderiza auras, rastros, raios e ondas com blend aditivo (prática 03)
void drawTranslucent(const MoveFxContext& ctx);

// Clarão esférico exibido na saída e entrada durante a troca de Pokémon (progress de 0 a 1)
void drawSwitchFlash(const Vec3& center, float progress, const Rgb& color);

}
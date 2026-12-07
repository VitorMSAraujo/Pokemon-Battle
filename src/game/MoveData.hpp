/*
 * MoveData.hpp - DEFINIÇÃO DOS GOLPES (um lugar só).
 *
 * Cada golpe é um MoveDef: regras (nome, tipo, dano), a animação que o atacante
 * toca e a aparência do efeito (cor, tamanho, trajetória). Os golpes são
 * cadastrados em MoveData.cpp, uma linha por golpe, e os Pokémon apontam para
 * eles pelo id (veja Species.cpp).
 *
 * Tipos de golpe (MoveKind) - cada um tem um desenho pronto em fx/MoveVisuals.cpp:
 *   Melee      o atacante avança até o alvo e volta (investida); clarão no impacto
 *   Projectile esfera que sai do atacante e viaja em curva de Bézier até o alvo
 *   Bolt       raio em zigue-zague que cai do céu sobre o alvo
 *   Shockwave  anéis de choque que se expandem pelo chão até o alvo
 */
#pragma once

#include <string>
#include <vector>

#include "game/Type.hpp"

struct Rgb {
    float r, g, b;
};

enum class MoveKind { Melee, Projectile, Bolt, Shockwave };

struct MoveDef {
    // --- Regras ---
    std::string id;                 // chave usada em Species.cpp (ex.: "shadow_ball")
    std::string name;               // nome mostrado na HUD
    Type type{Type::Normal};
    int baseDamage{20};
    MoveKind kind{MoveKind::Melee};

    // --- Animação do atacante ---
    std::string animation{"Attack 1"};   // nome da animação no .glb ("Attack 1" ou "Attack 2")
    float minDuration{0.0f};             // duração mínima do golpe, em segundos

    // --- Linha do tempo (fração da duração do golpe, de 0 a 1) ---
    float launchAt{0.20f};   // quando o efeito sai / começa a viajar
    float impactAt{0.55f};   // quando o dano é aplicado

    // --- Aparência ---
    Rgb color{1.0f, 1.0f, 1.0f};   // cor principal (núcleo da esfera, clarão)
    Rgb glow{1.0f, 1.0f, 1.0f};    // cor do brilho em volta
    float size{0.30f};             // raio da esfera / tamanho do clarão / abertura do raio
    float arc{1.5f};               // altura extra da trajetória em curva
    bool grows{false};             // a esfera cresce durante a carga
    bool trail{false};             // deixa rastro enquanto voa
};

const MoveDef* findMove(const std::string& id);   // nullptr se não existir
const std::vector<MoveDef>& allMoves();

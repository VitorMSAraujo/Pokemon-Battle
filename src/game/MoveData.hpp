/*
 * MoveData.hpp - Definição centralizada (data-driven) dos golpes do jogo.
 *
 * Cada golpe é descrito por um MoveDef: regras (nome, tipo, dano), animação
 * executada pelo modelo .glb e parâmetros do efeito visual (cor, brilho,
 * tamanho, trajetória em curva de Bézier - prática 06).
 *
 * Categorias de efeito (MoveKind), implementadas em fx/MoveVisuals.cpp:
 *   Melee      o atacante avança até o alvo e volta (investida); clarão no impacto
 *   Projectile esfera de energia que viaja em curva de Bézier cúbica até o alvo (prática 06)
 *   Bolt       raio procedural em zigue-zague que cai do céu sobre o alvo
 *   Shockwave  anéis de choque (toroides) pelo chão + pedras arremessadas (prática 02)
 */
#pragma once

#include <string>
#include <vector>

#include "game/Type.hpp"

// Cor RGB normalizada no intervalo [0.0, 1.0]
struct Rgb {
    float r, g, b;
};

// Categoria visual e comportamental do golpe
enum class MoveKind { Melee, Projectile, Bolt, Shockwave };

struct MoveDef {
    // --- Regras ---
    std::string id;                 // Chave usada em Species.cpp (ex.: "shadow_ball")
    std::string name;               // Nome mostrado na HUD
    Type type{Type::Normal};
    int baseDamage{20};
    MoveKind kind{MoveKind::Melee};

    // --- Animação do atacante ---
    std::string animation{"Attack 1"};   // Nome da animação no .glb ("Attack 1" ou "Attack 2")
    float minDuration{0.0f};             // Duração mínima do golpe, em segundos

    // --- Linha do tempo (fração normalizada da duração do golpe, de 0.0 a 1.0) ---
    float launchAt{0.20f};   // Instante em que o efeito sai / começa a viajar
    float impactAt{0.55f};   // Instante exato em que o dano é aplicado ao alvo

    // --- Aparência e trajetória ---
    Rgb color{1.0f, 1.0f, 1.0f};   // Cor principal (núcleo da esfera, clarão, corpo do raio)
    Rgb glow{1.0f, 1.0f, 1.0f};    // Cor da aura luminosa externa (blend aditivo - prática 03)
    float size{0.30f};             // Raio da esfera / tamanho do clarão / abertura do raio
    float arc{1.5f};               // Altura extra dos pontos de controle P1 e P2 na curva de Bézier (prática 06)
    bool grows{false};             // Se true, a esfera cresce gradualmente durante a carga
    bool trail{false};             // Se true, desenha rastro de esferas ao longo da curva de Bézier
};

// Busca a definição de um golpe pelo identificador (retorna nullptr se não existir)
const MoveDef* findMove(const std::string& id);

// Retorna a lista completa de todos os golpes cadastrados
const std::vector<MoveDef>& allMoves();

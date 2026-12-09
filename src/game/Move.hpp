/*
 * Move.hpp - Estrutura de um golpe disponível para um Pokémon na batalha.
 *
 * Guarda os dados exibidos na HUD (nome, tipo, dano base) e o ponteiro 'def'
 * para a definição visual e temporal completa em MoveData.cpp (animação,
 * trajetória de Bézier, cores e tempos), usada pela Battle na execução.
 */
#pragma once

#include <functional>
#include <memory>
#include <string>

#include "fx/Effect.hpp"

struct MoveDef;

struct Move {
    std::string name;         // Nome do golpe exibido na interface
    std::string type;         // Nome do tipo em português (sem acento), usado pela HUD
    int baseDamage{0};        // Dano base causado ao atingir o alvo
    std::function<std::unique_ptr<Effect>()> makeEffect;   // Reservado para efeitos polimórficos (Effect)
    const MoveDef* def{nullptr};                           // Ponteiro para a definição completa em MoveData.cpp
};

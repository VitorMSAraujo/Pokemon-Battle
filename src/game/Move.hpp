/*
 * Move.hpp - Um golpe que um Pokémon tem disponível na batalha.
 *
 * É só uma cópia leve dos dados que a HUD mostra (nome, tipo, dano) mais o
 * ponteiro 'def' para a definição completa em MoveData.cpp (animação, efeito
 * visual, tempos), que é o que a Battle usa para executar o golpe.
 */
#pragma once

#include <functional>
#include <memory>
#include <string>

#include "fx/Effect.hpp"

struct MoveDef;

struct Move {
    std::string name;
    std::string type;         // nome do tipo em português, usado pela HUD
    int baseDamage{0};
    std::function<std::unique_ptr<Effect>()> makeEffect;   // reservado para efeitos por classe (Effect)
    const MoveDef* def{nullptr};                           // definição completa do golpe
};

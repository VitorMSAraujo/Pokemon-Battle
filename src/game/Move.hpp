/*
 * Move.hpp - CONTRATO de um golpe (Fase 2, Integrante C; efeitos na Fase 4).
 *
 * Um golpe é só dado: nome, tipo, dano base e a fábrica do Effect correspondente.
 */
#pragma once

#include <functional>
#include <memory>
#include <string>

#include "fx/Effect.hpp"

struct Move {
    std::string name;
    std::string type;
    int baseDamage{0};
    std::function<std::unique_ptr<Effect>()> makeEffect;   // cria o efeito visual do golpe
};

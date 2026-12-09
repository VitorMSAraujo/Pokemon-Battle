/*
 * Species.hpp - Tabela de cadastro dos Pokémon jogáveis.
 *
 * Associa cada modelo .glb aos seus atributos de jogo: nome de exibição, time
 * (pasta assets/models/team_1 ou team_2), tipos elementais, altura normalizada
 * na cena (prática 02), HP e os 4 golpes vinculados por ID a MoveData.cpp.
 */
#pragma once

#include <array>
#include <string>
#include <vector>

#include "game/Type.hpp"

struct Species {
    const char* key;      // Nome do arquivo .glb sem extensão, em minúsculas
    const char* name;     // Nome mostrado na HUD
    int team;             // 1 ou 2: pasta assets/models/team_1 ou team_2
    Type type1;           // Tipo elemental primário
    Type type2;           // Tipo elemental secundário (Type::None se possuir apenas um)
    float height;         // Altura normalizada na cena em unidades de mundo (prática 02)
    int hp;               // Pontos de vida máximos
    std::array<const char*, 4> moves;   // IDs dos 4 golpes, mapeados nas teclas 1 a 4
};

const std::vector<Species>& allSpecies();
const Species* findSpecies(const std::string& key);      // Retorna nullptr se não existir
std::vector<const Species*> teamSpecies(int team);       // Retorna as espécies do time 1 ou 2
std::string modelPath(const Species& species);           // Monta "assets/models/team_1/charizard.glb"
std::string keyFromPath(const std::string& path);        // Extrai ".../Charizard.glb" -> "charizard"

// Confere se todos os IDs de golpes citados na tabela existem em MoveData.cpp.
bool validateGameData();

/*
 * Species.hpp - DEFINIÇÃO DOS POKÉMON (um lugar só).
 *
 * Cada Pokémon jogável é uma linha da tabela em Species.cpp: nome, time (pasta do
 * .glb), tipos, altura na cena, vida e os 4 golpes (ids de MoveData.cpp).
 * O Pokémon que não estiver na tabela não é jogável (ex.: mega_charizard_x).
 */
#pragma once

#include <array>
#include <string>
#include <vector>

#include "game/Type.hpp"

struct Species {
    const char* key;      // nome do arquivo .glb sem extensão, em minúsculas
    const char* name;     // nome mostrado na HUD
    int team;             // 1 ou 2: pasta assets/models/team_1 ou team_2
    Type type1;
    Type type2;           // Type::None se tiver um tipo só
    float height;         // altura na cena (em unidades)
    int hp;
    std::array<const char*, 4> moves;   // ids dos golpes, nas teclas 1 a 4
};

const std::vector<Species>& allSpecies();
const Species* findSpecies(const std::string& key);      // nullptr se não existir
std::vector<const Species*> teamSpecies(int team);       // team = 1 ou 2
std::string modelPath(const Species& species);           // "assets/models/team_1/charizard.glb"
std::string keyFromPath(const std::string& path);        // ".../Charizard.glb" -> "charizard"

// Confere se todos os golpes citados na tabela existem. Avisa no console e
// devolve false se achar algum erro de digitação.
bool validateGameData();

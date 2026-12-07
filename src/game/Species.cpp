/*
 * Species.cpp - AQUI SE DEFINEM OS POKÉMON.
 *
 * Para acrescentar um Pokémon, ponha o .glb em assets/models/team_N e escreva
 * uma linha na tabela abaixo. Os golpes são os ids de MoveData.cpp.
 *
 * A altura é a que o Pokémon terá na cena (todos os modelos são redimensionados
 * para ela, não importa a escala do arquivo). Ajuste a olho.
 */
#include "game/Species.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <iostream>

#include "game/MoveData.hpp"

namespace {

const std::vector<Species> TABELA = {
    //  arquivo (.glb)       nome                 time  tipo 1          tipo 2          altura  hp   golpes (teclas 1 a 4)
    // ---- Time 1 ----
    {"charizard",         "Charizard",          1, Type::Fire,     Type::Flying,   2.4f, 100, {"dragon_claw", "flamethrower", "wing_attack", "earthquake"}},
    {"garchomp",          "Garchomp",           1, Type::Dragon,   Type::Ground,   2.3f, 100, {"earthquake", "dragon_claw", "dragon_pulse", "crunch"}},
    {"hisuian_samurott",  "Hisuian Samurott",   1, Type::Water,    Type::Dark,     2.0f, 100, {"water_pulse", "dark_pulse", "crunch", "close_combat"}},
    {"lucario",           "Lucario",            1, Type::Fighting, Type::Steel,    1.6f, 100, {"aura_sphere", "close_combat", "flash_cannon", "shadow_ball"}},
    {"mimikyu",           "Mimikyu",            1, Type::Ghost,    Type::Fairy,    0.8f, 100, {"shadow_ball", "play_rough", "moonblast", "quick_attack"}},
    {"snorlax",           "Snorlax",            1, Type::Normal,   Type::None,     2.8f, 100, {"body_slam", "hyper_beam", "earthquake", "rock_throw"}},
    // ---- Time 2 ----
    {"altaria",           "Altaria",            2, Type::Dragon,   Type::Flying,   1.9f, 100, {"dragon_pulse", "dragon_claw", "wing_attack", "flamethrower"}},
    {"gengar",            "Gengar",             2, Type::Ghost,    Type::Poison,   1.5f, 100, {"shadow_ball", "sludge_bomb", "psychic", "thunderbolt"}},
    {"metagross_shiny",   "Metagross",          2, Type::Steel,    Type::Psychic,  2.0f, 100, {"flash_cannon", "iron_head", "psychic", "earthquake"}},
    {"pikachu",           "Pikachu",            2, Type::Electric, Type::None,     0.9f, 100, {"thunderbolt", "thunder", "quick_attack", "water_pulse"}},
    {"swampert",          "Swampert",           2, Type::Water,    Type::Ground,   1.9f, 100, {"hydro_pump", "earthquake", "rock_throw", "body_slam"}},
    {"tyranitar",         "Tyranitar",          2, Type::Rock,     Type::Dark,     2.3f, 100, {"rock_throw", "crunch", "earthquake", "dark_pulse"}},
};

std::string toLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return std::tolower(c); });
    return s;
}

}  // namespace

const std::vector<Species>& allSpecies() {
    return TABELA;
}

const Species* findSpecies(const std::string& key) {
    for (const Species& s : TABELA) {
        if (key == s.key) return &s;
    }
    return nullptr;
}

std::vector<const Species*> teamSpecies(int team) {
    std::vector<const Species*> out;
    for (const Species& s : TABELA) {
        if (s.team == team) out.push_back(&s);
    }
    return out;
}

std::string modelPath(const Species& species) {
    return "assets/models/team_" + std::to_string(species.team) + "/" + species.key + ".glb";
}

std::string keyFromPath(const std::string& path) {
    return toLower(std::filesystem::path(path).stem().string());
}

bool validateGameData() {
    bool ok = true;
    for (const Species& s : TABELA) {
        for (const char* id : s.moves) {
            if (!findMove(id)) {
                std::cerr << "ERRO nos dados: " << s.name << " usa o golpe \"" << id
                          << "\", que não existe em MoveData.cpp\n";
                ok = false;
            }
        }
    }
    return ok;
}

#pragma once

#include <array>
#include <string>

#include "game/Battle.hpp"
#include "game/Pokemon.hpp"

// Modo exibido no painel inferior direito da HUD
enum class HudMenuMode {
    Moves,         // Grade 2x2 de golpes + botao [T] Trocar Pokemon
    Switch,        // Grade de slots para troca voluntaria no turno
    ForcedSwitch   // Grade de slots obrigatoria quando o Pokemon ativo desmaia
};

// Dados de cada slot de um time
struct HudTeamSlot {
    std::string name;
    int hp{100};
    int hpMax{100};
    bool present{false};   // true quando ha um Pokemon nesse slot
    bool fainted{false};   // true = pokebola escura e indisponivel para troca
    bool active{false};    // true = Pokemon atualmente em campo
};

// Contexto opcional para integrar os times e o menu de troca
struct HudState {
    static constexpr int TEAM_SIZE = 3;   // Pokemon por time (igual a Team::SIZE)

    std::array<HudTeamSlot, TEAM_SIZE> playerTeam{};
    std::array<HudTeamSlot, TEAM_SIZE> opponentTeam{};
    HudMenuMode menuMode{HudMenuMode::Moves};
    int highlightedSlot{-1};    // destaca um slot na grade de troca (0..TEAM_SIZE-1)
    std::string customMessage;  // se preenchida, substitui o texto do dialogo
};

class Hud {
public:
    // Assinatura original mantida para compatibilidade direta com Application.cpp
    void draw(
        const Pokemon& player,
        const Pokemon& opponent,
        const Battle& battle,
        bool paused
    ) const;

    // Versao completa com as pokebolas reais de cada lado e o menu de troca
    void draw(
        const Pokemon& player,
        const Pokemon& opponent,
        const Battle& battle,
        bool paused,
        const HudState& state
    ) const;
};

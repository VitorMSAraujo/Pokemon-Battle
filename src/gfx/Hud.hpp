#pragma once

#include <array>
#include <string>

#include "game/Battle.hpp"
#include "game/Pokemon.hpp"

// Modo exibido no painel inferior direito da HUD
enum class HudMenuMode {
    Moves,         // Grade 2x2 de golpes + botao [T] Trocar Pokemon
    Switch,        // Grade de 6 slots para troca voluntaria no turno
    ForcedSwitch   // Grade de 6 slots obrigatoria quando o Pokemon ativo desmaia
};

// Dados de cada um dos 6 slots de um time
struct HudTeamSlot {
    std::string name;
    int hp{100};
    int hpMax{100};
    bool present{false};   // true quando ha um Pokemon nesse slot
    bool fainted{false};   // true = pokebola escura e indisponivel para troca
    bool active{false};    // true = Pokemon atualmente em campo
};

// Contexto opcional para integrar times de 6 Pokemon e menu de troca
struct HudState {
    static constexpr int TEAM_SIZE = 6;

    std::array<HudTeamSlot, TEAM_SIZE> playerTeam{};
    std::array<HudTeamSlot, TEAM_SIZE> opponentTeam{};
    HudMenuMode menuMode{HudMenuMode::Moves};
    int highlightedSlot{-1};    // destaca um slot na grade de troca (0..5)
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

    // Versao completa com suporte a 6 pokebolas reais por lado e menu de troca
    void draw(
        const Pokemon& player,
        const Pokemon& opponent,
        const Battle& battle,
        bool paused,
        const HudState& state
    ) const;
};

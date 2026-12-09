/*
 * Hud.hpp - Interface 2D de batalha (HUD) renderizada sobre a cena 3D.
 *
 * Responsabilidades:
 *   - exibir as placas superiores de status (nome, barra de HP e Pokébolas do time)
 *     para o jogador e para o oponente;
 *   - apresentar a caixa de diálogo/narração do turno no canto inferior esquerdo;
 *   - alternar o painel de ações no canto inferior direito entre a grade 2x2 de
 *     golpes (com botão de troca) e a grade de seleção de Pokémon do time.
 */
#pragma once

#include <array>
#include <string>

#include "game/Battle.hpp"
#include "game/Pokemon.hpp"

// Modo exibido no painel inferior direito da HUD.
enum class HudMenuMode {
    Moves,         // Grade 2x2 de golpes + botão [T] Trocar Pokémon
    Switch,        // Grade de slots para troca voluntária no turno
    ForcedSwitch   // Grade de slots obrigatória quando o Pokémon ativo desmaia
};

// Estado resumido de cada slot de um time exibido nas bandejas e no menu de troca.
struct HudTeamSlot {
    std::string name;
    int hp{100};
    int hpMax{100};
    bool present{false};   // true quando há um Pokémon ocupado nesse slot
    bool fainted{false};   // true = Pokébola apagada e indisponível para troca
    bool active{false};    // true = Pokémon atualmente em campo
};

// Contexto completo opcional para integrar os times completos e o menu de troca.
struct HudState {
    static constexpr int TEAM_SIZE = 3;   // Pokémon por time (espelha Team::SIZE)

    std::array<HudTeamSlot, TEAM_SIZE> playerTeam{};
    std::array<HudTeamSlot, TEAM_SIZE> opponentTeam{};
    HudMenuMode menuMode{HudMenuMode::Moves};
    int highlightedSlot{-1};    // destaca um slot na grade de troca (0..TEAM_SIZE-1)
    std::string customMessage;  // quando preenchida, substitui a mensagem automática do turno
};

class Hud {
public:
    // Sobrecarga simplificada que sintetiza times padrão a partir dos combatentes ativos.
    void draw(
        const Pokemon& player,
        const Pokemon& opponent,
        const Battle& battle,
        bool paused
    ) const;

    // Renderiza a HUD completa com os times reais, Pokébolas e menu de troca.
    void draw(
        const Pokemon& player,
        const Pokemon& opponent,
        const Battle& battle,
        bool paused,
        const HudState& state
    ) const;
};

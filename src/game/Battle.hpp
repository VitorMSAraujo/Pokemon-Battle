/*
 * Battle.hpp - Máquina de estados e regras da batalha Pokémon por turnos.
 *
 * Controla o fluxo completo da partida: escolha de golpes, cálculo da trajetória
 * em curva de Bézier dos projéteis (prática 06), animações de investida e troca
 * por interpolação (prática 02), aplicação de dano, desmaios e sincronização
 * dos efeitos visuais em dois passes (prática 03).
 */
#pragma once

#include <string>

#include "fx/MoveVisuals.hpp"
#include "game/MoveData.hpp"
#include "game/Pokemon.hpp"
#include "game/Team.hpp"

// Estados da máquina de estados da batalha
enum class BattleState {
    ChoosingMove,      // O jogador escolhe um golpe (ou abre o menu de troca)
    ExecutingAttack,   // Um golpe está em andamento (animação e efeito visual)
    Fainting,          // Animação de desmaio do Pokémon derrotado
    Switching,         // Um Pokémon sai de campo (encolhe) e outro entra (cresce)
    ForcedSwitch,      // O Pokémon do jogador desmaiou: precisa escolher o próximo
    Finished           // Um dos times ficou sem Pokémon vivos (fim da partida)
};

class Battle {
public:
    Battle(Team& playerTeam, Team& opponentTeam);

    // Avança a lógica da batalha, temporizadores de ataque e trocas em dt segundos
    void update(float dt);

    // --- Ações do jogador ---
    void chooseMove(int index);          // Golpe 0..3 do Pokémon em campo
    bool requestSwitch(int slot);        // Troca para o slot 0..5 do time (true se começou)
    void toggleSwitchMenu();             // Abre/fecha o menu de troca (tecla T)

    // Efeito visual do golpe/troca em andamento, em dois passes (prática 03):
    // opacos junto com os Pokémon, translúcidos depois deles.
    void drawOpaque() const;
    void drawTranslucent() const;

    // Retorna true enquanto houver animação bloqueando a entrada do jogador
    bool isBusy() const {
        return state == BattleState::ExecutingAttack ||
            state == BattleState::Fainting ||
            state == BattleState::Switching;
    }

    bool hasStarted() const {
        return started;
    }

    BattleState getState() const {
        return state;
    }

    bool isPlayerTurn() const {
        return playerTurn;
    }

    bool isSwitchMenuOpen() const { return switchMenu; }
    bool needsForcedSwitch() const { return state == BattleState::ForcedSwitch; }
    bool didPlayerWin() const { return !opponentTeam.hasAlive(); }

    // Texto do que está acontecendo ("Charizard usou Lança-chamas!"); vazio se não há nada a dizer.
    const std::string& statusMessage() const { return message; }

    // Reinicia ambos os times e restaura a batalha para o estado inicial
    void reset();

private:
    enum class SwitchReason { Voluntary, AfterFaint };

    Team& playerTeam;
    Team& opponentTeam;

    BattleState state{BattleState::ChoosingMove};

    int selectedMove{-1};
    const MoveDef* currentMove{nullptr};   // Definição do golpe em andamento (MoveData.cpp)

    // Controle temporal do ataque
    float attackTime{0.0f};
    float attackDuration{0.0f};

    // Posições utilizadas na interpolação da investida (Melee)
    Vec3 startPosition;
    Vec3 retreatPosition;
    Vec3 attackPosition;

    // Controle do impacto (garante que o dano seja aplicado uma única vez)
    bool impactTriggered{false};

    // Interpola o movimento de recuo, avanço e retorno do atacante na investida
    void updateTackle(float t);

    // Pontos de controle da curva de Bézier cúbica do projétil (prática 06)
    Vec3 p0;
    Vec3 p1;
    Vec3 p2;
    Vec3 p3;

    // Controle dos turnos
    bool playerTurn{true};
    bool started{false};

    // Controle da animação de troca de Pokémon
    bool switchMenu{false};
    bool switchIsPlayer{true};
    SwitchReason switchReason{SwitchReason::Voluntary};
    int switchTarget{-1};
    float switchTime{0.0f};
    bool switchSwapped{false};

    std::string message;

    // Identifica o atacante e o alvo (Pokémon em campo de cada lado)
    Pokemon& attacker();
    Pokemon& target();

    // Monta o contexto de dados que o MoveVisuals precisa para desenhar o golpe
    MoveFxContext makeFxContext() const;

    // Controle interno dos ataques e desmaios
    void startAttack(int index);
    void applyImpact();
    void enemyAttack();
    void updateFainting();

    // Controle interno das trocas
    void beginSwitch(bool isPlayer, int slot, SwitchReason reason);
    void updateSwitching(float dt);
    void finishSwitch();
};

#pragma once

#include <string>

#include "fx/MoveVisuals.hpp"
#include "game/MoveData.hpp"
#include "game/Pokemon.hpp"
#include "game/Team.hpp"

// Estados da batalha
enum class BattleState {
    ChoosingMove,      // o jogador escolhe um golpe (ou abre o menu de troca)
    ExecutingAttack,   // um golpe esta em andamento
    Fainting,          // animacao de desmaio
    Switching,         // um Pokemon sai de campo e outro entra
    ForcedSwitch,      // o Pokemon do jogador desmaiou: ele precisa escolher o proximo
    Finished           // um dos times ficou sem Pokemon
};

class Battle {
public:
    Battle(Team& playerTeam, Team& opponentTeam);

    void update(float dt);

    // --- Acoes do jogador ---
    void chooseMove(int index);          // golpe 0..3 do Pokemon em campo
    bool requestSwitch(int slot);        // troca para o slot 0..5 do time (true se comecou)
    void toggleSwitchMenu();             // abre/fecha o menu de troca (tecla T)

    // Efeito visual do golpe/troca em andamento, em dois passes (pratica 03):
    // opacos junto com os Pokemon, translucidos depois deles.
    void drawOpaque() const;
    void drawTranslucent() const;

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

    // Texto do que esta acontecendo ("Charizard usou Lanca-chamas!"); vazio se nao ha nada a dizer.
    const std::string& statusMessage() const { return message; }

    void reset();

private:
    enum class SwitchReason { Voluntary, AfterFaint };

    Team& playerTeam;
    Team& opponentTeam;

    BattleState state{BattleState::ChoosingMove};

    int selectedMove{-1};
    const MoveDef* currentMove{nullptr};   // definicao do golpe em andamento (MoveData.cpp)

    // Controle temporal do ataque
    float attackTime{0.0f};
    float attackDuration{0.0f};

    // Posicoes utilizadas na investida
    Vec3 startPosition;
    Vec3 retreatPosition;
    Vec3 attackPosition;

    // Controle do impacto
    bool impactTriggered{false};

    void updateTackle(float t);

    // Pontos de controle da curva de Bezier do projetil
    Vec3 p0;
    Vec3 p1;
    Vec3 p2;
    Vec3 p3;

    // Controle dos turnos
    bool playerTurn{true};
    bool started{false};

    // Troca de Pokemon
    bool switchMenu{false};
    bool switchIsPlayer{true};
    SwitchReason switchReason{SwitchReason::Voluntary};
    int switchTarget{-1};
    float switchTime{0.0f};
    bool switchSwapped{false};

    std::string message;

    // Identifica o atacante e o alvo (Pokemon em campo de cada lado)
    Pokemon& attacker();
    Pokemon& target();

    // Dados que o desenho do golpe precisa
    MoveFxContext makeFxContext() const;

    // Controle dos ataques
    void startAttack(int index);
    void applyImpact();
    void enemyAttack();
    void updateFainting();

    // Controle das trocas
    void beginSwitch(bool isPlayer, int slot, SwitchReason reason);
    void updateSwitching(float dt);
    void finishSwitch();
};

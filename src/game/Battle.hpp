#pragma once

#include "fx/MoveVisuals.hpp"
#include "game/MoveData.hpp"
#include "game/Pokemon.hpp"

// Estados da batalha
enum class BattleState {
    ChoosingMove,
    ExecutingAttack,
    Fainting,
    Finished
};

class Battle {
public:
    Battle(Pokemon& player, Pokemon& opponent);

    void update(float dt);
    void chooseMove(int index);

    // Efeito visual do golpe em andamento, em dois passes (prática 03):
    // opacos junto com os Pokémon, translúcidos depois deles.
    void drawOpaque() const;
    void drawTranslucent() const;

    bool isBusy() const {
        return state == BattleState::ExecutingAttack ||
            state == BattleState::Fainting;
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
    void reset();

private:
    Pokemon& player;
    Pokemon& opponent;

    BattleState state{BattleState::ChoosingMove};

    int selectedMove{-1};
    const MoveDef* currentMove{nullptr};   // definição do golpe em andamento (MoveData.cpp)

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

    // Identifica o atacante e o alvo
    Pokemon& attacker();
    Pokemon& target();

    // Dados que o desenho do golpe precisa
    MoveFxContext makeFxContext() const;

    // Controle dos ataques
    void startAttack(int index);
    void applyImpact();
    void enemyAttack();
    void updateFainting();
};

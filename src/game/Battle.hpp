#pragma once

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
    void draw() const;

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

    // Controle do projetil
    bool projectileActive{false};

    Vec3 projectilePosition;

    // Pontos de controle da curva
    Vec3 p0;
    Vec3 p1;
    Vec3 p2;
    Vec3 p3;

    void updateProjectile(float t);

    // Controle dos turnos
    bool playerTurn{true};
    bool started{false};

    // Identifica o atacante e o alvo
    Pokemon& attacker();
    Pokemon& target();

    // Controle dos ataques
    void startAttack(int index);
    void applyImpact();
    void enemyAttack();
    void updateFainting();
};
#include "game/Battle.hpp"

#include <iostream>
#include <algorithm>
#include "math/Bezier.hpp"
#include <GL/glut.h>
#include <random>

Battle::Battle(Pokemon& player, Pokemon& opponent)
    : player(player), opponent(opponent) {
}

void Battle::chooseMove(int index) {

    if (state != BattleState::ChoosingMove || !playerTurn) {
        return;
    }

    if (index < 0 ||
        index >= static_cast<int>(player.moves.size())) {
        return;
    }

    startAttack(index);
}

void Battle::update(float dt) {
    // Atualiza a animacao de desmaio
    if (state == BattleState::Fainting) {
        updateFainting();
        return;
    }

    // Atualiza somente se existir um ataque em andamento
    if (state != BattleState::ExecutingAttack) {
        return;
    }

    Pokemon& atk = attacker();
    Pokemon& def = target();

    attackTime += dt;

    float t = std::clamp(
        attackTime / attackDuration,
        0.0f,
        1.0f
    );

    // Executa o golpe selecionado
    if (selectedMove == 0) {
        updateTackle(t);
    }

    else if (selectedMove == 1) {
        updateProjectile(t);
    }

    // Aguarda o termino do ataque e da reacao ao dano
    if (t >= 1.0f &&
        !atk.isPlayingOnce() &&
        !def.isPlayingOnce()) {

        projectileActive = false;

        atk.transform.position = startPosition;

        atk.state = PokemonState::Idle;

        selectedMove = -1;

        // Verifica se o alvo perdeu toda a vida
        if (def.hp <= 0) {

        state = BattleState::Fainting;

        def.playAnimation("Down", false);

        std::cout << def.name
                << " desmaiou!\n";

        return;
    }

        def.state = PokemonState::Idle;

        // Se o jogador atacou, passa para o oponente
        if (playerTurn) {

            enemyAttack();

        }

        // Se o oponente atacou, devolve o turno ao jogador
        else {

            playerTurn = true;

            state = BattleState::ChoosingMove;

            std::cout << "\n--- Turno do jogador ---\n";
            std::cout << "Escolha um golpe.\n";
        }
    }
}
void Battle::updateTackle(float t) {

    Pokemon& atk = attacker();

    // Recuar
    if (t < 0.20f) {

        atk.transform.position = lerp(
            startPosition,
            retreatPosition,
            t / 0.20f
        );

    }

    // Avancar
    else if (t < 0.55f) {

        atk.transform.position = lerp(
            retreatPosition,
            attackPosition,
            (t - 0.20f) / 0.35f
        );

    }

    // Retornar
    else {

        atk.transform.position = lerp(
            attackPosition,
            startPosition,
            (t - 0.55f) / 0.45f
        );

    }

    // Momento do impacto
    if (t >= 0.55f) {
        applyImpact();
    }
}

void Battle::updateProjectile(float t) {

    // Preparacao
    if (t < 0.20f) {

        projectileActive = false;

    }

    // Deslocamento
    else if (t < 0.75f) {

        projectileActive = true;

        float projectileT = (t - 0.20f) / 0.55f;

        projectilePosition = bezier(
            p0, p1, p2, p3, projectileT
        );

    }

    // Impacto
    else {

        projectileActive = false;

        applyImpact();
    }
}
void Battle::draw() const {

    if (!projectileActive) return;

    // Salva os estados do OpenGL
    glPushAttrib(GL_ENABLE_BIT |
                 GL_CURRENT_BIT |
                 GL_DEPTH_BUFFER_BIT);

    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_BLEND);

    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);

    glPushMatrix();

        glTranslatef(
            projectilePosition.x,
            projectilePosition.y,
            projectilePosition.z
        );

        glColor3f(0.1f, 0.6f, 1.0f);

        glutSolidSphere(0.25f, 24, 24);

    glPopMatrix();

    // Restaura os estados anteriores
    glPopAttrib();
}

Pokemon& Battle::attacker() {
    return playerTurn ? player : opponent;
}

Pokemon& Battle::target() {
    return playerTurn ? opponent : player;
}

void Battle::startAttack(int index) {

    Pokemon& atk = attacker();
    Pokemon& def = target();

    selectedMove = index;
    started = true;

    // Seleciona a animacao
    bool animationStarted = atk.playAnimation(
        index == 0 ? "Attack 1" : "Attack 2",
        false
    );

    if (!animationStarted && index == 1) {
        animationStarted = atk.playAnimation("Attack 1", false);
    }

    // Inicializa o tempo do ataque
    attackTime = 0.0f;

    attackDuration = animationStarted
        ? std::max(0.001f, atk.animationDuration())
        : 1.5f;

    impactTriggered = false;

    // Posicoes da investida
    startPosition = atk.transform.position;

    Vec3 direction = def.transform.position - startPosition;

    retreatPosition = startPosition - direction * 0.1f;
    attackPosition = startPosition + direction * 0.65f;

    // Preparacao do projetil
    projectileActive = false;

    p0 = startPosition + direction * 0.18f;
    p0.y += 1.2f;

    p3 = def.transform.position;
    p3.y += 1.0f;

    p1 = lerp(p0, p3, 0.33f);
    p2 = lerp(p0, p3, 0.66f);

    p1.y += 1.5f;
    p2.y += 1.5f;

    projectilePosition = p0;

    // Atualiza os estados
    state = BattleState::ExecutingAttack;
    atk.state = PokemonState::Attacking;

    std::cout << "\n" << atk.name << " usou "
              << atk.moves[index].name << "!\n";
}

void Battle::applyImpact() {

    // Impede aplicar dano varias vezes
    if (impactTriggered) return;

    impactTriggered = true;

    Pokemon& atk = attacker();
    Pokemon& def = target();

    int damage = atk.moves[selectedMove].baseDamage;

    // Aplica o dano sem deixar a vida negativa
    def.hp = std::max(0, def.hp - damage);

    def.state = PokemonState::Hit;

    def.playAnimation("Damage 1", false);

    std::cout << def.name << " recebeu "
              << damage << " de dano!\n";

    std::cout << def.name << " HP: "
              << def.hp << "/" << def.hpMax << "\n";
}

void Battle::enemyAttack() {

    if (opponent.moves.empty()) {
        playerTurn = true;
        state = BattleState::ChoosingMove;
        return;
    }

    // Gerador de numeros aleatorios
    static std::mt19937 rng(std::random_device{}());

    std::uniform_int_distribution<int> distribution(
        0,
        static_cast<int>(opponent.moves.size()) - 1
    );

    int index = distribution(rng);

    playerTurn = false;

    std::cout << "\n--- Turno do oponente ---\n";

    startAttack(index);
}

void Battle::updateFainting() {

    Pokemon& def = target();

    // Aguarda a animacao de desmaio terminar
    if (def.isPlayingOnce()) {
        return;
    }

    def.state = PokemonState::Fainted;

    state = BattleState::Finished;

    if (playerTurn) {
        std::cout << "\nVITORIA!\n";
    }
    else {
        std::cout << "\nDERROTA!\n";
    }

    std::cout << "Pressione R para reiniciar.\n";
}
void Battle::reset() {

    // Recupera a vida
    player.hp = player.hpMax;
    opponent.hp = opponent.hpMax;

    // Recupera os estados dos Pokemon
    player.state = PokemonState::Idle;
    opponent.state = PokemonState::Idle;

    // Retorna as animacoes de repouso
    if (!player.playAnimation("Battle Idle")) {
        player.playAnimation("Idle");
    }

    if (!opponent.playAnimation("Battle Idle")) {
        opponent.playAnimation("Idle");
    }

    // Reinicia as variaveis da batalha
    state = BattleState::ChoosingMove;

    playerTurn = true;
    started = false;

    selectedMove = -1;

    attackTime = 0.0f;
    attackDuration = 0.0f;

    impactTriggered = false;
    projectileActive = false;

    std::cout << "\n--- Nova batalha ---\n";

    std::cout << player.name << " HP: "
              << player.hp << "/" << player.hpMax << "\n";

    std::cout << opponent.name << " HP: "
              << opponent.hp << "/" << opponent.hpMax << "\n";

    std::cout << "Escolha um golpe.\n";
}

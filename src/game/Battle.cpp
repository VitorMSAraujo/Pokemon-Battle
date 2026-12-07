#include "game/Battle.hpp"

#include <iostream>
#include <algorithm>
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

    // Executa o golpe selecionado, conforme o tipo definido em MoveData.cpp:
    // investida move o atacante; os demais (projetil, raio, onda) apenas
    // aguardam o instante do impacto, e o desenho acompanha o tempo (t).
    if (currentMove && currentMove->kind == MoveKind::Melee) {
        updateTackle(t);
    }
    else if (t >= (currentMove ? currentMove->impactAt : 0.75f)) {
        applyImpact();
    }

    // Aguarda o termino do ataque e da reacao ao dano
    if (t >= 1.0f &&
        !atk.isPlayingOnce() &&
        !def.isPlayingOnce()) {

        atk.transform.position = startPosition;

        atk.state = PokemonState::Idle;

        selectedMove = -1;
        currentMove = nullptr;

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

    // Momento do impacto (fracao do golpe) vem da definicao do golpe
    const float impactAt = currentMove ? currentMove->impactAt : 0.55f;
    const float retreatEnd = impactAt * 0.36f;

    // Recuar
    if (t < retreatEnd) {

        atk.transform.position = lerp(
            startPosition,
            retreatPosition,
            t / retreatEnd
        );

    }

    // Avancar
    else if (t < impactAt) {

        atk.transform.position = lerp(
            retreatPosition,
            attackPosition,
            (t - retreatEnd) / (impactAt - retreatEnd)
        );

    }

    // Retornar
    else {

        atk.transform.position = lerp(
            attackPosition,
            startPosition,
            (t - impactAt) / (1.0f - impactAt)
        );

    }

    // Momento do impacto
    if (t >= impactAt) {
        applyImpact();
    }
}

MoveFxContext Battle::makeFxContext() const {

    const Pokemon& def = playerTurn ? opponent : player;

    MoveFxContext ctx;
    ctx.def = currentMove;
    ctx.t = attackDuration > 0.0f
        ? std::clamp(attackTime / attackDuration, 0.0f, 1.0f)
        : 0.0f;
    ctx.time = attackTime;
    ctx.origin = startPosition;
    ctx.target = def.transform.position;
    ctx.p0 = p0;
    ctx.p1 = p1;
    ctx.p2 = p2;
    ctx.p3 = p3;
    return ctx;
}

void Battle::drawOpaque() const {

    if (state != BattleState::ExecutingAttack || !currentMove) return;

    MoveVisuals::drawOpaque(makeFxContext());
}

void Battle::drawTranslucent() const {

    if (state != BattleState::ExecutingAttack || !currentMove) return;

    MoveVisuals::drawTranslucent(makeFxContext());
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

    // Definicao do golpe (animacao, tempos e aparencia vem de MoveData.cpp)
    currentMove = atk.moves[index].def;

    // Seleciona a animacao do atacante
    const std::string animation = currentMove
        ? currentMove->animation
        : (index == 0 ? "Attack 1" : "Attack 2");

    bool animationStarted = atk.playAnimation(animation, false);

    if (!animationStarted && animation != "Attack 1") {
        animationStarted = atk.playAnimation("Attack 1", false);
    }

    // Inicializa o tempo do ataque
    attackTime = 0.0f;

    const float minDuration = currentMove ? currentMove->minDuration : 0.0f;

    attackDuration = animationStarted
        ? std::max({0.001f, atk.animationDuration(), minDuration})
        : std::max(1.5f, minDuration);

    impactTriggered = false;

    // Posicoes da investida
    startPosition = atk.transform.position;

    Vec3 direction = def.transform.position - startPosition;

    retreatPosition = startPosition - direction * 0.1f;
    attackPosition = startPosition + direction * 0.65f;

    // Curva de Bezier do projetil (altura do arco vem do golpe)
    p0 = startPosition + direction * 0.18f;
    p0.y += 1.2f;

    p3 = def.transform.position;
    p3.y += 1.0f;

    p1 = lerp(p0, p3, 0.33f);
    p2 = lerp(p0, p3, 0.66f);

    const float arc = currentMove ? currentMove->arc : 1.5f;

    p1.y += arc;
    p2.y += arc;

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
    currentMove = nullptr;

    std::cout << "\n--- Nova batalha ---\n";

    std::cout << player.name << " HP: "
              << player.hp << "/" << player.hpMax << "\n";

    std::cout << opponent.name << " HP: "
              << opponent.hp << "/" << opponent.hpMax << "\n";

    std::cout << "Escolha um golpe.\n";
}

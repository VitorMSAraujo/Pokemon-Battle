#include "game/Battle.hpp"

#include <algorithm>
#include <iostream>
#include <random>

namespace {

// Duração (em segundos) de cada fase da troca de Pokémon
constexpr float SWITCH_OUT_TIME = 0.40f;   // O Pokémon em campo encolhe e some
constexpr float SWITCH_IN_TIME = 0.55f;    // O novo Pokémon cresce até a escala normal
constexpr float MIN_SCALE = 0.02f;         // Escala zero deixaria a matriz de transformação singular

// Interpolação Hermite cúbica (Smoothstep) para suavizar a escala na troca
float smooth(float x) {
    x = std::clamp(x, 0.0f, 1.0f);
    return x * x * (3.0f - 2.0f * x);
}

}  // namespace

Battle::Battle(Team& playerTeam, Team& opponentTeam)
    : playerTeam(playerTeam), opponentTeam(opponentTeam) {
}

// -----------------------------------------------------------------------------
// Ações do jogador
// -----------------------------------------------------------------------------
void Battle::chooseMove(int index) {

    if (state != BattleState::ChoosingMove || !playerTurn || switchMenu) {
        return;
    }

    if (index < 0 ||
        index >= static_cast<int>(playerTeam.active().moves.size())) {
        return;
    }

    startAttack(index);
}

bool Battle::requestSwitch(int slot) {

    const bool forced = (state == BattleState::ForcedSwitch);
    const bool voluntary = (state == BattleState::ChoosingMove && playerTurn);

    if (!forced && !voluntary) return false;

    // Slot inexistente, desmaiado ou que já está em campo
    if (!playerTeam.canSwitchTo(slot)) return false;

    beginSwitch(true, slot,
                forced ? SwitchReason::AfterFaint : SwitchReason::Voluntary);
    return true;
}

void Battle::toggleSwitchMenu() {

    if (state != BattleState::ChoosingMove || !playerTurn) return;

    if (switchMenu) {
        switchMenu = false;
    } else if (playerTeam.hasBench()) {
        switchMenu = true;
    }
}

// -----------------------------------------------------------------------------
// Atualização por quadro (chamada por Application::onIdle)
// -----------------------------------------------------------------------------
void Battle::update(float dt) {
    // Atualiza a animação de desmaio
    if (state == BattleState::Fainting) {
        updateFainting();
        return;
    }

    // Atualiza a troca de Pokémon
    if (state == BattleState::Switching) {
        updateSwitching(dt);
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
    // investida move o atacante; os demais (projétil, raio, onda) apenas
    // aguardam o instante do impacto, e o desenho acompanha o tempo (t).
    if (currentMove && currentMove->kind == MoveKind::Melee) {
        updateTackle(t);
    }
    else if (t >= (currentMove ? currentMove->impactAt : 0.75f)) {
        applyImpact();
    }

    // Aguarda o término do ataque e da reação ao dano
    if (t >= 1.0f &&
        !atk.isPlayingOnce() &&
        !def.isPlayingOnce()) {

        atk.transform.position = startPosition;

        atk.state = PokemonState::Idle;

        selectedMove = -1;
        currentMove = nullptr;
        message.clear();

        // Verifica se o alvo perdeu toda a vida
        if (def.hp <= 0) {

            state = BattleState::Fainting;

            def.playAnimation("Down", false);

            std::cout << def.name
                      << " desmaiou!\n";

            return;
        }

        def.state = PokemonState::Idle;

        // Se o jogador atacou, passa o turno para o oponente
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

// Interpolação linear por trechos (recuo -> avanço -> retorno) para golpes corpo a corpo
void Battle::updateTackle(float t) {

    Pokemon& atk = attacker();

    // Momento do impacto (fração do golpe) vem da definição do golpe
    const float impactAt = currentMove ? currentMove->impactAt : 0.55f;
    const float retreatEnd = impactAt * 0.36f;

    // Fase 1: Recuar para tomar impulso
    if (t < retreatEnd) {

        atk.transform.position = lerp(
            startPosition,
            retreatPosition,
            t / retreatEnd
        );

    }

    // Fase 2: Avançar até o oponente
    else if (t < impactAt) {

        atk.transform.position = lerp(
            retreatPosition,
            attackPosition,
            (t - retreatEnd) / (impactAt - retreatEnd)
        );

    }

    // Fase 3: Retornar à posição original na arena
    else {

        atk.transform.position = lerp(
            attackPosition,
            startPosition,
            (t - impactAt) / (1.0f - impactAt)
        );

    }

    // Dispara o dano e a animação de impacto no momento exato
    if (t >= impactAt) {
        applyImpact();
    }
}

// -----------------------------------------------------------------------------
// Desenho dos efeitos visuais em dois passes (prática 03)
// -----------------------------------------------------------------------------
MoveFxContext Battle::makeFxContext() const {

    const Pokemon& def = playerTurn ? opponentTeam.active() : playerTeam.active();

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

// Passe 1: partes opacas dos golpes (núcleo do projétil, pedras do terremoto - prática 03)
void Battle::drawOpaque() const {

    if (state != BattleState::ExecutingAttack || !currentMove) return;

    MoveVisuals::drawOpaque(makeFxContext());
}

// Passe 2: partes translúcidas (auras, rastros, raios, anéis e clarão de troca - prática 03)
void Battle::drawTranslucent() const {

    if (state == BattleState::ExecutingAttack && currentMove) {
        MoveVisuals::drawTranslucent(makeFxContext());
        return;
    }

    // Clarão da troca: encolhe ao sair (vermelho) e expande ao entrar (azul)
    if (state == BattleState::Switching) {

        const Team& team = switchIsPlayer ? playerTeam : opponentTeam;

        Vec3 center = team.active().transform.position;
        center.y += 1.0f;

        if (!switchSwapped) {
            float p = switchTime / SWITCH_OUT_TIME;
            MoveVisuals::drawSwitchFlash(center, 1.0f - p, {1.0f, 0.35f, 0.30f});
        } else {
            float p = (switchTime - SWITCH_OUT_TIME) / SWITCH_IN_TIME;
            MoveVisuals::drawSwitchFlash(center, p, {0.40f, 0.70f, 1.00f});
        }
    }
}

Pokemon& Battle::attacker() {
    return playerTurn ? playerTeam.active() : opponentTeam.active();
}

Pokemon& Battle::target() {
    return playerTurn ? opponentTeam.active() : playerTeam.active();
}

// -----------------------------------------------------------------------------
// Ataques e montagem da trajetória em curva de Bézier (prática 06)
// -----------------------------------------------------------------------------
void Battle::startAttack(int index) {

    Pokemon& atk = attacker();
    Pokemon& def = target();

    selectedMove = index;
    started = true;
    switchMenu = false;

    // Definição do golpe (animação, tempos e aparência vêm de MoveData.cpp)
    currentMove = atk.moves[index].def;

    // Seleciona a animação do atacante no modelo .glb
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

    // Posições da investida (Melee)
    startPosition = atk.transform.position;

    Vec3 direction = def.transform.position - startPosition;

    retreatPosition = startPosition - direction * 0.1f;
    attackPosition = startPosition + direction * 0.65f;

    // Define os 4 pontos de controle da curva de Bézier cúbica do projétil (prática 06)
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

    message = atk.name + " usou " + atk.moves[index].name + "!";

    std::cout << "\n" << atk.name << " usou "
              << atk.moves[index].name << "!\n";
}

void Battle::applyImpact() {

    // Impede aplicar dano várias vezes no mesmo golpe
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

    Pokemon& opponent = opponentTeam.active();

    if (opponent.moves.empty()) {
        playerTurn = true;
        state = BattleState::ChoosingMove;
        return;
    }

    // Gerador de números aleatórios (Mersenne Twister) para escolha do golpe da IA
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

// -----------------------------------------------------------------------------
// Desmaio
// -----------------------------------------------------------------------------
void Battle::updateFainting() {

    Pokemon& def = target();

    // Aguarda a animação de desmaio terminar
    if (def.isPlayingOnce()) {
        return;
    }

    def.state = PokemonState::Fainted;

    const bool defenderIsPlayer = !playerTurn;
    Team& defTeam = defenderIsPlayer ? playerTeam : opponentTeam;

    // Acabaram os Pokémon de um lado: fim da batalha
    if (!defTeam.hasAlive()) {

        state = BattleState::Finished;

        if (playerTurn) {
            std::cout << "\nVITORIA!\n";
        }
        else {
            std::cout << "\nDERROTA!\n";
        }

        std::cout << "Pressione R para reiniciar.\n";
        return;
    }

    if (defenderIsPlayer) {

        // O jogador escolhe quem entra no lugar (teclas 1 a 6)
        state = BattleState::ForcedSwitch;
        playerTurn = true;
        message.clear();

        std::cout << "\nEscolha o proximo Pokemon (teclas 1 a 6).\n";
    }
    else {

        // O oponente envia o próximo Pokémon vivo da lista
        beginSwitch(false, opponentTeam.nextAlive(), SwitchReason::AfterFaint);
    }
}

// -----------------------------------------------------------------------------
// Troca de Pokémon (animação de escala - prática 02)
// -----------------------------------------------------------------------------
void Battle::beginSwitch(bool isPlayer, int slot, SwitchReason reason) {

    Team& team = isPlayer ? playerTeam : opponentTeam;

    state = BattleState::Switching;
    started = true;
    switchMenu = false;

    switchIsPlayer = isPlayer;
    switchTarget = slot;
    switchReason = reason;
    switchSwapped = false;

    if (reason == SwitchReason::Voluntary) {
        // O Pokémon em campo é chamado de volta antes de o novo entrar
        switchTime = 0.0f;
        message = team.active().name + ", volte!";
        std::cout << "\n" << team.active().name << ", volte!\n";
    }
    else {
        // O Pokémon anterior desmaiou: não há saída, o novo entra direto
        switchTime = SWITCH_OUT_TIME;
    }
}

void Battle::updateSwitching(float dt) {

    Team& team = switchIsPlayer ? playerTeam : opponentTeam;

    switchTime += dt;

    // Fase 1: o Pokémon em campo encolhe via transformação de escala (prática 02)
    if (!switchSwapped) {

        if (switchReason == SwitchReason::Voluntary) {
            float k = smooth(switchTime / SWITCH_OUT_TIME);
            float s = std::max(MIN_SCALE, 1.0f - k);
            team.active().transform.scale = {s, s, s};
        }

        if (switchTime < SWITCH_OUT_TIME) return;

        // Hora da troca: o antigo vai para a reserva (com escala normal) e o novo entra
        team.active().transform.scale = {1.0f, 1.0f, 1.0f};
        team.setActive(switchTarget);

        Pokemon& incoming = team.active();
        incoming.state = PokemonState::Idle;
        incoming.playIdle();
        incoming.transform.scale = {MIN_SCALE, MIN_SCALE, MIN_SCALE};

        switchSwapped = true;

        message = switchIsPlayer
            ? "Vai, " + incoming.name + "!"
            : "O oponente enviou " + incoming.name + "!";
        std::cout << "\n" << message << "\n";
    }

    // Fase 2: o novo Pokémon cresce até o tamanho normal
    Pokemon& incoming = team.active();
    float k = smooth((switchTime - SWITCH_OUT_TIME) / SWITCH_IN_TIME);
    float s = std::max(MIN_SCALE, k);
    incoming.transform.scale = {s, s, s};

    if (switchTime >= SWITCH_OUT_TIME + SWITCH_IN_TIME) {
        incoming.transform.scale = {1.0f, 1.0f, 1.0f};
        finishSwitch();
    }
}

void Battle::finishSwitch() {

    message.clear();

    // Trocar por escolha gasta o turno: agora o oponente ataca o Pokémon que entrou
    if (switchReason == SwitchReason::Voluntary && switchIsPlayer) {
        enemyAttack();
        return;
    }

    // Depois de um desmaio, o novo turno começa com o jogador escolhendo
    playerTurn = true;
    state = BattleState::ChoosingMove;

    std::cout << "\n--- Turno do jogador ---\n";
    std::cout << "Escolha um golpe.\n";
}

// -----------------------------------------------------------------------------
// Nova batalha
// -----------------------------------------------------------------------------
void Battle::reset() {

    // Recupera a vida e os estados de todos os Pokémon dos dois times
    playerTeam.resetAll();
    opponentTeam.resetAll();

    // Reinicia as variáveis da batalha
    state = BattleState::ChoosingMove;

    playerTurn = true;
    started = false;

    selectedMove = -1;

    attackTime = 0.0f;
    attackDuration = 0.0f;

    impactTriggered = false;
    currentMove = nullptr;

    switchMenu = false;
    switchSwapped = false;
    switchTarget = -1;
    switchTime = 0.0f;
    message.clear();

    std::cout << "\n--- Nova batalha ---\n";

    std::cout << playerTeam.active().name << " HP: "
              << playerTeam.active().hp << "/" << playerTeam.active().hpMax << "\n";

    std::cout << opponentTeam.active().name << " HP: "
              << opponentTeam.active().hp << "/" << opponentTeam.active().hpMax << "\n";

    std::cout << "Escolha um golpe.\n";
}

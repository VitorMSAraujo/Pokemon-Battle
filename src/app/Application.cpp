#include "app/Application.hpp"

#include <GL/glut.h>

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <iostream>

#include "game/Species.hpp"

namespace {

constexpr float DISTANCIA_AO_CENTRO = 2.5f;   // Distância de cada Pokémon em X em relação ao centro da arena
constexpr float DT_MAXIMO = 0.1f;             // Limite máximo do deltaTime para evitar saltos na animação
std::string toLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return std::tolower(c); });
    return s;
}

bool endsWith(const std::string& s, const std::string& suffix) {
    return s.size() >= suffix.size() && s.compare(s.size() - suffix.size(), suffix.size(), suffix) == 0;
}

// Monta a lista de .glb de um time (até 6), com 'escolha' abrindo a batalha.
std::vector<std::string> montarTime(const std::string& escolha, int time) {
    std::vector<std::string> caminhos;
    std::string chaveDaFrente;

    if (!escolha.empty()) {
        std::string minusculo = toLower(escolha);
        if (endsWith(minusculo, ".glb")) {
            caminhos.push_back(escolha);
            chaveDaFrente = keyFromPath(escolha);
        } else if (const Species* especie = findSpecies(minusculo)) {
            caminhos.push_back(modelPath(*especie));
            chaveDaFrente = especie->key;
        } else {
            std::cerr << "Pokémon desconhecido: " << escolha << "\nDisponíveis:";
            for (const Species& s : allSpecies()) std::cerr << " " << s.key;
            std::cerr << "\n";
            return {};
        }
    }

    // Completa com os outros Pokémon do time, na ordem da tabela
    for (const Species* s : teamSpecies(time)) {
        if (static_cast<int>(caminhos.size()) >= Team::SIZE) break;
        if (chaveDaFrente == s->key) continue;
        caminhos.push_back(modelPath(*s));
    }

    if (caminhos.empty()) {
        std::cerr << "Nenhum Pokémon cadastrado para o time " << time << " (veja game/Species.cpp).\n";
    }
    return caminhos;
}

std::string tiposDe(const Pokemon& p) {
    std::string out = typeName(p.type1);
    if (p.type2 != Type::None) out += std::string(" / ") + typeName(p.type2);
    return out;
}

// Copia o estado de um time para os 6 slots da HUD
void preencherSlots(std::array<HudTeamSlot, HudState::TEAM_SIZE>& slots, const Team& team) {
    for (int i = 0; i < HudState::TEAM_SIZE; ++i) {
        HudTeamSlot& slot = slots[i];
        slot = HudTeamSlot{};
        if (i >= team.size()) continue;   // slot vazio

        const Pokemon& p = team.at(i);
        slot.present = true;
        slot.name = p.name;
        slot.hp = p.hp;
        slot.hpMax = p.hpMax;
        slot.fainted = (p.hp <= 0 || p.state == PokemonState::Fainted);
        slot.active = (i == team.activeIndex());
    }
}

}  // namespace

Application& Application::instance() {
    static Application app;
    return app;
}

// -----------------------------------------------------------------------------
// Inicialização
// -----------------------------------------------------------------------------
bool Application::init(int argc, char** argv, const AppOptions& options) {
    // 1. Confere as tabelas de Pokémon e golpes e decide quais .glb formam cada time
    validateGameData();

    std::vector<std::string> caminhos[2];
    for (int s = 0; s < 2; ++s) {
        caminhos[s] = montarTime(options.choice[s], s + 1);
        if (caminhos[s].empty()) return false;
    }

    // 2. Inicializar GLUT e contexto OpenGL antes de criar qualquer recurso da GPU
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH | GLUT_STENCIL);
    glutInitWindowSize(1000, 700);
    glutInitWindowPosition(100, 100);
    glutCreateWindow("Pokémon Champions 3D");
    glutIgnoreKeyRepeat(1);   // segurar uma tecla não repete a ação

    initGL();
    arena.init();
    lighting.init();

    // 3. Carregar os dois times (texturas só podem ser criadas depois da janela)
    std::cout << "\nCarregando os times...\n";
    if (!playerTeam.load(caminhos[0]) || !opponentTeam.load(caminhos[1])) return false;
    placePokemon();
    startBattleIntro();
    updateTitle();
    printHelp();

    // 4. Callbacks do GLUT
    glutDisplayFunc(displayCb);
    glutReshapeFunc(reshapeCb);
    glutKeyboardFunc(keyboardCb);
    glutMouseFunc(mouseCb);
    glutMotionFunc(motionCb);
    glutIdleFunc(idleCb);
    return true;
}

void Application::run() {
    lastMs = glutGet(GLUT_ELAPSED_TIME);   // evita um "salto" no primeiro quadro
    glutMainLoop();
}

// Estados globais do OpenGL que não dependem de nenhum módulo específico
void Application::initGL() {
    glClearColor(0.07f, 0.09f, 0.14f, 1.0f);
    glEnable(GL_DEPTH_TEST);   // visibilidade com z-buffer (prática 03)
    glEnable(GL_CULL_FACE);
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE); // Modulação da textura com iluminação (prática 05)
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
}

// Aplica transformações geométricas (Translação e Rotação em Y) para posicionar os modelos (prática 02)
void Application::placePokemon() {
    playerTeam.place({-DISTANCIA_AO_CENTRO, 0.0f, 0.0f}, {0.0f, 90.0f, 0.0f});
    opponentTeam.place({DISTANCIA_AO_CENTRO, 0.0f, 0.0f}, {0.0f, -90.0f, 0.0f});
}

// A batalha abre com a câmera voando pela arena em curvas de Bézier (prática 06)
void Application::startBattleIntro() {
    camera.resetPose();
    camera.startIntro(playerTeam.active().transform.position,
                      opponentTeam.active().transform.position);
}

void Application::updateTitle() {
    std::string titulo = "Pokémon Champions 3D - " + playerTeam.active().name +
                         "  x  " + opponentTeam.active().name;
    if (titulo == lastTitle) return;   // só mexe na janela se o texto mudou
    lastTitle = titulo;
    glutSetWindowTitle(titulo.c_str());
}

// Libera os recursos da GPU com o contexto ainda válido, antes de sair.
void Application::shutdown() {
    resultScreen.reset();
    playerTeam.unload();
    opponentTeam.unload();
}

void Application::printHelp() const {
    std::cout << "\nControles:\n"
                 "  1 a 4 ... golpes      T ... menu de troca (depois 1 a " << Team::SIZE << ")\n"
                 "  ENTER ... pula o voo de câmera da abertura\n"
                 "  R ... reinicia a batalha      ESPAÇO ... pausa / retoma      ESC ... sai\n"
                 "  mouse (arrastar / roda) ... câmera\n\n";

    for (const Team* team : {&playerTeam, &opponentTeam}) {
        std::cout << (team == &playerTeam ? "Seu time:\n" : "Time do oponente:\n");
        for (int i = 0; i < team->size(); ++i) {
            std::cout << "  [" << (i + 1) << "] " << team->at(i).name
                      << " (" << tiposDe(team->at(i)) << ")\n";
        }
    }

    const Pokemon& lead = playerTeam.active();
    std::cout << "\nGolpes de " << lead.name << ":\n";
    for (size_t i = 0; i < lead.moves.size(); ++i) {
        std::cout << "  [" << (i + 1) << "] " << lead.moves[i].name
                  << " - " << lead.moves[i].type << ", dano " << lead.moves[i].baseDamage << "\n";
    }
    std::cout << "\n";
}

// Reúne o que a HUD precisa: até 6 slots de cada time, o menu aberto e a mensagem do momento
HudState Application::makeHudState() const {
    HudState st;
    preencherSlots(st.playerTeam, playerTeam);
    preencherSlots(st.opponentTeam, opponentTeam);

    if (battle.needsForcedSwitch()) {
        st.menuMode = HudMenuMode::ForcedSwitch;
    } else if (battle.isSwitchMenuOpen()) {
        st.menuMode = HudMenuMode::Switch;
    } else {
        st.menuMode = HudMenuMode::Moves;
    }

    // "Charizard usou Lança-chamas!", "Vai, Gengar!"... 
    if (!paused && battle.isBusy()) {
        st.customMessage = battle.statusMessage();
    }
    return st;
}

// -----------------------------------------------------------------------------
// Callbacks estáticos (GLUT) -> métodos da instância
// -----------------------------------------------------------------------------
void Application::displayCb() { instance().onDisplay(); }
void Application::idleCb() { instance().onIdle(); }
void Application::reshapeCb(int w, int h) { instance().onReshape(w, h); }
void Application::mouseCb(int button, int state, int x, int y) { instance().onMouse(button, state, x, y); }
void Application::motionCb(int x, int y) { instance().onMotion(x, y); }
void Application::keyboardCb(unsigned char key, int, int) { instance().onKeyboard(key); }

// -----------------------------------------------------------------------------
// Tratamento dos eventos
// -----------------------------------------------------------------------------
void Application::onDisplay() {
    // Tela de vitoria ou derrota
    if (battle.getState() == BattleState::Finished) {

        resultScreen.draw(lighting);

        glutSwapBuffers();

        return;
    }
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT); // Limpa os buffers de Cor e de Profundidade (Z-Buffer) a cada quadro (prática 03)

    // 1. Aplica a matriz da câmara (gluPerspective + gluLookAt) (prática 02 e 06)
    camera.apply();
    arena.drawSky();
    // 2. Aplica as fontes de iluminação da arena (prática 04)
    lighting.apply();

    Pokemon& player = playerTeam.active();
    Pokemon& opponent = opponentTeam.active();

    // Aplica o Spotlight (luz tipo lanterna) sobre o Pokémon do turno ativo (prática 04)
		const auto state = battle.getState();
		const bool playerTurn = battle.isPlayerTurn();

		const bool spotlightActive = !paused && (
				(playerTurn && state == BattleState::ChoosingMove) ||
				state == BattleState::ExecutingAttack
		);

		const auto& position = (playerTurn ? player : opponent).transform.position;
		lighting.applyTurnSpotlight(position.x, position.y, position.z, spotlightActive);

    // 3. Desenha o cenário (Arena)
    arena.draw();

    // 4. Renderização em Dois Passes para Transparência Correta:
    //    Passo 1: Objeto Opacos (gravam normalmente no Z-buffer)
    //    Projeta no piso a partir do holofote em (0, h, 0).
    constexpr GLfloat h = Lighting::spotlightHeight;
    const GLfloat shadowMatrix[] = {
        h, 0, 0,  0,
        0, 0, 0, -1,
        0, 0, h,  0,
        0, 0, 0,  h
    };
    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT |
                 GL_STENCIL_BUFFER_BIT | GL_POLYGON_BIT | GL_CURRENT_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(-2.0f, -2.0f);  // Desenha sobre o piso e o emblema.
    glEnable(GL_STENCIL_TEST);
    glStencilFunc(GL_EQUAL, 1, 1);
    glStencilOp(GL_KEEP, GL_KEEP, GL_ZERO);  // Escurece cada pixel só uma vez.
    glColor4f(0.0f, 0.0f, 0.0f, 0.35f);
    glPushMatrix();
    glMultMatrixf(shadowMatrix);
		if (spotlightActive) {
				const Pokemon& highlighted = playerTurn ? player : opponent;
				highlighted.drawShadow();
		}
    glPopMatrix();
    glPopAttrib();

    //    Pokémon em campo e efeitos em dois passes (prática 03): primeiro TODOS os
    //    opacos, depois os translúcidos (fogo, brilhos dos golpes e das trocas), para o
    //    blend não ser coberto por um opaco desenhado depois.
    player.drawOpaque();
    opponent.drawOpaque();
    battle.drawOpaque();
		if (spotlightActive) {
				arena.drawTurnSpotlightBeam(position.x, position.y, position.z);
		}
    arena.drawLightGrid();

    //    Passo 2: Objetos Translúcidos/Partículas (desativam a escrita no Z-buffer com glDepthMask(GL_FALSE))
    player.drawTranslucent();
    opponent.drawTranslucent();
    battle.drawTranslucent();

    // 5. Desenha a Interface 2D (HUD) em projeção Ortográfica (glOrtho) (prática 02)
    if (!camera.isCinematic()) {
        hud.draw(player, opponent, battle, paused, makeHudState());
    }

    glutSwapBuffers();
}

// -----------------------------------------------------------------------------
// Loop do Jogo / Atualização (onIdle)
// -----------------------------------------------------------------------------
void Application::onIdle() {
    // Cálculo do tempo decorrido (deltaTime em segundos)
    int currentMs = glutGet(GLUT_ELAPSED_TIME);
    dt = std::min((currentMs - lastMs) / 1000.0f, DT_MAXIMO);
    lastMs = currentMs;

    // Atualização da animação da câmara em Bézier (prática 06)
    if (!paused) {
        camera.update(dt);
    }

    // Atualiza a batalha enquanto estiver acontecendo (só o Pokémon em campo anima)
    if (!paused &&
        battle.getState() != BattleState::Finished) {

        playerTeam.active().update(dt);
        opponentTeam.active().update(dt);

        battle.update(dt);
    }

    // Atualiza a tela final
    if (battle.getState() == BattleState::Finished) {

        resultScreen.show(battle.didPlayerWin());

        if (!paused) {
            resultScreen.update(dt);
        }
    }

    updateTitle();
    glutPostRedisplay();    // Solicita o redesenho da tela ao GLUT
}

void Application::onReshape(int w, int h) {
    camera.reshape(w, h);
}

void Application::onMouse(int button, int state, int x, int y) {
    input.mouseButton(button, state, x, y);

    switch (Input::wheelEvent(button, state)) {
        case Input::Wheel::Up:   camera.zoom(0.92f); break;
        case Input::Wheel::Down: camera.zoom(1.08f); break;
        case Input::Wheel::None: break;
    }
}

void Application::onMotion(int x, int y) {
    int dx = 0, dy = 0;
    if (input.drag(x, y, dx, dy)) camera.orbit(dx, dy);
}

// Teclas do jogo: 1 a 4 (golpes), T (menu de troca), 1 a 3 (troca), ENTER, R, ESPAÇO e ESC.
void Application::onKeyboard(unsigned char key) {
    const bool intro = camera.isCinematic();   // durante o voo de câmera só valem ENTER, R, ESPAÇO e ESC

    switch (key) {
        case ' ': paused = !paused; break;

        case 13:   // ENTER
            camera.skipIntro();
            break;

        case 'r': case 'R':

            resultScreen.reset();

            battle.reset();

            placePokemon();

            startBattleIntro();

            paused = false;

            break;

        case 't': case 'T':
            if (!paused && !intro) battle.toggleSwitchMenu();
            break;

        case '1': case '2': case '3': case '4': case '5': case '6': {
            if (paused || intro) break;
            int n = key - '1';

            // No menu de troca (ou depois de um desmaio) os números escolhem o Pokémon
            // (números além do tamanho do time são recusados pela Battle);
            // fora dele, 1 a 4 escolhem o golpe.
            if (battle.needsForcedSwitch() || battle.isSwitchMenuOpen()) {
                battle.requestSwitch(n);
            } else if (n < 4) {
                battle.chooseMove(n);
            }
            break;
        }

        case 27:
            shutdown();
            std::exit(0);
    }
}

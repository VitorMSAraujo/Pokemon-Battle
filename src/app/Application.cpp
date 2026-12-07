#include "app/Application.hpp"

#include <GL/glut.h>

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <iostream>

#include "game/Species.hpp"

namespace {

constexpr float DISTANCIA_AO_CENTRO = 2.5f;   // cada Pokémon fica a este valor (em x) do centro
constexpr float DT_MAXIMO = 0.1f;             // evita saltos se a janela travar

std::string toLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return std::tolower(c); });
    return s;
}

bool endsWith(const std::string& s, const std::string& suffix) {
    return s.size() >= suffix.size() && s.compare(s.size() - suffix.size(), suffix.size(), suffix) == 0;
}

// Transforma a escolha do usuário em caminho de .glb.
//   ""               -> primeiro Pokémon do time (Species.cpp)
//   "gengar"         -> assets/models/team_2/gengar.glb
//   "x/y/outro.glb"  -> o próprio caminho
std::string resolverPokemon(const std::string& escolha, int time) {
    if (escolha.empty()) {
        auto lista = teamSpecies(time);
        if (lista.empty()) {
            std::cerr << "Nenhum Pokémon cadastrado para o time " << time << " (veja game/Species.cpp).\n";
            return "";
        }
        return modelPath(*lista.front());
    }

    std::string minusculo = toLower(escolha);
    if (endsWith(minusculo, ".glb")) return escolha;

    if (const Species* especie = findSpecies(minusculo)) return modelPath(*especie);

    std::cerr << "Pokémon desconhecido: " << escolha << "\nDisponíveis:";
    for (const Species& s : allSpecies()) std::cerr << " " << s.key;
    std::cerr << "\n";
    return "";
}

std::string tiposDe(const Pokemon& p) {
    std::string out = typeName(p.type1);
    if (p.type2 != Type::None) out += std::string(" / ") + typeName(p.type2);
    return out;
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
    // 1. Confere as tabelas de Pokémon e golpes e decide quais .glb usar
    validateGameData();

    std::string inicial[2];
    for (int s = 0; s < 2; ++s) {
        inicial[s] = resolverPokemon(options.choice[s], s + 1);
        if (inicial[s].empty()) return false;
    }

    // 2. Inicializar GLUT e contexto OpenGL antes de criar qualquer recurso da GPU
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);   // DEPTH = z-buffer (prática 03)
    glutInitWindowSize(1000, 700);
    glutInitWindowPosition(100, 100);
    glutCreateWindow("Pokémon Champions 3D");
    glutIgnoreKeyRepeat(1);   // segurar uma tecla não repete a ação

    initGL();
    arena.init();
    lighting.init();

    // 3. Carregar os dois Pokémon (texturas só podem ser criadas depois da janela)
    if (!player.load(inicial[0]) || !opponent.load(inicial[1])) return false;
    placePokemon();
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
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
}

// Os dois ficam frente a frente no eixo x, cada um virado para o outro.
// Os modelos glTF olham para +z; girar 90 graus em y os vira para +x, e -90 para -x.
void Application::placePokemon() {
    player.transform.position = {-DISTANCIA_AO_CENTRO, 0.0f, 0.0f};
    player.transform.rotation = {0.0f, 90.0f, 0.0f};

    opponent.transform.position = {DISTANCIA_AO_CENTRO, 0.0f, 0.0f};
    opponent.transform.rotation = {0.0f, -90.0f, 0.0f};
}

void Application::updateTitle() {
    std::string titulo = "Pokémon Champions 3D - " + player.name + "  x  " + opponent.name;
    glutSetWindowTitle(titulo.c_str());
}

// Libera os recursos da GPU com o contexto ainda válido, antes de sair.
void Application::shutdown() {
    resultScreen.reset();
    player.unload();
    opponent.unload();
}

void Application::printHelp() const {
    std::cout << "\nControles:\n"
                 "  1 a 4 ... golpes      R ... reinicia a batalha\n"
                 "  ESPAÇO ... pausa / retoma      ESC ... sai\n"
                 "  mouse (arrastar / roda) ... câmera\n\n";

    for (const Pokemon* p : {&player, &opponent}) {
        std::cout << p->name << " (" << tiposDe(*p) << ")\n";
        for (size_t i = 0; i < p->moves.size(); ++i) {
            std::cout << "  [" << (i + 1) << "] " << p->moves[i].name
                      << " - " << p->moves[i].type << ", dano " << p->moves[i].baseDamage << "\n";
        }
    }
    std::cout << "\n";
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
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    camera.apply();     // 1. câmera
    arena.drawSky();
    lighting.apply();   // 2. luzes (depois da câmera)

    // Holofote no turno do pokemon
    const bool choosingAttack =
        !paused &&
        battle.isPlayerTurn() &&
        battle.getState() == BattleState::ChoosingMove;

    const auto& position = player.transform.position;
    lighting.applyTurnSpotlight(position.x, position.y, position.z,
                                choosingAttack);

    arena.draw();       // 3. cenário

    // 4. Pokémon e efeitos em dois passes (prática 03): primeiro TODOS os opacos,
    //    depois os translúcidos (fogo, brilhos dos golpes), para o blend não ser
    //    coberto por um opaco desenhado depois.
    player.drawOpaque();
    opponent.drawOpaque();
    battle.drawOpaque();
    if (choosingAttack) {
        arena.drawTurnSpotlightBeam(position.x, position.y, position.z);
    }
    arena.drawLightGrid();
    player.drawTranslucent();
    opponent.drawTranslucent();
    battle.drawTranslucent();

    hud.draw(player, opponent, battle, paused);

    glutSwapBuffers();
}

void Application::onIdle() {
    // deltaTime em segundos
    int currentMs = glutGet(GLUT_ELAPSED_TIME);
    dt = std::min((currentMs - lastMs) / 1000.0f, DT_MAXIMO);
    lastMs = currentMs;

    // Animações e batalha
    // Atualiza a batalha enquanto estiver acontecendo
    if (!paused &&
        battle.getState() != BattleState::Finished) {

        player.update(dt);
        opponent.update(dt);

        battle.update(dt);
    }

    // Atualiza a tela final
    if (battle.getState() == BattleState::Finished) {

        bool playerWon = opponent.hp <= 0;

        resultScreen.show(playerWon);

        if (!paused) {
            resultScreen.update(dt);
        }
    }
    glutPostRedisplay();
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

// Teclas do jogo: 1 a 4 (golpes), R (reiniciar), ESPAÇO (pausa) e ESC (sair).
void Application::onKeyboard(unsigned char key) {
    switch (key) {
        case ' ': paused = !paused; break;

        case 'r': case 'R':

            resultScreen.reset();

            battle.reset();

            placePokemon();

            paused = false;

            updateTitle();

            break;

        case '1': case '2': case '3': case '4':
            if (!paused) battle.chooseMove(key - '1');
            break;

        case 27:
            shutdown();
            std::exit(0);
    }
}

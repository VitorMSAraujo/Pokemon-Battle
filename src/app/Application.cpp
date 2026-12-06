#include "app/Application.hpp"

#include <GL/glut.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <iostream>

namespace fs = std::filesystem;

namespace {

constexpr const char* PASTA_MODELOS = "assets/models";
constexpr const char* PASTAS_TIME[2] = {"assets/models/team_1", "assets/models/team_2"};

constexpr float DISTANCIA_AO_CENTRO = 2.5f;   // cada Pokémon fica a este valor (em x) do centro
constexpr float VELOCIDADE_ORBITA = 90.0f;    // graus por segundo (setas)
constexpr float FATOR_ZOOM_POR_SEGUNDO = 0.4f;   // a distância vai a 40% em 1 s de tecla pressionada
constexpr float DT_MAXIMO = 0.1f;             // evita saltos se a janela travar

// Lista (em ordem alfabética) os .glb de uma pasta e de suas subpastas.
std::vector<std::string> listarModelos(const std::string& pasta) {
    std::vector<std::string> out;
    std::error_code ec;
    if (!fs::is_directory(pasta, ec)) return out;

    for (const auto& entry : fs::recursive_directory_iterator(pasta, ec)) {
        if (!entry.is_regular_file(ec)) continue;
        std::string ext = entry.path().extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return std::tolower(c); });
        if (ext == ".glb") out.push_back(entry.path().generic_string());
    }
    std::sort(out.begin(), out.end());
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
    // 1. Descobrir os modelos disponíveis: um time por pasta (se a pasta do time
    //    não existir, usa todos os .glb de assets/models)
    std::vector<std::string> todos = listarModelos(PASTA_MODELOS);
    std::string inicial[2];
    for (int s = 0; s < 2; ++s) {
        roster[s] = listarModelos(PASTAS_TIME[s]);
        if (roster[s].empty()) roster[s] = todos;

        if (!options.modelPaths[s].empty()) {
            inicial[s] = options.modelPaths[s];
            auto it = std::find(roster[s].begin(), roster[s].end(), inicial[s]);
            if (it != roster[s].end()) rosterIdx[s] = static_cast<int>(it - roster[s].begin());
        } else if (!roster[s].empty()) {
            inicial[s] = roster[s][0];
        }

        if (inicial[s].empty()) {
            std::cerr << "Nenhum modelo .glb encontrado. Coloque arquivos em assets/models/team_1 e team_2,\n"
                         "execute a partir da pasta raiz do projeto ou informe os caminhos:\n"
                         "  ./pokemon_2 assets/models/team_1/charizard.glb assets/models/team_2/lucario.glb\n";
            return false;
        }
    }

    // 2. Inicializar GLUT e contexto OpenGL antes de criar qualquer recurso da GPU
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);   // DEPTH = z-buffer (prática 03)
    glutInitWindowSize(1000, 700);
    glutInitWindowPosition(100, 100);
    glutCreateWindow("Pokémon Champions 3D");
    glutIgnoreKeyRepeat(1);   // teclas de ação disparam uma vez; o estado contínuo vem do Input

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
    glutKeyboardUpFunc(keyboardUpCb);
    glutSpecialFunc(specialCb);
    glutSpecialUpFunc(specialUpCb);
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

// Troca o modelo de um lado pelo próximo/anterior da lista (para validar cada .glb)
void Application::cycleModel(int side, int step) {
    const auto& lista = roster[side];
    if (lista.empty()) return;

    int n = static_cast<int>(lista.size());
    int novo = ((rosterIdx[side] + step) % n + n) % n;
    if (pokemon(side).load(lista[novo])) {
        rosterIdx[side] = novo;
    } else {
        std::cerr << "Não foi possível carregar " << lista[novo] << "; mantendo o modelo atual.\n";
    }
    updateTitle();
}

void Application::updateTitle() {
    std::string titulo = "Pokémon Champions 3D - " + player.name + " (" + player.animationName() + ")  x  " +
                         opponent.name + " (" + opponent.animationName() + ")";
    glutSetWindowTitle(titulo.c_str());
}

// Libera os recursos da GPU com o contexto ainda válido, antes de sair.
void Application::shutdown() {
    resultScreen.reset();
    player.unload();
    opponent.unload();
}

void Application::printHelp() {
    std::cout << "\nControles:\n"
                 "  mouse (arrastar) / setas ... gira a câmera      roda / + e - ... zoom\n"
                 "  N / n ... modelo anterior / próximo do jogador (esquerda)\n"
                 "  O / o ... modelo anterior / próximo do oponente (direita)\n"
                 "  A / a ... animação anterior / próxima do jogador\n"
                 "  S / s ... animação anterior / próxima do oponente\n"
                 "  1 ... Investida\n"
                 "  2 ... Pulso de Energia\n"
                 "  R ... reinicia a batalha\n"
                 "  ESPAÇO ... pausa / retoma\n"  
                 "  ESC ... sai\n\n";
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
void Application::keyboardUpCb(unsigned char key, int, int) { instance().input.keyUp(key); }
void Application::specialCb(int key, int, int) { instance().input.specialDown(key); }
void Application::specialUpCb(int key, int, int) { instance().input.specialUp(key); }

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
	
		// // holofote no turno do pokemon
		const bool choosingAttack =
				!paused &&
				battle.isPlayerTurn() &&
				battle.getState() == BattleState::ChoosingMove;

		const auto& position = player.transform.position;
		lighting.applyTurnSpotlight(position.x, position.y, position.z,
																choosingAttack);

    arena.draw();       // 3. cenário

    // 4. Pokémon em dois passes (prática 03): primeiro TODOS os opacos,
    //    depois os translúcidos (fogo), para o blend não ser coberto por um opaco desenhado depois.
    player.drawOpaque();
    opponent.drawOpaque();
    battle.draw();
		if (choosingAttack) {
				arena.drawTurnSpotlightBeam(position.x, position.y, position.z);
		}
		arena.drawLightGrid();
    player.drawTranslucent();
    opponent.drawTranslucent();

    hud.draw(player, opponent, battle, paused);

    glutSwapBuffers();
}

void Application::onIdle() {
    // deltaTime em segundos
    int currentMs = glutGet(GLUT_ELAPSED_TIME);
    dt = std::min((currentMs - lastMs) / 1000.0f, DT_MAXIMO);
    lastMs = currentMs;

    // Câmera pelo teclado: continua girando enquanto a tecla estiver pressionada
    float passo = VELOCIDADE_ORBITA * dt;
    if (input.isSpecialDown(GLUT_KEY_LEFT))  camera.rotate(+passo, 0.0f);
    if (input.isSpecialDown(GLUT_KEY_RIGHT)) camera.rotate(-passo, 0.0f);
    if (input.isSpecialDown(GLUT_KEY_UP))    camera.rotate(0.0f, +passo);
    if (input.isSpecialDown(GLUT_KEY_DOWN))  camera.rotate(0.0f, -passo);
    if (input.isKeyDown('+')) camera.zoom(std::pow(FATOR_ZOOM_POR_SEGUNDO, dt));
    if (input.isKeyDown('-')) camera.zoom(std::pow(1.0f / FATOR_ZOOM_POR_SEGUNDO, dt));

    // Animações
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

// Ações de um toque só (o estado contínuo das teclas é lido no onIdle).
// Minúscula = próximo, maiúscula (Shift) = anterior.
void Application::onKeyboard(unsigned char key) {
    input.keyDown(key);
    // Impede trocar modelos ou animacoes durante um ataque
    if (battle.hasStarted()) {
        switch (key) {
            case 'n': case 'N':
            case 'o': case 'O':
            case 'a': case 'A':
            case 's': case 'S':
                return;
        }
    }

    switch (key) {
        case ' ': paused = !paused; break;
        case 'r': case 'R':

            resultScreen.reset();

            battle.reset();

            placePokemon();

            paused = false;

            updateTitle();

            break;

        case 'n': cycleModel(0, +1); break;
        case 'N': cycleModel(0, -1); break;
        case 'o': cycleModel(1, +1); break;
        case 'O': cycleModel(1, -1); break;

        case 'a': player.selectAnimation(player.animationIndex() + 1); updateTitle(); break;
        case 'A': player.selectAnimation(player.animationIndex() - 1); updateTitle(); break;
        case 's': opponent.selectAnimation(opponent.animationIndex() + 1); updateTitle(); break;
        case 'S': opponent.selectAnimation(opponent.animationIndex() - 1); updateTitle(); break;
        case '1':
            if (!paused) battle.chooseMove(0);
            break;

        case '2':
            if (!paused) battle.chooseMove(1);
            break;

        case 27:
            shutdown();
            std::exit(0);
    }
}

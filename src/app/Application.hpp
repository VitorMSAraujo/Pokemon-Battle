/*
 * Application.hpp - Liga o GLUT ao resto do projeto.
 *
 * O GLUT é quem controla o loop principal (glutMainLoop) e chama funções
 * globais/estáticas. A Application registra esses callbacks e repassa cada
 * evento para os módulos: Camera, Lighting, Arena, Pokemon e Input.
 * Também calcula o deltaTime (tempo do último quadro, em segundos).
 *
 * Mouse:   botão esquerdo arrasta para girar | roda faz zoom
 * Teclado: setas giram a câmera | + e - dão zoom | ESPAÇO pausa | R reinicia
 *          N / n  modelo anterior / próximo do jogador (lado esquerdo)
 *          O / o  modelo anterior / próximo do oponente (lado direito)
 *          A / a  animação anterior / próxima do jogador
 *          S / s  animação anterior / próxima do oponente
 *          ESC    sai
 */
#pragma once

#include <string>
#include <vector>

#include "app/Input.hpp"
#include "game/Arena.hpp"
#include "game/Pokemon.hpp"
#include "gfx/Camera.hpp"
#include "gfx/Lighting.hpp"
#include "game/Battle.hpp"
#include "gfx/Hud.hpp"
#include "gfx/ResultScreen.hpp"

struct AppOptions {
    // Caminhos dos .glb do jogador e do oponente ("" = usa o primeiro de cada time)
    std::string modelPaths[2];
};

class Application {
public:
    static Application& instance();

    // Cria a janela, carrega os dois Pokémon e registra os callbacks.
    bool init(int argc, char** argv, const AppOptions& options);

    // Entra no loop do GLUT (não retorna).
    void run();

    // Duração do último quadro, em segundos.
    float deltaTime() const { return dt; }

private:
    Application() = default;

    // Funções que o GLUT chama; cada uma só repassa para o método da instância.
    static void displayCb();
    static void idleCb();
    static void reshapeCb(int w, int h);
    static void mouseCb(int button, int state, int x, int y);
    static void motionCb(int x, int y);
    static void keyboardCb(unsigned char key, int x, int y);
    static void keyboardUpCb(unsigned char key, int x, int y);
    static void specialCb(int key, int x, int y);
    static void specialUpCb(int key, int x, int y);

    void onDisplay();
    void onIdle();
    void onReshape(int w, int h);
    void onMouse(int button, int state, int x, int y);
    void onMotion(int x, int y);
    void onKeyboard(unsigned char key);

    void initGL();
    void placePokemon();
    void cycleModel(int side, int step);
    void updateTitle();
    void shutdown();
    static void printHelp();

    Pokemon& pokemon(int side) { return side == 0 ? player : opponent; }

    Pokemon player;     // lado esquerdo
    Pokemon opponent;   // lado direito
    Battle battle{player, opponent};
    Camera camera;
    Lighting lighting;
    Arena arena;
    Input input;

    Hud hud;
    ResultScreen resultScreen;

    std::vector<std::string> roster[2];   // .glb disponíveis para cada lado
    int rosterIdx[2]{0, 0};

    bool paused{false};
    int lastMs{0};
    float dt{0.0f};
};

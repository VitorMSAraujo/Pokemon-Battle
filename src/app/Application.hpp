/*
 * Application.hpp - Liga o GLUT ao resto do projeto.
 *
 * O GLUT é quem controla o loop principal (glutMainLoop) e chama funções
 * globais/estáticas. A Application registra esses callbacks e repassa cada
 * evento para os módulos: Camera, Lighting, Arena, Pokemon, Battle, Hud e Input.
 * Também calcula o deltaTime (tempo do último quadro, em segundos).
 *
 * Teclas do jogo:
 *   1 a 4 ... golpes do Pokémon do jogador (na ordem da HUD)
 *   R ....... reinicia a batalha
 *   ESPAÇO .. pausa / retoma
 *   ESC ..... sai
 * Mouse: botão esquerdo arrasta para girar a câmera | roda faz zoom
 */
#pragma once

#include <string>

#include "app/Input.hpp"
#include "game/Arena.hpp"
#include "game/Battle.hpp"
#include "game/Pokemon.hpp"
#include "gfx/Camera.hpp"
#include "gfx/Hud.hpp"
#include "gfx/Lighting.hpp"
#include "gfx/ResultScreen.hpp"

struct AppOptions {
    // Pokémon do jogador e do oponente: nome do Pokémon (ex.: "gengar") ou caminho
    // de um .glb. Vazio = o primeiro Pokémon de cada time em Species.cpp.
    std::string choice[2];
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

    void onDisplay();
    void onIdle();
    void onReshape(int w, int h);
    void onMouse(int button, int state, int x, int y);
    void onMotion(int x, int y);
    void onKeyboard(unsigned char key);

    void initGL();
    void placePokemon();
    void updateTitle();
    void shutdown();
    void printHelp() const;

    Pokemon player;     // lado esquerdo
    Pokemon opponent;   // lado direito
    Battle battle{player, opponent};
    Camera camera;
    Lighting lighting;
    Arena arena;
    Input input;

    Hud hud;
    ResultScreen resultScreen;

    bool paused{false};
    int lastMs{0};
    float dt{0.0f};
};

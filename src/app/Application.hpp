/*
 * Application.hpp - Liga o GLUT ao resto do projeto.
 *
 * O GLUT é quem controla o loop principal (glutMainLoop) e chama funções
 * globais/estáticas. A Application registra esses callbacks e repassa cada
 * evento para os módulos: Camera, Lighting, Arena, Team, Battle, Hud e Input.
 * Também calcula o deltaTime (tempo do último quadro, em segundos).
 *
 * Batalha: Team::SIZE Pokémon de cada lado (hoje 3), até um dos times ficar sem nenhum de pé.
 * A batalha abre com um voo de câmera em curvas de Bézier (Camera::startIntro).
 *
 * Teclas do jogo:
 *   1 a 4 ... golpes do Pokémon em campo (na ordem da HUD)
 *   T ....... abre/fecha o menu de troca de Pokémon (gasta o turno)
 *   1 a 3 ... no menu de troca (ou quando o seu Pokémon desmaia): escolhe quem entra
 *   ENTER ... pula o voo de câmera da abertura
 *   R ....... reinicia a batalha (com novo voo de câmera)
 *   ESPAÇO .. pausa / retoma
 *   ESC ..... sai
 * Mouse: botão esquerdo arrasta para girar a câmera | roda faz zoom
 */
#pragma once

#include <string>

#include "app/Input.hpp"
#include "game/Arena.hpp"
#include "game/Battle.hpp"
#include "game/Team.hpp"
#include "gfx/Camera.hpp"
#include "gfx/Hud.hpp"
#include "gfx/Lighting.hpp"
#include "gfx/ResultScreen.hpp"

struct AppOptions {
    // Pokémon que abre a batalha em cada lado: nome (ex.: "gengar") ou caminho de um .glb.
    // Vazio = o primeiro de cada time em Species.cpp. Os outros 5 completam o time.
    std::string choice[2];
};

class Application {
public:
    static Application& instance();

    // Cria a janela, carrega os dois times e registra os callbacks.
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
    void startBattleIntro();   // volta a câmera à pose padrão e inicia o voo de abertura
    void updateTitle();
    void shutdown();
    void printHelp() const;
    HudState makeHudState() const;

    Team playerTeam;     // lado esquerdo
    Team opponentTeam;   // lado direito
    Battle battle{playerTeam, opponentTeam};
    Camera camera;
    Lighting lighting;
    Arena arena;
    Input input;

    Hud hud;
    ResultScreen resultScreen;

    bool paused{false};
    int lastMs{0};
    float dt{0.0f};
    std::string lastTitle;
};

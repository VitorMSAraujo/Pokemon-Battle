/*
 * Application.hpp - Liga o GLUT ao resto do projeto.
 *
 * A Application registra os callbacks do GLUT e repassa cada
 * evento para os módulos: Camera, Lighting, Arena, Team, Battle, Hud e Input.
 * Também calcula o deltaTime (tempo do último quadro, em segundos).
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

// Configuração inicial de escolha dos Pokémon
struct AppOptions {
    std::string choice[2];  // Nome da espécie ou caminho do .glb para os dois lados
};

class Application {
public:
    static Application& instance();

    // Cria a janela, carrega os dois times e registra os callbacks
    bool init(int argc, char** argv, const AppOptions& options);

    // Entra no loop do GLUT
    void run();

    // Retorna o intervalo de tempo entre o quadro atual e o anterior (segundos)
    float deltaTime() const { return dt; }

private:
    Application() = default;

    // Funções que o GLUT chama (cada uma só repassa para o método da instância)
    static void displayCb();
    static void idleCb();
    static void reshapeCb(int w, int h);
    static void mouseCb(int button, int state, int x, int y);
    static void motionCb(int x, int y);
    static void keyboardCb(unsigned char key, int x, int y);

    // Métodos internos de tratamento dos eventos do GLUT
    void onDisplay();
    void onIdle();
    void onReshape(int w, int h);
    void onMouse(int button, int state, int x, int y);
    void onMotion(int x, int y);
    void onKeyboard(unsigned char key);

    // Métodos de inicialização e gestão de cena
    void initGL();
    void placePokemon();
    void startBattleIntro();   // Inicia o voo cinemático da câmara com curvas de Bézier
    void updateTitle();
    void shutdown();
    void printHelp() const;
    HudState makeHudState() const;

    // Módulos do jogo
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

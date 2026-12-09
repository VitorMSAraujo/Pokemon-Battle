/*
 * Pokémon Champions 3D - batalha de Pokémon em C++17 + OpenGL 2.1 + GLUT
 *
 * Compilar:  make
 * Executar (a partir da pasta raiz do projeto):
 *   ./pokemon_2                       times 1 e 2 de game/Species.cpp, na ordem da tabela
 *   ./pokemon_2 gengar lucario        escolhe quem abre a batalha em cada lado
 *   ./pokemon_2 a.glb b.glb           também aceita o caminho de um .glb
 */

#include <string>

#include "app/Application.hpp"

int main(int argc, char** argv) {
    AppOptions options;

    // Os dois primeiros argumentos são o Pokémon que abre a batalha de cada lado
    int n = 0;
    for (int i = 1; i < argc && n < 2; ++i) {
        std::string arg = argv[i];
        if (arg.empty() || arg[0] == '-') continue;
        options.choice[n++] = arg;
    }

    // Gerênciamento delegado ao Application
    Application& app = Application::instance();
    if (!app.init(argc, argv, options)) return 1;

    app.run();
    return 0;
}

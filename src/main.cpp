/*
 * Pokémon Champions 3D - batalha de Pokémon em C++17 + OpenGL 2.1 + GLUT
 *
 * Compilar:  make
 * Executar (a partir da pasta raiz do projeto):
 *   ./pokemon_2                                   primeiro modelo de team_1 x primeiro de team_2
 *   ./pokemon_2 jogador.glb oponente.glb          modelos escolhidos
 */

#include <algorithm>
#include <cctype>
#include <string>

#include "app/Application.hpp"

namespace {

std::string toLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return std::tolower(c); });
    return s;
}

bool endsWith(const std::string& s, const std::string& suffix) {
    return s.size() >= suffix.size() && s.compare(s.size() - suffix.size(), suffix.size(), suffix) == 0;
}

}  // namespace

int main(int argc, char** argv) {
    AppOptions options;

    // Os dois primeiros argumentos que terminam em .glb são o jogador e o oponente
    int n = 0;
    for (int i = 1; i < argc && n < 2; ++i) {
        std::string arg = argv[i];
        if (arg.empty() || arg[0] == '-') continue;
        if (endsWith(toLower(arg), ".glb")) options.modelPaths[n++] = arg;
    }

    Application& app = Application::instance();
    if (!app.init(argc, argv, options)) return 1;

    app.run();
    return 0;
}

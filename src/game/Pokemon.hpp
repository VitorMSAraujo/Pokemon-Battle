/*
 * Pokemon.hpp - Representa um Pokémon em batalha: Model 3D + Transform + atributos.
 *
 * - Carrega a malha e animações esqueletais (.glb) e normaliza automaticamente a
 *   escala e o pivô para que os pés toquem o chão em y = 0 (prática 02).
 * - Associa os dados de combate (nome, tipos, HP e golpes) a partir de Species.cpp.
 * - Desenha o modelo em dois passes (opacos e translúcidos - prática 03) além da
 *   silhueta para sombra planar projetada no piso.
 */
#pragma once

#include <memory>
#include <string>
#include <vector>

#include "game/Move.hpp"
#include "game/Type.hpp"
#include "gfx/Model.hpp"
#include "math/Math3D.hpp"
#include "math/Transform.hpp"

// Estados possíveis de um Pokémon durante a batalha
enum class PokemonState { Idle, Attacking, Hit, Fainted };

class Pokemon {
public:
    // Carrega um .glb, cria recursos na GPU e preenche os dados de batalha
    bool load(const std::string& path);

    // Libera a malha e texturas do modelo na GPU
    void unload() { model.reset(); }
    bool isLoaded() const { return model != nullptr; }

    // Avança a animação esquelética em dt segundos
    void update(float dt);

    // Renderização em dois passes + silhueta de sombra (prática 02 e 03)
    void drawOpaque() const;
    void drawShadow() const;
    void drawTranslucent() const;

    // --- Controle de animações esqueletais ---
    void selectAnimation(int idx);   // Dá a volta nos limites (-1 vai para a última)
    void restartAnimation();
    int animationCount() const;
    int animationIndex() const;
    const char* animationName() const;
    bool playAnimation(const std::string& animation, bool loop = true);
    void playIdle();               // Toca a animação de repouso ("Battle Idle" ou "Idle")
    void resetBattleState();       // Restaura HP cheio, estado Idle e escala normal (nova batalha)
    bool isPlayingOnce() const {
        return !animationLoop;
    }
    float animationDuration() const {
        return model ? model->getDuration() : 0.0f;
    }

    // --- Posição, rotação e escala no espaço do mundo (prática 02) ---
    Transform transform;

    // --- Dados de batalha ---
    std::string name;
    Type type1{Type::Normal};
    Type type2{Type::None};
    int hp{100};
    int hpMax{100};
    PokemonState state{PokemonState::Idle};
    std::vector<Move> moves;

private:
    // Aplica as transformações de mundo, normalização de escala e pivô na pilha OpenGL (prática 02)
    void applyPlacement() const;

    std::unique_ptr<Model> model;
    float animTime{0.0f};
    bool animationLoop{true};
    float baseScale{1.0f};              // Escala calculada para normalizar a altura do modelo
    Vec3 pivot{0.0f, 0.0f, 0.0f};       // Centro (x, z) e base (y) da bounding box original
    
};

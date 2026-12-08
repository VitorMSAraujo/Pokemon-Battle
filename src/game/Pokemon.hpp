/*
 * Pokemon.hpp - Um Pokémon em campo: Model + Transform + dados de batalha.
 *
 * - O Model (.glb) é carregado e ajustado automaticamente: cada Pokémon recebe a
 *   altura definida em Species.cpp, com os pés em y = 0, não importa a escala do arquivo.
 * - Nome, tipos, vida e golpes vêm da tabela de Species.cpp (e os golpes de MoveData.cpp).
 * - O Transform diz onde o Pokémon está na arena e para onde olha.
 * - Os campos de batalha (hp, moves, state) são o CONTRATO com a Battle (Fase 2).
 *
 * Desenho em dois passes (opacos / translúcidos), chamados pela Application.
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

enum class PokemonState { Idle, Attacking, Hit, Fainted };

class Pokemon {
public:
    // Carrega um .glb. Se falhar, o Pokémon anterior (se houver) continua valendo.
    bool load(const std::string& path);
    void unload() { model.reset(); }
    bool isLoaded() const { return model != nullptr; }

    void update(float dt);
    void drawOpaque() const;
    void drawShadow() const;
    void drawTranslucent() const;

    // --- Animações ---
    void selectAnimation(int idx);   // dá a volta nos limites (-1 vai para a última)
    void restartAnimation();
    int animationCount() const;
    int animationIndex() const;
    const char* animationName() const;
    bool playAnimation(const std::string& animation, bool loop = true);
    void playIdle();   // animacao de repouso ("Battle Idle" ou "Idle")
    void resetBattleState();   // vida cheia, em pe e na escala normal (nova batalha)
    bool isPlayingOnce() const {
        return !animationLoop;
    }
    float animationDuration() const {
        return model ? model->getDuration() : 0.0f;
    }

    // --- Posição e orientação no mundo ---
    Transform transform;

    // --- Dados de batalha (contrato com a Battle) ---
    std::string name;
    Type type1{Type::Normal};
    Type type2{Type::None};
    int hp{100};
    int hpMax{100};
    PokemonState state{PokemonState::Idle};
    std::vector<Move> moves;

private:
    void applyPlacement() const;

    std::unique_ptr<Model> model;
    float animTime{0.0f};
    bool animationLoop{true};
    float baseScale{1.0f};              // escala que normaliza a altura do modelo
    Vec3 pivot{0.0f, 0.0f, 0.0f};       // centro (x, z) e base (y) do modelo original
    
};

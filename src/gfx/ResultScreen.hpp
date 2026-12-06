#pragma once

#include <memory>
#include "gfx/Model.hpp"
#include "gfx/Lighting.hpp"

// Tela 3D independente, exibida somente quando a batalha termina.
class ResultScreen {
public:
    void show(bool playerWon);
    void update(float dt);
    void draw(const Lighting& lighting) const;
    void reset();

private:
    std::unique_ptr<Model> trainer;

    bool active{false};
    bool won{false};

    float time{0.0f};

    Vec3 center{0.0f, 0.0f, 0.0f};
    Vec3 extent{1.0f, 2.0f, 1.0f};
};
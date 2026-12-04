#pragma once

#include "game/Pokemon.hpp"
#include "game/Battle.hpp"

class Hud {
public:

    void draw(
        const Pokemon& player,
        const Pokemon& opponent,
        const Battle& battle,
        bool paused
    ) const;
};
/* Arena.hpp - Cenário da batalha Pokémon */
#pragma once

class Arena {
private:
	unsigned int textureId = 0;
	unsigned int emblemTextureId = 0;

public:
    void init();
    void draw() const;
    void drawLightGrid() const;
};

/* Arena.hpp - Cenário da batalha Pokémon */
#pragma once

class Arena {
private:
	unsigned int floorTextureId = 0;
	unsigned int emblemTextureId = 0;
	unsigned int skyTextureId = 0;
	unsigned int grandstandTextureId = 0;

public:
    void init();
    void draw() const;
    void drawLightGrid() const;
    void drawSky() const;
    void drawTurnSpotlightBeam(float x, float y, float z) const;
};

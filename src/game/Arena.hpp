/*
 * Arena.hpp - Cenário 3D da batalha Pokémon.
 *
 * Gerencia o carregamento das texturas do ambiente (piso, emblema central, céu e
 * arquibancada - prática 05) e o desenho da geometria da arena, cúpula celeste,
 * grade luminosa e feixe volumétrico do holofote de turno (práticas 02, 03, 04 e 05).
 */
#pragma once

class Arena {
private:
	unsigned int floorTextureId = 0;       // ID da textura repetida do piso
	unsigned int emblemTextureId = 0;      // ID da textura do emblema central
	unsigned int skyTextureId = 0;         // ID da textura da cúpula celeste (skydome)
	unsigned int grandstandTextureId = 0;  // ID da textura de concreto da arquibancada

public:
    // Carrega as imagens do disco e cria os objetos de textura com mipmaps (prática 05)
    void init();

    // Desenha o piso, emblema, arquibancada, parede externa e base da arena
    void draw() const;

    // Desenha as faixas luminosas translúcidas sobre o piso (blend aditivo - prática 03)
    void drawLightGrid() const;

    // Desenha a esfera interna do céu ao redor da arena (prática 02 e 05)
    void drawSky() const;

    // Desenha o cone translúcido do holofote sobre o Pokémon do turno ativo (prática 03 e 04)
    void drawTurnSpotlightBeam(float x, float y, float z) const;
};

/*
 * Lighting.hpp - Iluminação e sombreamento (prática 04).
 *
 *   init()  - liga as luzes 0 e 1, define o material e o modelo de sombreamento.
 *   apply() - posiciona/colore as luzes; deve ser chamado DEPOIS da câmera,
 *             porque a posição da luz é guardada em coordenadas de câmera.
 *
 * O GL_LIGHTING em si é ligado/desligado pelo Model e pela Arena.
 */
#pragma once

class Lighting {
public:
    void init();
    void apply() const;
		void applyTurnSpotlight(float x, float y, float z, bool enabled) const;
};

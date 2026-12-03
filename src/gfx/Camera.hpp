/*
 * Camera.hpp - Câmera orbital (prática 02: gluLookAt e gluPerspective).
 *
 * A câmera gira em torno de um ponto alvo (yaw/pitch) a uma certa distância.
 * Os modos Cinematográfico (Bézier) e SeguirAlvo entram na Fase 5.
 */
#pragma once

#include "math/Math3D.hpp"

class Camera {
public:
    // Ajusta viewport e projeção em perspectiva. Chamar no reshape.
    void reshape(int w, int h);

    // Zera a modelview e posiciona a câmera (gluLookAt). Chamar no início do display.
    void apply() const;

    // Gira em torno do alvo, em graus (usado pelo teclado).
    void rotate(float dYaw, float dPitch);

    // Gira conforme o movimento do mouse, em pixels.
    void orbit(int dx, int dy);

    // Aproxima (factor < 1) ou afasta (factor > 1) a câmera, dentro de um limite.
    void zoom(float factor);

private:
    float yaw{25.0f}, pitch{15.0f}, distance{9.0f};
    Vec3 target{0.0f, 1.0f, 0.0f};
};

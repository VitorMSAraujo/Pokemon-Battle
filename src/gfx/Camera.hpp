/*
 * Camera.hpp - Câmera orbital e voo cinematográfico (práticas 02 e 06).
 *
 * Dois modos:
 *   Free       câmera orbital: gira em torno de um alvo (yaw/pitch) a uma distância (gluLookAt)
 *   Cinematic  voo de abertura: o olho e o ponto observado percorrem caminhos de Bézier
 *              (BezierPath) e, ao fim, a câmera cai na pose Free sem nenhum salto
 */
#pragma once

#include "math/BezierPath.hpp"
#include "math/Math3D.hpp"

enum class CameraMode { Free, Cinematic };

class Camera {
public:
    // Ajusta viewport e projeção em perspectiva. Chamar no reshape.
    void reshape(int w, int h);

    // Zera a modelview e posiciona a câmera (gluLookAt). Chamar no início do display.
    void apply() const;

    // Avança o voo cinematográfico (se houver um em andamento).
    void update(float dt);

    // Começa o voo de abertura: visão ampla -> perto do oponente -> perto do jogador -> pose da batalha.
    void startIntro(const Vec3& playerPos, const Vec3& opponentPos);
    void skipIntro();
    bool isCinematic() const { return mode == CameraMode::Cinematic; }

    // Volta à pose orbital padrão (e cancela qualquer voo).
    void resetPose() { *this = Camera{}; }

    // Gira em torno do alvo, em graus. Ignorado durante o voo.
    void rotate(float dYaw, float dPitch);

    // Gira conforme o movimento do mouse, em pixels. Ignorado durante o voo.
    void orbit(int dx, int dy);

    // Aproxima (factor < 1) ou afasta (factor > 1) a câmera, dentro de um limite. Ignorado durante o voo.
    void zoom(float factor);

    // Onde está o olho e o que ele observa agora (no modo atual).
    Vec3 eyePosition() const;
    Vec3 lookAtPoint() const;

private:
    Vec3 orbitEye() const;
    float introProgress() const;   // 0..1 com início e fim suaves

    CameraMode mode{CameraMode::Free};

    // Modo Free
    float yaw{25.0f}, pitch{15.0f}, distance{9.0f};
    Vec3 target{0.0f, 1.0f, 0.0f};

    // Modo Cinematic
    BezierPath eyePath;       // por onde o olho passa
    BezierPath targetPath;    // o que o olho observa a cada instante
    float introTime{0.0f};
};

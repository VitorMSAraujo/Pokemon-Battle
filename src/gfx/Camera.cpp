/*
 * Camera.cpp - Implementação da câmera orbital e do voo de abertura cinematográfico.
 *
 * Responsabilidades:
 *   - atualizar viewport e frustum de perspectiva no redimensionamento da janela;
 *   - calcular a posição orbital em coordenadas esféricas ao redor da arena;
 *   - interpolar as curvas de Bézier do voo inicial com curva smoothstep.
 */
#include "gfx/Camera.hpp"

#include <GL/glut.h>

#include <algorithm>
#include <cmath>

namespace {

// Duração total do voo cinematográfico de abertura, em segundos.
constexpr float INTRO_DURATION = 5.5f;

}  // namespace

// -----------------------------------------------------------------------------
// Projeção e posicionamento da câmera
// -----------------------------------------------------------------------------

void Camera::reshape(int w, int h) {
    if (h < 1) h = 1;
    glViewport(0, 0, w, h);

    // Configura o volume de visualização em perspectiva (FOV 40°, planos near/far)
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(40.0, static_cast<double>(w) / h, 0.1, 100.0);
    glMatrixMode(GL_MODELVIEW);
}

// Calcula a posição do olho em coordenadas esféricas ao redor do alvo (modo Free)
Vec3 Camera::orbitEye() const {
    float radPitch = pitch * 3.14159265f / 180.0f;
    float radYaw = yaw * 3.14159265f / 180.0f;

    return {target.x + distance * std::cos(radPitch) * std::sin(radYaw),
            target.y + distance * std::sin(radPitch),
            target.z + distance * std::cos(radPitch) * std::cos(radYaw)};
}

// Progresso normalizado do voo com aceleração e desaceleração suaves (smoothstep)
float Camera::introProgress() const {
    float k = std::clamp(introTime / INTRO_DURATION, 0.0f, 1.0f);
    return k * k * (3.0f - 2.0f * k);
}

Vec3 Camera::eyePosition() const {
    return mode == CameraMode::Cinematic ? eyePath.evaluate(introProgress()) : orbitEye();
}

Vec3 Camera::lookAtPoint() const {
    return mode == CameraMode::Cinematic ? targetPath.evaluate(introProgress()) : target;
}

void Camera::apply() const {
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    const Vec3 eye = eyePosition();
    const Vec3 look = lookAtPoint();

    // Orienta a câmera com o eixo Y mundial apontando para cima
    gluLookAt(eye.x, eye.y, eye.z,
              look.x, look.y, look.z,
              0.0f, 1.0f, 0.0f);
}

// -----------------------------------------------------------------------------
// Voo cinematográfico de abertura
// -----------------------------------------------------------------------------

void Camera::startIntro(const Vec3& playerPos, const Vec3& opponentPos) {
    const Vec3 middle = (playerPos + opponentPos) * 0.5f;

    // Pontos de controle da trajetória do olho: vista aérea -> oponente -> jogador
    // -> pose orbital padrão (garante transição contínua para o modo Free)
    eyePath.build({
        middle + Vec3{0.0f, 13.0f, 17.0f},
        opponentPos + Vec3{3.5f, 2.6f, 5.5f},
        playerPos + Vec3{-3.5f, 2.6f, 5.5f},
        orbitEye()
    });

    // Pontos de controle do foco: centro da arena -> oponente -> jogador -> alvo padrão
    targetPath.build({
        middle + Vec3{0.0f, 0.5f, 0.0f},
        opponentPos + Vec3{0.0f, 1.1f, 0.0f},
        playerPos + Vec3{0.0f, 1.1f, 0.0f},
        target
    });

    introTime = 0.0f;
    mode = CameraMode::Cinematic;
}

void Camera::skipIntro() {
    mode = CameraMode::Free;
}

void Camera::update(float dt) {
    if (mode != CameraMode::Cinematic) return;

    introTime += dt;
    if (introTime >= INTRO_DURATION) {
        mode = CameraMode::Free;
    }
}

// -----------------------------------------------------------------------------
// Controle orbital interativo (ativo apenas no modo Free)
// -----------------------------------------------------------------------------

void Camera::rotate(float dYaw, float dPitch) {
    if (mode == CameraMode::Cinematic) return;
    yaw += dYaw;
    pitch = std::clamp(pitch + dPitch, -5.0f, 85.0f);
}

void Camera::orbit(int dx, int dy) {
    rotate(-dx * 0.4f, dy * 0.4f);
}

void Camera::zoom(float factor) {
    if (mode == CameraMode::Cinematic) return;
    distance = std::clamp(distance * factor, 2.0f, 40.0f);
}

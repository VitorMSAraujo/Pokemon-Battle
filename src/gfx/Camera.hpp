/*
 * Camera.hpp - Câmera orbital e voo cinematográfico da arena.
 *
 * Responsabilidades:
 *   - configurar a projeção em perspectiva (gluPerspective) e o viewport no reshape;
 *   - operar em dois modos distintos:
 *       * Free      : câmera orbital em coordenadas esféricas (yaw, pitch, distance)
 *                     ao redor de um ponto alvo (target) via gluLookAt;
 *       * Cinematic : voo de abertura suave sobre curvas de Bézier (BezierPath) para
 *                     a posição do olho e o ponto observado, convergindo sem salto
 *                     para a pose padrão de batalha ao término da introdução.
 */
#pragma once

#include "math/BezierPath.hpp"
#include "math/Math3D.hpp"

// Modos de operação da câmera da cena 3D.
enum class CameraMode { Free, Cinematic };

class Camera {
public:
    // Ajusta o viewport e a matriz de projeção em perspectiva. Chamar no reshape.
    void reshape(int w, int h);

    // Reinicia a matriz MODELVIEW e aplica a transformação de visualização (gluLookAt).
    void apply() const;

    // Avança o tempo do voo cinematográfico enquanto o modo Cinematic estiver ativo.
    void update(float dt);

    // Inicia o voo de abertura: vista aérea -> oponente -> jogador -> pose de batalha.
    void startIntro(const Vec3& playerPos, const Vec3& opponentPos);

    // Interrompe imediatamente o voo de abertura e retorna ao controle orbital livre.
    void skipIntro();

    // Indica se a câmera está executando a animação cinematográfica inicial.
    bool isCinematic() const { return mode == CameraMode::Cinematic; }

    // Restaura os parâmetros orbitais padrão e cancela qualquer voo em andamento.
    void resetPose() { *this = Camera{}; }

    // Rotaciona a câmera ao redor do alvo em graus (ignorado durante o voo).
    void rotate(float dYaw, float dPitch);

    // Converte o deslocamento do mouse em pixels para rotação orbital (ignorado no voo).
    void orbit(int dx, int dy);

    // Aproxima (factor < 1) ou afasta (factor > 1) a câmera dentro dos limites definidos.
    void zoom(float factor);

    // Retorna a posição mundial atual do observador (olho) no modo ativo.
    Vec3 eyePosition() const;

    // Retorna o ponto mundial atualmente observado pela câmera no modo ativo.
    Vec3 lookAtPoint() const;

private:
    // Converte coordenadas esféricas (yaw, pitch, distance) em posição cartesiana 3D.
    Vec3 orbitEye() const;

    // Normaliza o tempo da introdução em [0, 1] com suavização (smoothstep).
    float introProgress() const;

    CameraMode mode{CameraMode::Free};

    // Parâmetros da câmera orbital (modo Free)
    float yaw{25.0f}, pitch{15.0f}, distance{9.0f};
    Vec3 target{0.0f, 1.0f, 0.0f};

    // Trajetórias de Bézier da câmera cinematográfica (modo Cinematic)
    BezierPath eyePath;       // trajetória percorrida pela posição do olho
    BezierPath targetPath;    // trajetória do ponto focal observado a cada instante
    float introTime{0.0f};    // tempo decorrido desde o início do voo de abertura
};

/*
 * Skeleton.hpp - Hierarquia de juntas (esqueleto) e amostragem de animações glTF.
 *
 * Responsabilidades:
 *   - armazenar as skins do modelo (inverse bind matrices e matrizes finais das juntas);
 *   - manter os canais de animação (posição, rotação e escala) da faixa ativa;
 *   - interpolar keyframes no tempo (lerp / slerp) e calcular, a cada quadro, a
 *     transformação de skinning de cada junta no espaço do modelo.
 *
 * Observação: a deformação efetiva dos vértices (skinning na CPU) é realizada em Model.
 */
#pragma once

#include <string>
#include <vector>

#include "math/Math3D.hpp"

struct cgltf_node;
struct cgltf_data;

// Propriedade transformacional animada por um canal glTF.
enum class ChannelType { Position, Rotation, Scale };

// Canal individual que anima uma propriedade de um nó da hierarquia ao longo do tempo.
struct AnimationChannel {
    cgltf_node* node{nullptr};
    ChannelType type{ChannelType::Position};
    std::vector<float> times;     // instantes dos keyframes (em segundos)
    std::vector<float> values;    // valores empacotados (3 floats para vec3, 4 para quat)

    // Interpola os keyframes no instante t e atualiza a transformação local do nó.
    void sample(float t) const;
};

// Conjunto de juntas e matrizes associadas a uma malha com skinning.
struct Skin {
    int jointCount{0};
    std::vector<Mat4> inverseBindMatrices;   // transforma da pose de bind para o espaço da junta
    std::vector<Mat4> jointMatrices;         // matriz final de skinning no quadro atual
};

class Skeleton {
public:
    // Extrai as skins e matrizes inversas de bind do arquivo carregado (sem assumir posse).
    void init(cgltf_data* gltf);

    // Imprime no console todas as animações disponíveis no modelo.
    void listAnimations() const;

    // Procura uma animação pelo nome (busca parcial case-insensitive); retorna -1 se falhar.
    int findAnimationByName(const std::string& query) const;

    // Ativa a animação de índice idx e carrega seus canais de keyframes.
    bool selectAnimation(int idx);

    // Amostra a animação em currentTime (em loop) e recalcula as matrizes das juntas.
    void update(float currentTime);

    float getDuration() const { return duration; }
    int animationCount() const;
    int activeAnimation() const { return activeAnimIndex; }
    const char* getCurrentAnimName() const;
    const std::vector<Skin>& getSkins() const { return skins; }

private:
    cgltf_data* data{nullptr};
    std::vector<Skin> skins;
    std::vector<AnimationChannel> channels;

    float duration{0.0f};
    int activeAnimIndex{-1};
};

/*
 * Skeleton.hpp - Esqueleto e animação de um modelo glTF.
 *
 * Responsabilidades:
 *   - guardar as skins (matrizes inversas de bind + matrizes das juntas);
 *   - guardar os canais da animação ativa e amostrá-los no tempo;
 *   - calcular, a cada quadro, a matriz final de cada junta.
 *
 * A aplicação das matrizes nos vértices (skinning na CPU) fica no Model.
 */
#pragma once

#include <string>
#include <vector>

#include "math/Math3D.hpp"

struct cgltf_node;
struct cgltf_data;

enum class ChannelType { Position, Rotation, Scale };

// Um canal anima uma propriedade (posição, rotação ou escala) de um nó.
struct AnimationChannel {
    cgltf_node* node{nullptr};
    ChannelType type{ChannelType::Position};
    std::vector<float> times;
    std::vector<float> values;

    // Interpola os keyframes no instante t e escreve o resultado no nó.
    void sample(float t) const;
};

struct Skin {
    int jointCount{0};
    std::vector<Mat4> inverseBindMatrices;
    std::vector<Mat4> jointMatrices;
};

class Skeleton {
public:
    // Lê as skins do arquivo (o Model continua dono do cgltf_data).
    void init(cgltf_data* gltf);

    void listAnimations() const;
    int findAnimationByName(const std::string& query) const;
    bool selectAnimation(int idx);

    // Amostra a animação em currentTime e recalcula as matrizes das juntas.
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

/*
 * Skeleton.cpp - Implementação da amostragem de keyframes e cálculo de juntas.
 *
 * Responsabilidades:
 *   - localizar keyframes vizinhos via busca binária (std::upper_bound);
 *   - interpolar translação e escala linearmente (lerp) e rotações esfericamente (slerp);
 *   - multiplicar a transformação mundial de cada junta pela inverse bind matrix.
 */
#include "gfx/Skeleton.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <iostream>
#include <iterator>

#include "cgltf.h"

// -----------------------------------------------------------------------------
// AnimationChannel (interpolação de keyframes)
// -----------------------------------------------------------------------------

void AnimationChannel::sample(float t) const {
    if (times.empty() || !node) return;
    int numKeys = static_cast<int>(times.size());
    int comp = (type == ChannelType::Rotation) ? 4 : 3;

    int i0 = 0, i1 = 0;
    float factor = 0.0f;

    // Fora do intervalo de keyframes, mantém o valor extremo; no intervalo,
    // encontra os dois quadros adjacentes e calcula o fator normalizado [0, 1].
    if (numKeys == 1 || t <= times.front()) {
        i0 = i1 = 0;
    } else if (t >= times.back()) {
        i0 = i1 = numKeys - 1;
    } else {
        auto it = std::upper_bound(times.begin(), times.end(), t);
        i1 = static_cast<int>(std::distance(times.begin(), it));
        i0 = i1 - 1;
        factor = (t - times[i0]) / (times[i1] - times[i0]);
    }

    const float* v0 = &values[i0 * comp];
    const float* v1 = &values[i1 * comp];

    if (type == ChannelType::Rotation) {
        // Interpolação esférica (SLERP) preserva velocidade angular constante
        Quat q0{v0[0], v0[1], v0[2], v0[3]};
        Quat q1{v1[0], v1[1], v1[2], v1[3]};
        Quat qr = slerp(q0, q1, factor);
        node->rotation[0] = qr.x; node->rotation[1] = qr.y;
        node->rotation[2] = qr.z; node->rotation[3] = qr.w;
        node->has_rotation = 1;
    } else if (type == ChannelType::Position) {
        Vec3 p0{v0[0], v0[1], v0[2]}, p1{v1[0], v1[1], v1[2]};
        Vec3 pr = lerp(p0, p1, factor);
        node->translation[0] = pr.x; node->translation[1] = pr.y; node->translation[2] = pr.z;
        node->has_translation = 1;
    } else if (type == ChannelType::Scale) {
        Vec3 s0{v0[0], v0[1], v0[2]}, s1{v1[0], v1[1], v1[2]};
        Vec3 sr = lerp(s0, s1, factor);
        node->scale[0] = sr.x; node->scale[1] = sr.y; node->scale[2] = sr.z;
        node->has_scale = 1;
    }
}

// -----------------------------------------------------------------------------
// Skeleton (gerenciamento de skins, faixas de animação e atualização)
// -----------------------------------------------------------------------------

void Skeleton::init(cgltf_data* gltf) {
    data = gltf;
    skins.clear();
    if (!data) return;

    skins.resize(data->skins_count);
    for (size_t i = 0; i < data->skins_count; ++i) {
        const auto& s = data->skins[i];
        skins[i].jointCount = static_cast<int>(s.joints_count);
        skins[i].inverseBindMatrices.resize(s.joints_count);
        skins[i].jointMatrices.resize(s.joints_count);

        if (s.inverse_bind_matrices) {
            cgltf_accessor_unpack_floats(s.inverse_bind_matrices,
                                         reinterpret_cast<float*>(skins[i].inverseBindMatrices.data()),
                                         s.joints_count * 16);
        } else {
            for (size_t j = 0; j < s.joints_count; ++j)
                skins[i].inverseBindMatrices[j] = Mat4::identity();
        }
    }
}

void Skeleton::listAnimations() const {
    if (!data || data->animations_count == 0) {
        std::cout << "Nenhuma animação encontrada no modelo.\n";
        return;
    }
    std::cout << "Animações disponíveis (" << data->animations_count << " no total):\n";
    for (size_t i = 0; i < data->animations_count; ++i) {
        std::cout << "  [" << i << "] " << (data->animations[i].name ? data->animations[i].name : "Sem Nome")
                  << " (" << data->animations[i].channels_count << " canais)\n";
    }
}

int Skeleton::findAnimationByName(const std::string& query) const {
    if (!data || data->animations_count == 0) return -1;
    std::string qLower = query;
    std::transform(qLower.begin(), qLower.end(), qLower.begin(), ::tolower);

    for (size_t i = 0; i < data->animations_count; ++i) {
        if (!data->animations[i].name) continue;
        std::string nameLower = data->animations[i].name;
        std::transform(nameLower.begin(), nameLower.end(), nameLower.begin(), ::tolower);
        if (nameLower.find(qLower) != std::string::npos) return static_cast<int>(i);
    }
    return -1;
}

bool Skeleton::selectAnimation(int idx) {
    if (!data || data->animations_count == 0) return false;
    if (idx < 0 || idx >= static_cast<int>(data->animations_count)) return false;

    activeAnimIndex = idx;
    channels.clear();
    duration = 0.0f;

    const cgltf_animation& anim = data->animations[idx];
    channels.resize(anim.channels_count);

    for (size_t i = 0; i < anim.channels_count; ++i) {
        const auto& ch = anim.channels[i];
        auto& c = channels[i];

        c.node = ch.target_node;
        c.type = (ch.target_path == cgltf_animation_path_type_rotation) ? ChannelType::Rotation :
                 (ch.target_path == cgltf_animation_path_type_scale) ? ChannelType::Scale : ChannelType::Position;

        int comp = (c.type == ChannelType::Rotation) ? 4 : 3;
        size_t count = ch.sampler->input->count;

        c.times.resize(count);
        c.values.resize(count * comp);

        cgltf_accessor_unpack_floats(ch.sampler->input, c.times.data(), count);
        cgltf_accessor_unpack_floats(ch.sampler->output, c.values.data(), count * comp);

        // A duração total da animação corresponde ao maior timestamp entre todos os canais
        if (!c.times.empty() && c.times.back() > duration) {
            duration = c.times.back();
        }
    }
    return true;
}

int Skeleton::animationCount() const {
    return data ? static_cast<int>(data->animations_count) : 0;
}

const char* Skeleton::getCurrentAnimName() const {
    if (data && activeAnimIndex >= 0 && activeAnimIndex < static_cast<int>(data->animations_count)) {
        return data->animations[activeAnimIndex].name ? data->animations[activeAnimIndex].name : "Sem Nome";
    }
    return "Nenhuma";
}

void Skeleton::update(float currentTime) {
    if (!data) return;
    if (duration > 0.0f) currentTime = std::fmod(currentTime, duration);  // animação em loop contínuo

    // 1. Atualiza as transformações locais de todos os nós animados
    for (const auto& channel : channels) channel.sample(currentTime);

    // 2. Calcula a matriz final de cada junta: M_joint = M_world(joint) * M_inverseBind
    for (size_t i = 0; i < data->skins_count && i < skins.size(); ++i) {
        const auto& s = data->skins[i];
        for (int j = 0; j < skins[i].jointCount; ++j) {
            Mat4 worldTransform;
            cgltf_node_transform_world(s.joints[j], worldTransform.m);
            skins[i].jointMatrices[j] = worldTransform * skins[i].inverseBindMatrices[j];
        }
    }
}

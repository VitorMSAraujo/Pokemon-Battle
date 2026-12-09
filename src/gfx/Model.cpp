/*
 * Model.cpp - Implementação do carregamento glTF/GLB, skinning na CPU e renderização.
 *
 * Responsabilidades:
 *   - decodificar texturas embutidas (PNG/JPEG) com stb_image e gerar mipmaps;
 *   - desempacotar atributos de vértice (posição, normal, UV, juntas e pesos);
 *   - deformar vértices e normais a cada quadro (Linear Blend Skinning na CPU);
 *   - submeter vertex arrays ao OpenGL em passes opaco, silhueta e translúcido.
 */
#include "gfx/Model.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <utility>

#include "cgltf.h"
#include "stb_image.h"

namespace {
// Opacidade base do efeito de fogo e de sua camada auxiliar ("mask")
constexpr float FOGO_ALFA = 0.85f;
constexpr float MASCARA_ALFA = 0.25f;
}

// -----------------------------------------------------------------------------
// Ciclo de vida e carregamento do arquivo glTF/GLB
// -----------------------------------------------------------------------------

Model::~Model() {
    if (!textureIDs.empty()) glDeleteTextures(static_cast<GLsizei>(textureIDs.size()), textureIDs.data());
    if (data) cgltf_free(data);
}

bool Model::loadFile(const std::string& filename) {
    cgltf_options options{};
    if (cgltf_parse_file(&options, filename.c_str(), &data) != cgltf_result_success ||
        cgltf_load_buffers(&options, data, filename.c_str()) != cgltf_result_success) {
        std::cerr << "Erro ao carregar o arquivo glTF/GLB: " << filename << std::endl;
        return false;
    }
    return true;
}

// Inicializa texturas e buffers de malha após a criação do contexto OpenGL
void Model::initGLResources() {
    if (!data) return;
    loadTextures();
    loadMeshes();
}

bool Model::selectAnimation(int idx) {
    if (!skeleton.selectAnimation(idx)) return false;

    std::cout << "  animação [" << idx << "/" << skeleton.animationCount() << "]: "
              << skeleton.getCurrentAnimName() << " (" << skeleton.getDuration() << "s)\n";
    return true;
}

// -----------------------------------------------------------------------------
// Atualização da animação e skinning linear na CPU
// -----------------------------------------------------------------------------

void Model::update(float time) {
    if (!data) return;
    elapsed = time;
    skeleton.update(time);   // interpola keyframes -> calcula matrizes das juntas
    applySkinning();         // aplica matrizes das juntas -> deforma vértices
}

// Skinning na CPU: cada vértice resulta da soma ponderada (até 4 juntas) da sua
// posição e normal originais transformadas pelas respectivas matrizes de junta.
void Model::applySkinning() {
    const auto& skins = skeleton.getSkins();

    for (auto& prim : primitives) {
        if (prim.skinIndex < 0 || prim.skinIndex >= static_cast<int>(skins.size())) {
            // Malha rígida (sem skin): acompanha a matriz mundial do nó proprietário
            // (que pode ser animado diretamente), conforme a especificação do glTF.
            Mat4 world;
            if (prim.node) cgltf_node_transform_world(prim.node, world.m);
            for (int v = 0; v < prim.numVertices; ++v) {
                prim.animatedPos[v] = world.transformPoint(prim.pos0[v]);
                prim.animatedNrm[v] = world.transformVector(prim.nrm0[v]);
            }
            continue;
        }

        const auto& jm = skins[prim.skinIndex].jointMatrices;
        for (int v = 0; v < prim.numVertices; ++v) {
            Vec3 p = prim.pos0[v];
            Vec3 n = prim.nrm0[v];
            Vec3 outP{0,0,0}, outN{0,0,0};

            for (int k = 0; k < 4; ++k) {
                float w = prim.weights[v * 4 + k];
                if (w <= 0.0f) continue;

                uint32_t jointIdx = prim.joints[v * 4 + k];
                if (jointIdx >= jm.size()) continue;

                const Mat4& m = jm[jointIdx];
                outP += m.transformPoint(p) * w;
                outN += m.transformVector(n) * w;
            }
            prim.animatedPos[v] = outP;
            prim.animatedNrm[v] = outN;
        }
    }
}

// -----------------------------------------------------------------------------
// Passes de renderização (opaco, translúcido e silhueta)
// -----------------------------------------------------------------------------

// Passe 1: primitivas opacas, com iluminação ativa e escrita normal no z-buffer
void Model::drawOpaque() const {
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_NORMAL_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glEnable(GL_TEXTURE_2D);
    glColor3f(1.0f, 1.0f, 1.0f);

    glEnable(GL_LIGHTING);
    for (const auto& prim : primitives) {
        if (!prim.isFire) drawPrimitive(prim);
    }

    glDisableClientState(GL_VERTEX_ARRAY);
    glDisableClientState(GL_NORMAL_ARRAY);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glDisable(GL_TEXTURE_2D);
}

// Passe 2: efeitos de fogo sem iluminação, com blending aditivo e z-buffer travado
void Model::drawTranslucent() const {
    bool hasFire = std::any_of(primitives.begin(), primitives.end(),
                               [](const Primitive& p) { return p.isFire; });
    if (!hasFire) return;

    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_NORMAL_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glEnable(GL_TEXTURE_2D);

    glDisable(GL_LIGHTING);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);

    for (const auto& prim : primitives) {
        if (prim.isFire) {
            float alpha = (prim.isMask ? MASCARA_ALFA : FOGO_ALFA) + 0.08f * std::sin(elapsed * 18.0f);
            glColor4f(1.0f, 1.0f, 1.0f, alpha);
            drawPrimitive(prim);
        }
    }

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glEnable(GL_CULL_FACE);
    glColor3f(1.0f, 1.0f, 1.0f);

    glDisableClientState(GL_VERTEX_ARRAY);
    glDisableClientState(GL_NORMAL_ARRAY);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glDisable(GL_TEXTURE_2D);
}

// -----------------------------------------------------------------------------
// Utilitários de enquadramento e diagnóstico
// -----------------------------------------------------------------------------

bool Model::computeBounds(Vec3& outMin, Vec3& outMax) const {
    bool found = false;
    for (const auto& prim : primitives) {
        if (prim.isFire) continue;
        for (const Vec3& p : prim.animatedPos) {
            if (!found) {
                outMin = outMax = p;
                found = true;
                continue;
            }
            outMin.x = std::min(outMin.x, p.x); outMax.x = std::max(outMax.x, p.x);
            outMin.y = std::min(outMin.y, p.y); outMax.y = std::max(outMax.y, p.y);
            outMin.z = std::min(outMin.z, p.z); outMax.z = std::max(outMax.z, p.z);
        }
    }
    return found;
}

void Model::printSummary(const std::string& label) const {
    if (!data) return;
    size_t vertices = 0, fire = 0, textures = 0;
    for (const auto& p : primitives) {
        vertices += p.numVertices;
        if (p.isFire) ++fire;
    }
    for (GLuint t : textureIDs) {
        if (t != 0) ++textures;
    }
    std::cout << "[" << label << "] malhas: " << primitives.size()
              << " | vértices: " << vertices
              << " | skins: " << skeleton.getSkins().size()
              << " | animações: " << skeleton.animationCount()
              << " | texturas: " << textures << "/" << data->materials_count << " materiais"
              << " | partes de fogo: " << fire << "\n";
}

// -----------------------------------------------------------------------------
// Carregamento interno de texturas, malhas e submissão de primitivas
// -----------------------------------------------------------------------------

// Gera uma textura OpenGL 2D com mipmaps para cada material com base_color_texture
void Model::loadTextures() {
    textureIDs.resize(data->materials_count, 0);
    for (size_t i = 0; i < data->materials_count; ++i) {
        auto& tv = data->materials[i].pbr_metallic_roughness.base_color_texture;
        if (!tv.texture || !tv.texture->image || !tv.texture->image->buffer_view) continue;

        auto* img = tv.texture->image;
        int w, h, n;
        unsigned char* pixels = stbi_load_from_memory(
            reinterpret_cast<const unsigned char*>(cgltf_buffer_view_data(img->buffer_view)),
            static_cast<int>(img->buffer_view->size), &w, &h, &n, 4);

        if (!pixels) continue;

        GLint wrapS = GL_REPEAT, wrapT = GL_REPEAT;
        if (tv.texture->sampler) {
            if (tv.texture->sampler->wrap_s) wrapS = tv.texture->sampler->wrap_s;
            if (tv.texture->sampler->wrap_t) wrapT = tv.texture->sampler->wrap_t;
        }

        glGenTextures(1, &textureIDs[i]);
        glBindTexture(GL_TEXTURE_2D, textureIDs[i]);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrapS);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrapT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        gluBuild2DMipmaps(GL_TEXTURE_2D, GL_RGBA, w, h, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
        stbi_image_free(pixels);
    }
}

// Inicializa o esqueleto e extrai os buffers de vértices e índices de cada malha
void Model::loadMeshes() {
    skeleton.init(data);

    for (size_t i = 0; i < data->nodes_count; ++i) {
        const auto* node = &data->nodes[i];
        if (!node->mesh) continue;

        for (size_t j = 0; j < node->mesh->primitives_count; ++j) {
            const auto* p = &node->mesh->primitives[j];
            Primitive prim;

            prim.node = node;
            prim.skinIndex = node->skin ? static_cast<int>(node->skin - data->skins) : -1;
            prim.materialIndex = p->material ? static_cast<int>(p->material - data->materials) : 0;
            prim.isFire = (p->material && p->material->name && std::string(p->material->name).find("fire") != std::string::npos);
            prim.isMask = (prim.isFire && std::string(p->material->name).find("mask") != std::string::npos);

            const cgltf_accessor *aPos = nullptr, *aNrm = nullptr, *aUv = nullptr, *aJ = nullptr, *aW = nullptr;
            for (size_t k = 0; k < p->attributes_count; ++k) {
                const auto& attr = p->attributes[k];
                if (attr.index != 0) continue;
                if (attr.type == cgltf_attribute_type_position) aPos = attr.data;
                if (attr.type == cgltf_attribute_type_normal) aNrm = attr.data;
                if (attr.type == cgltf_attribute_type_texcoord) aUv = attr.data;
                if (attr.type == cgltf_attribute_type_joints) aJ = attr.data;
                if (attr.type == cgltf_attribute_type_weights) aW = attr.data;
            }

            if (!aPos) continue;

            prim.numVertices = static_cast<int>(aPos->count);
            prim.numIndices = p->indices ? static_cast<int>(p->indices->count) : 0;

            prim.pos0.resize(prim.numVertices);
            prim.nrm0.resize(prim.numVertices);
            prim.uv.resize(prim.numVertices);
            prim.weights.resize(prim.numVertices * 4, 0.0f);
            prim.joints.resize(prim.numVertices * 4, 0);

            prim.animatedPos.resize(prim.numVertices);
            prim.animatedNrm.resize(prim.numVertices);

            cgltf_accessor_unpack_floats(aPos, reinterpret_cast<float*>(prim.pos0.data()), prim.numVertices * 3);
            if (aNrm) cgltf_accessor_unpack_floats(aNrm, reinterpret_cast<float*>(prim.nrm0.data()), prim.numVertices * 3);
            if (aUv) cgltf_accessor_unpack_floats(aUv, reinterpret_cast<float*>(prim.uv.data()), prim.numVertices * 2);
            if (aW) cgltf_accessor_unpack_floats(aW, prim.weights.data(), prim.numVertices * 4);

            if (aJ) {
                for (int v = 0; v < prim.numVertices; ++v)
                    cgltf_accessor_read_uint(aJ, v, &prim.joints[v * 4], 4);
            }

            if (p->indices) {
                prim.indices.resize(prim.numIndices);
                cgltf_accessor_unpack_indices(p->indices, prim.indices.data(), sizeof(uint32_t), prim.numIndices);
            }

            primitives.push_back(std::move(prim));
        }
    }
}

// Emite a chamada de desenho indexada ou sequencial para uma primitiva
static void drawGeometry(const Primitive& prim) {
    glVertexPointer(3, GL_FLOAT, 0, prim.animatedPos.data());
    if (prim.numIndices > 0) {
        glDrawElements(GL_TRIANGLES, prim.numIndices, GL_UNSIGNED_INT, prim.indices.data());
    } else {
        glDrawArrays(GL_TRIANGLES, 0, prim.numVertices);
    }
}

void Model::drawSilhouette() const {
    glEnableClientState(GL_VERTEX_ARRAY);
    for (const auto& prim : primitives) {
        if (!prim.isFire && prim.numVertices > 0) drawGeometry(prim);
    }
    glDisableClientState(GL_VERTEX_ARRAY);
}

void Model::drawPrimitive(const Primitive& prim) const {
    if (prim.numVertices == 0) return;

    if (prim.materialIndex >= 0 && prim.materialIndex < static_cast<int>(textureIDs.size()) && textureIDs[prim.materialIndex] != 0) {
        const auto& tv = data->materials[prim.materialIndex].pbr_metallic_roughness.base_color_texture;
        glBindTexture(GL_TEXTURE_2D, textureIDs[prim.materialIndex]);

        // Aplica deslocamento e escala UV definidos pela extensão KHR_texture_transform
        glMatrixMode(GL_TEXTURE);
        glLoadIdentity();
        if (tv.has_transform) {
            glTranslatef(tv.transform.offset[0], tv.transform.offset[1], 0.0f);
            glScalef(tv.transform.scale[0], tv.transform.scale[1], 1.0f);
        }
        glMatrixMode(GL_MODELVIEW);
    } else {
        glBindTexture(GL_TEXTURE_2D, 0);
    }

    glNormalPointer(GL_FLOAT, 0, prim.animatedNrm.data());
    glTexCoordPointer(2, GL_FLOAT, 0, prim.uv.data());
    drawGeometry(prim);
}

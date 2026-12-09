/*
 * Model.hpp - Modelo 3D carregado de um arquivo glTF/GLB.
 *
 * Responsabilidades:
 *   - ler o .glb (cgltf) e criar as texturas OpenGL (stb_image);
 *   - guardar as malhas (Primitive) e fazer o skinning dos vértices na CPU;
 *   - desenhar o modelo (pipeline fixo do OpenGL 2.1: luzes, textura, blending).
 *
 * A animação (esqueleto, keyframes, matrizes das juntas) fica em Skeleton.
 *
 * O desenho é dividido em dois passes (prática 03), para que a cena inteira possa
 * desenhar TODOS os opacos antes de qualquer translúcido:
 *     model.update(tempo);
 *     model.drawOpaque();        // partes sólidas: luz + z-buffer normais
 *     model.drawTranslucent();   // fogo: blend aditivo, sem escrever no z-buffer
 */
#pragma once

#include <GL/glut.h>

#include <cstdint>
#include <string>
#include <vector>

#include "gfx/Skeleton.hpp"
#include "math/Math3D.hpp"

struct cgltf_data;
struct cgltf_node;

// Uma malha do modelo (um "primitive" do glTF).
struct Primitive {
    const cgltf_node* node{nullptr};   // nó que contém a malha (usado nas malhas sem skin)
    int skinIndex{-1};
    int materialIndex{0};
    bool isFire{false};   // material com "fire" no nome: desenhado com blending aditivo
    bool isMask{false};   // parte "mask" do efeito de fogo (mais transparente)
    int numVertices{0};
    int numIndices{0};

    // Dados originais (pose de bind)
    std::vector<Vec3> pos0, nrm0;
    std::vector<Vec2> uv;
    std::vector<float> weights;        // 4 pesos por vértice
    std::vector<uint32_t> joints;      // 4 juntas por vértice
    std::vector<uint32_t> indices;

    // Resultado do skinning (recalculado a cada quadro)
    std::vector<Vec3> animatedPos;
    std::vector<Vec3> animatedNrm;
};

class Model {
public:
    Model() = default;
    ~Model();

    // O Model é dono do cgltf_data e das texturas: não pode ser copiado.
    Model(const Model&) = delete;
    Model& operator=(const Model&) = delete;

    bool loadFile(const std::string& filename);

    // Cria texturas e malhas. Só pode ser chamado depois do glutCreateWindow.
    void initGLResources();

    // --- Animações (delegadas ao Skeleton) ---
    void listAnimations() const { skeleton.listAnimations(); }
    int findAnimationByName(const std::string& query) const { return skeleton.findAnimationByName(query); }
    bool selectAnimation(int idx);
    int getAnimationCount() const { return skeleton.animationCount(); }
    int getCurrentAnimationIndex() const { return skeleton.activeAnimation(); }
    float getDuration() const { return skeleton.getDuration(); }
    const char* getCurrentAnimName() const { return skeleton.getCurrentAnimName(); }

    // Avança a pose para o instante 'time' (segundos) e refaz o skinning.
    void update(float time);

    // Passe 1: partes opacas, com iluminação e z-buffer normais.
    void drawOpaque() const;
    void drawSilhouette() const;
    // Passe 2: partes translúcidas (fogo). Chamar depois dos opacos de toda a cena.
    void drawTranslucent() const;
    // Os dois passes em sequência (para quando só há um modelo na cena).
    void draw() const { drawOpaque(); drawTranslucent(); }

    // Caixa envolvente da pose atual, sem contar o fogo. false se não há vértices.
    bool computeBounds(Vec3& outMin, Vec3& outMax) const;

    // Resumo para validar o .glb (malhas, vértices, skins, animações, texturas).
    void printSummary(const std::string& label) const;

private:
    void loadTextures();
    void loadMeshes();
    void applySkinning();
    void drawPrimitive(const Primitive& prim) const;

    cgltf_data* data{nullptr};
    Skeleton skeleton;
    std::vector<Primitive> primitives;
    std::vector<GLuint> textureIDs;
    float elapsed{0.0f};   // tempo do último update (usado na oscilação do fogo)
};

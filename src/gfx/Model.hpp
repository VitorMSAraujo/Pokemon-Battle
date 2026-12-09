/*
 * Model.hpp - Carregador, deformador (skinning) e renderizador de modelos glTF/GLB.
 *
 * Responsabilidades:
 *   - analisar o arquivo .glb via cgltf e carregar texturas em memória via stb_image;
 *   - extrair malhas (Primitive), UVs, pesos e índices de juntas;
 *   - executar skinning linear na CPU a cada atualização de tempo;
 *   - renderizar o modelo no pipeline fixo do OpenGL em dois passes separados,
 *     permitindo desenhar todos os objetos opacos da cena antes dos translúcidos:
 *       1. drawOpaque()      : partes sólidas com iluminação e escrita no z-buffer;
 *       2. drawTranslucent() : efeitos de fogo com blending aditivo e z-buffer somente leitura.
 *
 * A interpolação hierárquica de keyframes é delegada à classe Skeleton.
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

// Representa uma submalha ("primitive" do glTF) com seu material e buffers de vértices.
struct Primitive {
    const cgltf_node* node{nullptr};   // nó proprietário (usado em malhas rígidas sem skin)
    int skinIndex{-1};                 // índice da skin associada (-1 se rígida)
    int materialIndex{0};              // índice do material no glTF
    bool isFire{false};                // true se o material contém "fire" (passe aditivo)
    bool isMask{false};                // true se o material contém "mask" (alfa reduzido)
    int numVertices{0};
    int numIndices{0};

    // Geometria original na pose de repouso (bind pose)
    std::vector<Vec3> pos0, nrm0;
    std::vector<Vec2> uv;
    std::vector<float> weights;        // até 4 pesos de influência por vértice
    std::vector<uint32_t> joints;      // até 4 índices de juntas por vértice
    std::vector<uint32_t> indices;

    // Geometria deformada após o skinning no quadro atual
    std::vector<Vec3> animatedPos;
    std::vector<Vec3> animatedNrm;
};

class Model {
public:
    Model() = default;
    ~Model();

    // Gerencia recursos exclusivos (cgltf_data e IDs de textura OpenGL); cópia proibida.
    Model(const Model&) = delete;
    Model& operator=(const Model&) = delete;

    // Lê e valida o arquivo .gltf/.glb em memória (pode ser chamado antes da janela GLUT).
    bool loadFile(const std::string& filename);

    // Cria as texturas OpenGL e extrai as malhas. Exige contexto OpenGL ativo.
    void initGLResources();

    // -------------------------------------------------------------------------
    // Controle de animações (delegado ao Skeleton)
    // -------------------------------------------------------------------------
    void listAnimations() const { skeleton.listAnimations(); }
    int findAnimationByName(const std::string& query) const { return skeleton.findAnimationByName(query); }
    bool selectAnimation(int idx);
    int getAnimationCount() const { return skeleton.animationCount(); }
    int getCurrentAnimationIndex() const { return skeleton.activeAnimation(); }
    float getDuration() const { return skeleton.getDuration(); }
    const char* getCurrentAnimName() const { return skeleton.getCurrentAnimName(); }

    // Avança a animação para o instante 'time' (segundos) e recalcula vértices e normais.
    void update(float time);

    // Passe 1: desenha primitivas opacas com iluminação e teste/escrita de profundidade.
    void drawOpaque() const;

    // Desenha apenas a geometria sólida sem materiais/texturas (usado para sombras projetadas).
    void drawSilhouette() const;

    // Passe 2: desenha primitivas translúcidas (fogo) com blending aditivo.
    void drawTranslucent() const;

    // Executa os dois passes em sequência (conveniência para modelos isolados).
    void draw() const { drawOpaque(); drawTranslucent(); }

    // Calcula a caixa envolvente (AABB) da pose atual ignorando partículas de fogo.
    bool computeBounds(Vec3& outMin, Vec3& outMax) const;

    // Exibe no console um diagnóstico das malhas, vértices, skins, animações e texturas.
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
    float elapsed{0.0f};   // tempo acumulado do último update (modula a cintilação do fogo)
};

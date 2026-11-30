/*
 * charizard.cpp - Visualizador glTF 2.0 (C++17 + OpenGL 2.1 + GLUT)
 *
 * Compilar:
 *   g++ -std=c++17 charizard.cpp -o charizard -lGL -lGLU -lglut -lm
 *
 * Executar:
 *   ./charizard            (toca a animação 0 por padrão)
 *   ./charizard 1          (toca a animação pelo índice)
 *   ./charizard idle       (toca animação buscando por nome)
 */

#include <GL/glut.h>
#include <iostream>
#include <vector>
#include <string>
#include <memory>
#include <algorithm>
#include <cmath>
#include <cctype>

#define CGLTF_IMPLEMENTATION
#include "cgltf.h"
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

// -----------------------------------------------------------------------------
// Configurações Globais
// -----------------------------------------------------------------------------
constexpr const char* ARQUIVO_MODELO = "pokemons/pikachu.glb"; 
constexpr int ANIMACAO_PADRAO = 0; // Índice inicial seguro
constexpr float FOGO_ALFA = 0.85f;
constexpr float MASCARA_ALFA = 0.25f;

// -----------------------------------------------------------------------------
// Matemática 3D
// -----------------------------------------------------------------------------
struct Vec2 { float x{0}, y{0}; };

struct Vec3 {
    float x{0}, y{0}, z{0};
    Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
    Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
    Vec3 operator*(float s) const { return {x * s, y * s, z * s}; }
    Vec3& operator+=(const Vec3& o) { x += o.x; y += o.y; z += o.z; return *this; }
};

struct Quat {
    float x{0}, y{0}, z{0}, w{1};
    float norm() const { return std::sqrt(x*x + y*y + z*z + w*w); }
    Quat normalized() const {
        float n = norm();
        return (n > 0.0f) ? Quat{x/n, y/n, z/n, w/n} : Quat{};
    }
    Quat operator*(float s) const { return {x*s, y*s, z*s, w*s}; }
    Quat operator+(const Quat& o) const { return {x+o.x, y+o.y, z+o.z, w+o.w}; }
};

struct Mat4 {
    float m[16]{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
    static Mat4 identity() { return Mat4(); }

    Mat4 operator*(const Mat4& o) const {
        Mat4 res;
        for (int c = 0; c < 4; ++c) {
            for (int r = 0; r < 4; ++r) {
                float sum = 0.0f;
                for (int k = 0; k < 4; ++k)
                    sum += m[k * 4 + r] * o.m[c * 4 + k];
                res.m[c * 4 + r] = sum;
            }
        }
        return res;
    }

    Vec3 transformPoint(const Vec3& p) const {
        return {
            m[0]*p.x + m[4]*p.y + m[8]*p.z  + m[12],
            m[1]*p.x + m[5]*p.y + m[9]*p.z  + m[13],
            m[2]*p.x + m[6]*p.y + m[10]*p.z + m[14]
        };
    }

    Vec3 transformVector(const Vec3& v) const {
        return {
            m[0]*v.x + m[4]*v.y + m[8]*v.z,
            m[1]*v.x + m[5]*v.y + m[9]*v.z,
            m[2]*v.x + m[6]*v.y + m[10]*v.z
        };
    }
};

inline Vec3 lerp(const Vec3& a, const Vec3& b, float t) { return a + (b - a) * t; }

inline Quat slerp(const Quat& a, Quat b, float t) {
    float dot = a.x*b.x + a.y*b.y + a.z*b.z + a.w*b.w;
    if (dot < 0.0f) { dot = -dot; b = {-b.x, -b.y, -b.z, -b.w}; }
    if (dot > 0.9995f) return (a * (1.0f - t) + b * t).normalized();
    
    float theta = std::acos(dot);
    float sinTheta = std::sin(theta);
    float wa = std::sin((1.0f - t) * theta) / sinTheta;
    float wb = std::sin(t * theta) / sinTheta;
    return (a * wa + b * wb).normalized();
}

// -----------------------------------------------------------------------------
// Componentes do Modelo
// -----------------------------------------------------------------------------
enum class ChannelType { Position, Rotation, Scale };

struct AnimationChannel {
    cgltf_node* node{nullptr};
    ChannelType type{ChannelType::Position};
    std::vector<float> times;
    std::vector<float> values;

    void sample(float t) const {
        if (times.empty() || !node) return;
        int numKeys = static_cast<int>(times.size());
        int comp = (type == ChannelType::Rotation) ? 4 : 3;

        int i0 = 0, i1 = 0;
        float factor = 0.0f;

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
};

struct Skin {
    int jointCount{0};
    std::vector<Mat4> inverseBindMatrices;
    std::vector<Mat4> jointMatrices;
};

struct Primitive {
    int skinIndex{-1};
    int materialIndex{0};
    bool isFire{false};
    bool isMask{false};
    int numVertices{0};
    int numIndices{0};

    std::vector<Vec3> pos0, nrm0;
    std::vector<Vec2> uv;
    std::vector<float> weights;
    std::vector<uint32_t> joints;
    std::vector<uint32_t> indices;

    std::vector<Vec3> animatedPos;
    std::vector<Vec3> animatedNrm;
};

// -----------------------------------------------------------------------------
// Classe Model
// -----------------------------------------------------------------------------
class Model {
private:
    cgltf_data* data{nullptr};
    std::vector<Skin> skins;
    std::vector<Primitive> primitives;
    std::vector<GLuint> textureIDs;
    std::vector<AnimationChannel> channels;

    float duration{0.0f};
    int activeAnimIndex{-1};

public:
    ~Model() {
        if (!textureIDs.empty()) glDeleteTextures(static_cast<GLsizei>(textureIDs.size()), textureIDs.data());
        if (data) cgltf_free(data);
    }

    bool loadFile(const std::string& filename) {
        cgltf_options options{};
        if (cgltf_parse_file(&options, filename.c_str(), &data) != cgltf_result_success ||
            cgltf_load_buffers(&options, data, filename.c_str()) != cgltf_result_success) {
            std::cerr << "Erro ao carregar o arquivo glTF/GLB: " << filename << std::endl;
            return false;
        }
        return true;
    }

    // Inicializa recursos OpenGL após o glutCreateWindow
    void initGLResources() {
        if (!data) return;
        loadTextures();
        loadMeshes();
    }

    void listAnimations() const {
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

    int findAnimationByName(const std::string& query) const {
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

    bool selectAnimation(int idx) {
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

            if (!c.times.empty() && c.times.back() > duration) {
                duration = c.times.back();
            }
        }

        std::cout << "\nAnimação selecionada [" << idx << "]: " 
                  << (anim.name ? anim.name : "Anônima")
                  << " (" << duration << "s) | " << primitives.size() << " malhas\n";
        return true;
    }

    float getDuration() const { return duration; }
    const char* getCurrentAnimName() const {
        if (data && activeAnimIndex >= 0 && activeAnimIndex < static_cast<int>(data->animations_count)) {
            return data->animations[activeAnimIndex].name ? data->animations[activeAnimIndex].name : "Sem Nome";
        }
        return "Nenhuma";
    }

    void updatePose(float currentTime) {
        if (duration > 0.0f) currentTime = std::fmod(currentTime, duration);

        for (const auto& channel : channels) channel.sample(currentTime);

        for (size_t i = 0; i < data->skins_count; ++i) {
            const auto& s = data->skins[i];
            for (int j = 0; j < skins[i].jointCount; ++j) {
                Mat4 worldTransform;
                cgltf_node_transform_world(s.joints[j], worldTransform.m);
                skins[i].jointMatrices[j] = worldTransform * skins[i].inverseBindMatrices[j];
            }
        }

        for (auto& prim : primitives) {
            if (prim.skinIndex < 0 || prim.skinIndex >= static_cast<int>(skins.size())) {
                prim.animatedPos = prim.pos0;
                prim.animatedNrm = prim.nrm0;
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

    void render(float time) {
        updatePose(time);

        glEnableClientState(GL_VERTEX_ARRAY);
        glEnableClientState(GL_NORMAL_ARRAY);
        glEnableClientState(GL_TEXTURE_COORD_ARRAY);
        glEnable(GL_TEXTURE_2D);
        glColor3f(1.0f, 1.0f, 1.0f);

        glEnable(GL_LIGHTING);
        for (const auto& prim : primitives) {
            if (!prim.isFire) drawPrimitive(prim);
        }

        glDisable(GL_LIGHTING);
        glDisable(GL_CULL_FACE);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glDepthMask(GL_FALSE);

        for (const auto& prim : primitives) {
            if (prim.isFire) {
                float alpha = (prim.isMask ? MASCARA_ALFA : FOGO_ALFA) + 0.08f * std::sin(time * 18.0f);
                glColor4f(1.0f, 1.0f, 1.0f, alpha);
                drawPrimitive(prim);
            }
        }

        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
        glEnable(GL_CULL_FACE);

        glDisableClientState(GL_VERTEX_ARRAY);
        glDisableClientState(GL_NORMAL_ARRAY);
        glDisableClientState(GL_TEXTURE_COORD_ARRAY);
        glDisable(GL_TEXTURE_2D);
    }

private:
    void loadTextures() {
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

    void loadMeshes() {
        skins.resize(data->skins_count);
        for (size_t i = 0; i < data->skins_count; ++i) {
            const auto& s = data->skins[i];
            skins[i].jointCount = static_cast<int>(s.joints_count);
            skins[i].inverseBindMatrices.resize(s.joints_count);
            skins[i].jointMatrices.resize(s.joints_count);

            if (s.inverse_bind_matrices) {
                cgltf_accessor_unpack_floats(s.inverse_bind_matrices, reinterpret_cast<float*>(skins[i].inverseBindMatrices.data()), s.joints_count * 16);
            } else {
                for (size_t j = 0; j < s.joints_count; ++j) skins[i].inverseBindMatrices[j] = Mat4::identity();
            }
        }

        for (size_t i = 0; i < data->nodes_count; ++i) {
            const auto* node = &data->nodes[i];
            if (!node->mesh) continue;

            for (size_t j = 0; j < node->mesh->primitives_count; ++j) {
                const auto* p = &node->mesh->primitives[j];
                Primitive prim;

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

    void drawPrimitive(const Primitive& prim) const {
        if (prim.numVertices == 0) return;

        if (prim.materialIndex >= 0 && prim.materialIndex < static_cast<int>(textureIDs.size()) && textureIDs[prim.materialIndex] != 0) {
            const auto& tv = data->materials[prim.materialIndex].pbr_metallic_roughness.base_color_texture;
            glBindTexture(GL_TEXTURE_2D, textureIDs[prim.materialIndex]);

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

        glVertexPointer(3, GL_FLOAT, 0, prim.animatedPos.data());
        glNormalPointer(GL_FLOAT, 0, prim.animatedNrm.data());
        glTexCoordPointer(2, GL_FLOAT, 0, prim.uv.data());

        if (prim.numIndices > 0) {
            glDrawElements(GL_TRIANGLES, prim.numIndices, GL_UNSIGNED_INT, prim.indices.data());
        } else {
            glDrawArrays(GL_TRIANGLES, 0, prim.numVertices);
        }
    }
};

// -----------------------------------------------------------------------------
// Estado Global e Callbacks
// -----------------------------------------------------------------------------
struct SceneState {
    Model model;
    float currentTime{0.0f};
    bool isPaused{false};
    int lastMs{0};

    float yaw{30.0f}, pitch{10.0f}, distance{7.0f};
    bool isDragging{false};
    int lastMouseX{0}, lastMouseY{0};
} g_Scene;

void drawGrid() {
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glColor3f(0.22f, 0.27f, 0.36f);
    glBegin(GL_LINES);
    for (int i = -8; i <= 8; ++i) {
        glVertex3f(i * 0.5f, 0.0f, -4.0f); glVertex3f(i * 0.5f, 0.0f, 4.0f);
        glVertex3f(-4.0f, 0.0f, i * 0.5f); glVertex3f(4.0f, 0.0f, i * 0.5f);
    }
    glEnd();
}

void displayCallback() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();

    float radPitch = g_Scene.pitch * 3.14159265f / 180.0f;
    float radYaw = g_Scene.yaw * 3.14159265f / 180.0f;

    gluLookAt(g_Scene.distance * std::cos(radPitch) * std::sin(radYaw),
              1.2f + g_Scene.distance * std::sin(radPitch),
              -0.4f + g_Scene.distance * std::cos(radPitch) * std::cos(radYaw),
              0.0f, 1.2f, -0.4f,
              0.0f, 1.0f, 0.0f);

    GLfloat light0Pos[] = {0.6f, 1.0f, 0.8f, 0.0f};
    GLfloat light0Diff[] = {1.0f, 0.96f, 0.90f, 1.0f};
    GLfloat light0Amb[]  = {0.30f, 0.30f, 0.36f, 1.0f};
    GLfloat light1Pos[] = {-0.8f, 0.3f, -0.6f, 0.0f};
    GLfloat light1Diff[] = {0.25f, 0.38f, 0.65f, 1.0f};

    glLightfv(GL_LIGHT0, GL_POSITION, light0Pos);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, light0Diff);
    glLightfv(GL_LIGHT0, GL_AMBIENT, light0Amb);
    glLightfv(GL_LIGHT1, GL_POSITION, light1Pos);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, light1Diff);

    drawGrid();
    g_Scene.model.render(g_Scene.currentTime);

    glutSwapBuffers();
}

void idleCallback() {
    int currentMs = glutGet(GLUT_ELAPSED_TIME);
    if (!g_Scene.isPaused) {
        g_Scene.currentTime += (currentMs - g_Scene.lastMs) / 1000.0f;
    }
    g_Scene.lastMs = currentMs;
    glutPostRedisplay();
}

void reshapeCallback(int w, int h) {
    if (h < 1) h = 1;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(40.0, static_cast<double>(w) / h, 0.1, 60.0);
    glMatrixMode(GL_MODELVIEW);
}

void mouseCallback(int button, int state, int x, int y) {
    if (button == GLUT_LEFT_BUTTON) {
        g_Scene.isDragging = (state == GLUT_DOWN);
        g_Scene.lastMouseX = x;
        g_Scene.lastMouseY = y;
    }
    if (state == GLUT_DOWN && button == 3) g_Scene.distance *= 0.92f;
    if (state == GLUT_DOWN && button == 4) g_Scene.distance *= 1.08f;
}

void motionCallback(int x, int y) {
    if (!g_Scene.isDragging) return;
    g_Scene.yaw -= (x - g_Scene.lastMouseX) * 0.4f;
    g_Scene.pitch += (y - g_Scene.lastMouseY) * 0.4f;
    g_Scene.pitch = std::clamp(g_Scene.pitch, -5.0f, 85.0f);
    g_Scene.lastMouseX = x;
    g_Scene.lastMouseY = y;
}

void keyboardCallback(unsigned char key, int, int) {
    switch (key) {
        case ' ': g_Scene.isPaused = !g_Scene.isPaused; break;
        case 'r': g_Scene.currentTime = 0.0f; break;
        case '+': case '=': g_Scene.distance *= 0.92f; break;
        case '-': case '_': g_Scene.distance *= 1.08f; break;
        case 27: std::exit(0);
    }
}

void initGL() {
    GLfloat white[] = {1.0f, 1.0f, 1.0f, 1.0f};
    GLfloat specular[] = {0.25f, 0.25f, 0.25f, 1.0f};

    glClearColor(0.07f, 0.09f, 0.14f, 1.0f);
    glShadeModel(GL_SMOOTH);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glEnable(GL_NORMALIZE);
    glEnable(GL_LIGHT0);
    glEnable(GL_LIGHT1);
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, white);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 20.0f);
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
}

// -----------------------------------------------------------------------------
// Main
// -----------------------------------------------------------------------------
int main(int argc, char** argv) {
    // 1. Ler o arquivo glTF/GLB para a memória
    if (!g_Scene.model.loadFile(ARQUIVO_MODELO)) {
        return 1;
    }

    // 2. Inicializar GLUT e Contexto OpenGL PRIMEIRO
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(900, 700);
    glutInitWindowPosition(100, 100);
    glutCreateWindow("Visualizador glTF C++ - Pokémon");

    initGL();

    // 3. Inicializar recursos da GPU (texturas e VBOs) SOMENTE APÓS a criação da janela
    g_Scene.model.initGLResources();

    // 4. Selecionar animação com segurança
    g_Scene.model.listAnimations();

    int selectedAnim = ANIMACAO_PADRAO;
    if (argc > 1) {
        std::string arg = argv[1];
        if (std::all_of(arg.begin(), arg.end(), ::isdigit)) {
            selectedAnim = std::stoi(arg);
        } else {
            int foundIdx = g_Scene.model.findAnimationByName(arg);
            if (foundIdx != -1) selectedAnim = foundIdx;
        }
    }

    if (!g_Scene.model.selectAnimation(selectedAnim)) {
        std::cout << "Animação " << selectedAnim << " fora do intervalo. Tentando animação 0...\n";
        if (!g_Scene.model.selectAnimation(0)) {
            std::cout << "Nenhuma animação disponível no arquivo.\n";
        }
    }

    std::string title = std::string("Visualizador glTF C++ - ") + g_Scene.model.getCurrentAnimName();
    glutSetWindowTitle(title.c_str());

    // 5. Loops GLUT
    glutDisplayFunc(displayCallback);
    glutReshapeFunc(reshapeCallback);
    glutKeyboardFunc(keyboardCallback);
    glutMouseFunc(mouseCallback);
    glutMotionFunc(motionCallback);
    glutIdleFunc(idleCallback);

    glutMainLoop();
    return 0;
}
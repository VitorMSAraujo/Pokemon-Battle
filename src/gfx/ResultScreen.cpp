#include "gfx/ResultScreen.hpp"

#include <GL/glut.h>
#include <algorithm>
#include <iostream>
#include <string>
#include <utility>

namespace {

// Desenha um texto centralizado na tela
void centeredText(int width, float y, const std::string& text,
                  void* font, float r, float g, float b) {

    int pixels = 0;

    for (unsigned char c : text)
        pixels += glutBitmapWidth(font, c);

    glColor3f(r, g, b);

    glRasterPos2f(
        std::max(4.0f, (width - pixels) * 0.5f),
        y
    );

    for (unsigned char c : text)
        glutBitmapCharacter(font, c);
}

// Configura a projecao ortografica para a interface
void pixelProjection(int width, int height) {

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    glOrtho(0, width, 0, height, -1, 1);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

// Desenha um retangulo
void rect(float left, float bottom, float right, float top) {

    glBegin(GL_QUADS);

        glVertex2f(left, bottom);
        glVertex2f(right, bottom);
        glVertex2f(right, top);
        glVertex2f(left, top);

    glEnd();
}

} // namespace


// Carrega o professor de acordo com o resultado
void ResultScreen::show(bool playerWon) {

    // Evita carregar o modelo novamente a cada quadro
    if (active && won == playerWon) return;

    reset();

    active = true;
    won = playerWon;

    // Seleciona o modelo correspondente
    const char* path = won
        ? "assets/models/trainers/davi_dancing.glb"
        : "assets/models/trainers/davi_defeated.glb";

    const char* animation = won
        ? "Victory"
        : "Defeat";

    auto model = std::make_unique<Model>();

    if (!model->loadFile(path)) {

        std::cerr << "Tela final: nao foi possivel carregar "
                  << path << '\n';

        return;
    }

    model->initGLResources();

    // Seleciona a animacao
    int idx = model->findAnimationByName(animation);

    if (idx < 0) idx = 0;

    if (!model->selectAnimation(idx)) {
        std::cerr << "Tela final: modelo sem animacao valida.\n";
    }

    // Calcula o enquadramento considerando varias poses
    Vec3 low{}, high{};

    bool found = false;

    constexpr int samples = 48;

    for (int i = 0; i < samples; ++i) {

        model->update(model->getDuration() * i / samples);

        Vec3 a{}, b{};

        if (!model->computeBounds(a, b)) continue;

        if (!found) {

            low = a;
            high = b;

            found = true;

        } else {

            low.x = std::min(low.x, a.x);
            low.y = std::min(low.y, a.y);
            low.z = std::min(low.z, a.z);

            high.x = std::max(high.x, b.x);
            high.y = std::max(high.y, b.y);
            high.z = std::max(high.z, b.z);
        }
    }

    if (found) {

        center = (low + high) * 0.5f;
        extent = high - low;
    }

    // Reinicia a animacao
    model->update(0.0f);

    model->printSummary("Professor Davi");

    trainer = std::move(model);
}


// Atualiza a animacao do professor
void ResultScreen::update(float dt) {

    if (!active || !trainer) return;

    time += dt;

    trainer->update(time);
}


// Renderiza a tela final
void ResultScreen::draw(const Lighting& lighting) const {

    const int width = std::max(
        1, glutGet(GLUT_WINDOW_WIDTH)
    );

    const int height = std::max(
        1, glutGet(GLUT_WINDOW_HEIGHT)
    );

    const float aspect =
        static_cast<float>(width) / height;

    // Salva os estados do OpenGL
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glPushClientAttrib(GL_CLIENT_VERTEX_ARRAY_BIT);

    // Salva as matrizes
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();

    glMatrixMode(GL_TEXTURE);
    glPushMatrix();
    glLoadIdentity();

    glMatrixMode(GL_MODELVIEW);

    glViewport(0, 0, width, height);

    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_FOG);
    glDisable(GL_ALPHA_TEST);

    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);

    glDepthMask(GL_TRUE);

    glClearColor(0.025f, 0.035f, 0.07f, 1.0f);

    glClear(GL_COLOR_BUFFER_BIT |
            GL_DEPTH_BUFFER_BIT);


    // ========================================
    // 1. FUNDO DA TELA
    // ========================================

    pixelProjection(width, height);

    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);

    glDepthMask(GL_FALSE);

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    glShadeModel(GL_SMOOTH);

    // Fundo com gradiente de cores
    glBegin(GL_QUADS);

        glColor3f(0.025f, 0.035f, 0.07f);

        glVertex2f(0, 0);
        glVertex2f(width, 0);

        if (won) {
            glColor3f(0.06f, 0.23f, 0.20f);
        } else {
            glColor3f(0.29f, 0.065f, 0.11f);
        }

        glVertex2f(width, height);
        glVertex2f(0, height);

    glEnd();


    // ========================================
    // 2. PROFESSOR DAVI EM 3D
    // ========================================

    if (trainer) {

        // Projecao independente da arena
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();

        glOrtho(
            -aspect, aspect,
            -1, 1,
            0.1, 100
        );

        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();

        // Camera fixa
        gluLookAt(
            0, 0, 8,
            0, 0, 0,
            0, 1, 0
        );

        // Configuracoes de visibilidade
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LESS);
        glDepthMask(GL_TRUE);

        glEnable(GL_NORMALIZE);
        glDisable(GL_CULL_FACE);

        glTexEnvi(
            GL_TEXTURE_ENV,
            GL_TEXTURE_ENV_MODE,
            GL_MODULATE
        );

        glLightModeli(
            GL_LIGHT_MODEL_TWO_SIDE,
            GL_TRUE
        );

        // Desativa as luzes adicionais da arena
        GLint maxLights = 0;

        glGetIntegerv(GL_MAX_LIGHTS, &maxLights);

        for (GLint i = 2; i < maxLights; ++i) {
            glDisable(GL_LIGHT0 + i);
        }

        // Utiliza as luzes principais
        glEnable(GL_LIGHTING);
        glEnable(GL_LIGHT0);
        glEnable(GL_LIGHT1);

        lighting.apply();

        // Configuracao do material
        const GLfloat white[] = {
            1, 1, 1, 1
        };

        const GLfloat spec[] = {
            0.12f, 0.12f, 0.12f, 1
        };

        const GLfloat zero[] = {
            0, 0, 0, 1
        };

        glMaterialfv(
            GL_FRONT_AND_BACK,
            GL_AMBIENT_AND_DIFFUSE,
            white
        );

        glMaterialfv(
            GL_FRONT_AND_BACK,
            GL_SPECULAR,
            spec
        );

        glMaterialfv(
            GL_FRONT_AND_BACK,
            GL_EMISSION,
            zero
        );

        glMaterialf(
            GL_FRONT_AND_BACK,
            GL_SHININESS,
            16.0f
        );

        // Calcula a escala para caber na tela
        float scale = std::min(
            1.28f / std::max(extent.y, 0.01f),
            1.68f * aspect / std::max(extent.x, 0.01f)
        );

        scale = std::min(
            scale,
            5.0f / std::max(extent.z, 0.01f)
        );

        // Renderiza o personagem
        glPushMatrix();

            glScalef(scale, scale, scale);

            glTranslatef(
                -center.x,
                -center.y,
                -center.z
            );

            trainer->drawOpaque();
            trainer->drawTranslucent();

        glPopMatrix();
    }


    // ========================================
    // 3. INTERFACE DA TELA FINAL
    // ========================================

    pixelProjection(width, height);

    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);

    glDepthMask(GL_FALSE);

    // Paineis superior e inferior
    glColor3f(0.025f, 0.035f, 0.065f);

    rect(0, height * 0.82f, width, height);

    rect(0, 0, width, height * 0.15f);

    // Cor das bordas
    if (won) {
        glColor3f(0.25f, 0.95f, 0.60f);
    } else {
        glColor3f(1.0f, 0.40f, 0.42f);
    }

    rect(
        0,
        height * 0.82f,
        width,
        height * 0.82f + 3
    );

    rect(
        0,
        height * 0.15f,
        width,
        height * 0.15f + 3
    );

    // Titulo do resultado
    centeredText(
        width,
        height * 0.92f,
        won ? "VITORIA!" : "DERROTA!",
        GLUT_BITMAP_TIMES_ROMAN_24,
        won ? 0.25f : 1.0f,
        won ? 0.95f : 0.4f,
        won ? 0.60f : 0.42f
    );

    // Mensagem de acordo com o resultado
    centeredText(
        width,
        height * 0.085f,
        won
            ? "Parabens, treinador!"
            : "Vai precisar estudar mais um pouco!",
        GLUT_BITMAP_HELVETICA_18,
        1, 1, 1
    );

    // Controles
    centeredText(
        width,
        height * 0.025f,
        "R - Reiniciar   |   ESC - Sair",
        GLUT_BITMAP_HELVETICA_12,
        0.75f, 0.8f, 0.88f
    );

    // Restaura as matrizes
    glMatrixMode(GL_TEXTURE);
    glPopMatrix();

    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();

    glMatrixMode(GL_PROJECTION);
    glPopMatrix();

    // Restaura os estados do OpenGL
    glPopClientAttrib();
    glPopAttrib();
}


// Reinicia a tela final
void ResultScreen::reset() {

    trainer.reset();

    active = false;

    time = 0.0f;

    center = {0, 0, 0};

    extent = {1, 2, 1};
}
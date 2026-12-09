/*
 * ResultScreen.cpp - Implementação da tela final 3D de Vitória ou Derrota.
 *
 * Responsabilidades:
 *   - carregar o arquivo .glb do treinador e amostrar 48 poses da animação para
 *     determinar a caixa envolvente máxima (evitando cortes durante movimentos);
 *   - isolar completamente matrizes e atributos do OpenGL (glPushAttrib / glPushClientAttrib);
 *   - compor três camadas em sequência: gradiente de fundo, modelo 3D iluminado
 *     em projeção ortográfica e faixas informativas de interface.
 */
#include "gfx/ResultScreen.hpp"

#include <GL/glut.h>
#include <algorithm>
#include <iostream>
#include <string>
#include <utility>

namespace {

// -----------------------------------------------------------------------------
// Utilitários locais de desenho 2D
// -----------------------------------------------------------------------------

// Desenha uma linha de texto bitmap centralizada horizontalmente na janela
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

// Configura projeção ortográfica em coordenadas de pixels para elementos 2D
void pixelProjection(int width, int height) {

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    glOrtho(0, width, 0, height, -1, 1);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

// Desenha um quadrilátero preenchido definido por suas bordas
void rect(float left, float bottom, float right, float top) {

    glBegin(GL_QUADS);

        glVertex2f(left, bottom);
        glVertex2f(right, bottom);
        glVertex2f(right, top);
        glVertex2f(left, top);

    glEnd();
}

} // namespace

// -----------------------------------------------------------------------------
// Carregamento e enquadramento do modelo do treinador
// -----------------------------------------------------------------------------

// Carrega o modelo 3D do professor correspondente ao desfecho da batalha
void ResultScreen::show(bool playerWon) {

    // Evita recarregar o modelo caso a tela já esteja exibindo o mesmo resultado
    if (active && won == playerWon) return;

    reset();

    active = true;
    won = playerWon;

    // Seleciona o arquivo .glb e o nome da animação conforme vitória ou derrota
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

    // Seleciona a animação correspondente (ou a primeira disponível como fallback)
    int idx = model->findAnimationByName(animation);

    if (idx < 0) idx = 0;

    if (!model->selectAnimation(idx)) {
        std::cerr << "Tela final: modelo sem animacao valida.\n";
    }

    // Amostra 48 instantes do ciclo para obter a caixa envolvente máxima da animação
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

    // Reposiciona a animação no quadro inicial
    model->update(0.0f);

    model->printSummary("Professor Davi");

    trainer = std::move(model);
}

// -----------------------------------------------------------------------------
// Atualização temporal e renderização em camadas
// -----------------------------------------------------------------------------

// Avança a animação esquelética do professor
void ResultScreen::update(float dt) {

    if (!active || !trainer) return;

    time += dt;

    trainer->update(time);
}


// Renderiza a tela final completa (fundo + modelo 3D + faixas de texto)
void ResultScreen::draw(const Lighting& lighting) const {

    const int width = std::max(
        1, glutGet(GLUT_WINDOW_WIDTH)
    );

    const int height = std::max(
        1, glutGet(GLUT_WINDOW_HEIGHT)
    );

    const float aspect =
        static_cast<float>(width) / height;

    // Preserva todos os estados e pilhas de matrizes do OpenGL da cena principal
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glPushClientAttrib(GL_CLIENT_VERTEX_ARRAY_BIT);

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


    // =========================================================================
    // 1. FUNDO GRADIENTE 2D
    // =========================================================================

    pixelProjection(width, height);

    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);

    glDepthMask(GL_FALSE);

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    glShadeModel(GL_SMOOTH);

    // Gradiente vertical temático (verde-esmeralda na vitória, carmim na derrota)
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


    // =========================================================================
    // 2. MODELO 3D DO PROFESSOR DAVI
    // =========================================================================

    if (trainer) {

        // Projeção ortográfica independente da câmera orbital da arena
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();

        glOrtho(
            -aspect, aspect,
            -1, 1,
            0.1, 100
        );

        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();

        // Câmera frontal fixa apontando para a origem
        gluLookAt(
            0, 0, 8,
            0, 0, 0,
            0, 1, 0
        );

        // Configurações de profundidade, normais e sombreamento bifacial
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

        // Desliga as luzes auxiliares da arena (holofote e luzes roxas do piso)
        GLint maxLights = 0;

        glGetIntegerv(GL_MAX_LIGHTS, &maxLights);

        for (GLint i = 2; i < maxLights; ++i) {
            glDisable(GL_LIGHT0 + i);
        }

        // Mantém apenas a luz principal e a contraluz
        glEnable(GL_LIGHTING);
        glEnable(GL_LIGHT0);
        glEnable(GL_LIGHT1);

        lighting.apply();

        // Configuração de material neutro para não distorcer as texturas do modelo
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

        // Calcula fator de escala uniforme para ajustar o modelo à área útil da tela
        float scale = std::min(
            1.28f / std::max(extent.y, 0.01f),
            1.68f * aspect / std::max(extent.x, 0.01f)
        );

        scale = std::min(
            scale,
            5.0f / std::max(extent.z, 0.01f)
        );

        // Centraliza o personagem na origem e executa os passes opaco e translúcido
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


    // =========================================================================
    // 3. INTERFACE 2D E MENSAGENS DE ENCERRAMENTO
    // =========================================================================

    pixelProjection(width, height);

    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);

    glDepthMask(GL_FALSE);

    // Faixas escuras superior e inferior para contraste tipográfico
    glColor3f(0.025f, 0.035f, 0.065f);

    rect(0, height * 0.82f, width, height);

    rect(0, 0, width, height * 0.15f);

    // Filetes horizontais coloridos delimitando as faixas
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

    // Título principal do desfecho
    centeredText(
        width,
        height * 0.92f,
        won ? "VITORIA!" : "DERROTA!",
        GLUT_BITMAP_TIMES_ROMAN_24,
        won ? 0.25f : 1.0f,
        won ? 0.95f : 0.4f,
        won ? 0.60f : 0.42f
    );

    // Subtítulo motivacional conforme o resultado
    centeredText(
        width,
        height * 0.085f,
        won
            ? "Parabens, treinador!"
            : "Vai precisar estudar mais um pouco!",
        GLUT_BITMAP_HELVETICA_18,
        1, 1, 1
    );

    // Dica de atalhos de teclado no rodapé
    centeredText(
        width,
        height * 0.025f,
        "R - Reiniciar   |   ESC - Sair",
        GLUT_BITMAP_HELVETICA_12,
        0.75f, 0.8f, 0.88f
    );

    // Restaura as matrizes e os atributos OpenGL anteriores
    glMatrixMode(GL_TEXTURE);
    glPopMatrix();

    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();

    glMatrixMode(GL_PROJECTION);
    glPopMatrix();

    glPopClientAttrib();
    glPopAttrib();
}


// Reinicia o estado da tela final e libera o modelo carregado
void ResultScreen::reset() {

    trainer.reset();

    active = false;

    time = 0.0f;

    center = {0, 0, 0};

    extent = {1, 2, 1};
}

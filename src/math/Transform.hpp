/*
 * Transform.hpp - Transformação espacial (posição, rotação e escala) no OpenGL.
 *
 * Responsabilidades:
 *   - agrupar translação, ângulos de Euler (em graus) e escala de um objeto 3D;
 *   - empilhar as matrizes correspondentes na matriz atual do OpenGL via apply().
 *
 * Uso recomendado (sempre isolado por glPushMatrix / glPopMatrix):
 *     glPushMatrix();
 *         transform.apply();
 *         desenhaObjeto();
 *     glPopMatrix();
 *
 * Ordem de composição: como o OpenGL pós-multiplica cada transformação à direita,
 * a última chamada atua primeiro sobre os vértices, resultando na matriz composta
 * M = T * Ry * Rx * Rz * S (escala -> rotação yaw/pitch/roll -> translação).
 */
#pragma once

#include <GL/glut.h>

#include "math/Math3D.hpp"

// Encapsula os componentes TRS (Translation, Rotation, Scale) de uma entidade na cena.
struct Transform {
    Vec3 position{0.0f, 0.0f, 0.0f};
    Vec3 rotation{0.0f, 0.0f, 0.0f};   // ângulos em graus: x = pitch, y = yaw, z = roll
    Vec3 scale{1.0f, 1.0f, 1.0f};

    // Aplica translação, rotações nos eixos Y-X-Z e escala na matriz ativa do OpenGL.
    void apply() const {
        glTranslatef(position.x, position.y, position.z);
        glRotatef(rotation.y, 0.0f, 1.0f, 0.0f);
        glRotatef(rotation.x, 1.0f, 0.0f, 0.0f);
        glRotatef(rotation.z, 0.0f, 0.0f, 1.0f);
        glScalef(scale.x, scale.y, scale.z);
    }
};

/*
 * Transform.hpp - Posição, rotação e escala de um objeto no mundo (prática 02).
 *
 * apply() empilha as três transformações na matriz atual do OpenGL.
 * Use sempre entre glPushMatrix() e glPopMatrix():
 *
 *     glPushMatrix();
 *         transform.apply();
 *         desenhaObjeto();
 *     glPopMatrix();
 *
 * Atenção à ordem: o OpenGL multiplica as matrizes pela direita, então a última
 * chamada age primeiro nos vértices. O resultado é M = T * Ry * Rx * Rz * S:
 * o objeto é escalado, depois rotacionado e por fim levado para a posição.
 */
#pragma once

#include <GL/glut.h>

#include "math/Math3D.hpp"

struct Transform {
    Vec3 position{0.0f, 0.0f, 0.0f};
    Vec3 rotation{0.0f, 0.0f, 0.0f};   // graus: x = pitch, y = yaw, z = roll
    Vec3 scale{1.0f, 1.0f, 1.0f};

    void apply() const {
        glTranslatef(position.x, position.y, position.z);
        glRotatef(rotation.y, 0.0f, 1.0f, 0.0f);
        glRotatef(rotation.x, 1.0f, 0.0f, 0.0f);
        glRotatef(rotation.z, 0.0f, 0.0f, 1.0f);
        glScalef(scale.x, scale.y, scale.z);
    }
};

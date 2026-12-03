#include "game/Arena.hpp"

#include <GL/glut.h>

// Grade de linhas no plano y = 0 (x e z de -4 a 4, espaçadas de 0,5)
void Arena::draw() const {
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

#include "gfx/Lighting.hpp"

#include <GL/glut.h>

void Lighting::init() {
    GLfloat white[] = {1.0f, 1.0f, 1.0f, 1.0f};
    GLfloat specular[] = {0.25f, 0.25f, 0.25f, 1.0f};

    glShadeModel(GL_SMOOTH);
    glEnable(GL_NORMALIZE);   // normais continuam unitárias mesmo com escala/skinning
    glEnable(GL_LIGHT0);
    glEnable(GL_LIGHT1);

    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, white);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 20.0f);
}

void Lighting::apply() const {
    // Luz 0: direcional (w = 0), branca quente, é a luz principal
    GLfloat light0Pos[] = {0.6f, 1.0f, 0.8f, 0.0f};
    GLfloat light0Diff[] = {1.0f, 0.96f, 0.90f, 1.0f};
    GLfloat light0Amb[]  = {0.30f, 0.30f, 0.36f, 1.0f};

    // Luz 1: direcional azulada, de contraluz
    GLfloat light1Pos[] = {-0.8f, 0.3f, -0.6f, 0.0f};
    GLfloat light1Diff[] = {0.25f, 0.38f, 0.65f, 1.0f};

    glLightfv(GL_LIGHT0, GL_POSITION, light0Pos);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, light0Diff);
    glLightfv(GL_LIGHT0, GL_AMBIENT, light0Amb);
    glLightfv(GL_LIGHT1, GL_POSITION, light1Pos);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, light1Diff);
}

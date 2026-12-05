#include "gfx/Lighting.hpp"

#include <GL/glut.h>

void Lighting::init() {
		const GLfloat sceneAmbient[] = {0.05f, 0.05f, 0.05f, 1.0f};
		glLightModelfv(GL_LIGHT_MODEL_AMBIENT, sceneAmbient);

    GLfloat white[] = {1.0f, 1.0f, 1.0f, 1.0f};
    GLfloat specular[] = {0.25f, 0.25f, 0.25f, 1.0f};

    glShadeModel(GL_SMOOTH);
    glEnable(GL_NORMALIZE);   // normais continuam unitárias mesmo com escala/skinning
    glEnable(GL_LIGHT0);
    glEnable(GL_LIGHT1);

    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, white);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 20.0f);

		const GLfloat purple[] = {0.5f, 0.11f, 0.8f, 1.0f};
		const GLfloat noAmbient[] = {0.0f, 0.0f, 0.0f, 1.0f};

		for (GLenum light = GL_LIGHT4; light <= GL_LIGHT7; ++light) {
				glEnable(light);
				glLightfv(light, GL_DIFFUSE, purple);
				glLightfv(light, GL_AMBIENT, noAmbient);

				glLightf(light, GL_SPOT_CUTOFF, 85.0f);
				glLightf(light, GL_SPOT_EXPONENT, 0.0f);
				glLightf(light, GL_LINEAR_ATTENUATION, 0.002f);
				glLightf(light, GL_QUADRATIC_ATTENUATION, 0.0008f);
				glLightf(light, GL_CONSTANT_ATTENUATION, 0.7f); 
		}
}

void Lighting::apply() const {
    // Luz 0: direcional (w = 0), branca quente, é a luz principal
    GLfloat light0Pos[] = {0.6f, 1.0f, 0.8f, 0.0f};
const GLfloat light0Diff[] = {0.32f, 0.30f, 0.28f, 1.0f};
const GLfloat light0Amb[]  = {0.1f, 0.1f, 0.1f, 1.0f};

    // GLfloat light0Diff[] = {1.0f, 0.96f, 0.90f, 1.0f};
    // GLfloat light0Amb[]  = {0.30f, 0.30f, 0.36f, 1.0f};

    // Luz 1: direcional azulada, de contraluz
    GLfloat light1Pos[] = {-0.8f, 0.3f, -0.6f, 0.0f};
const GLfloat light1Diff[] = {0.08f, 0.12f, 0.20f, 1.0f};

    // GLfloat light1Diff[] = {0.25f, 0.38f, 0.65f, 1.0f};
	
    glLightfv(GL_LIGHT0, GL_POSITION, light0Pos);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, light0Diff);
    glLightfv(GL_LIGHT0, GL_AMBIENT, light0Amb);
    glLightfv(GL_LIGHT1, GL_POSITION, light1Pos);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, light1Diff);

    // Luz 1: direcional azulada, de contraluz
		const GLfloat positions[4][4] = {
				{-2.5f, -0.5f, -2.5f, 1.0f},
				{-2.5f, -0.5f,  2.5f, 1.0f},
				{ 2.5f, -0.5f, -2.5f, 1.0f},
				{ 2.5f, -0.5f,  2.5f, 1.0f},
		};

		const GLfloat up[] = {0.0f, 1.0f, 0.0f};

		for (int i = 0; i < 4; ++i) {
				const GLenum light = GL_LIGHT4 + i;
				glLightfv(light, GL_POSITION, positions[i]);
				glLightfv(light, GL_SPOT_DIRECTION, up);
		}
}

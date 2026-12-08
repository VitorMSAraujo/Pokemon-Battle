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

		// Spotlight no turno do pokemon.
		GLfloat spotlightColor[] = {1.0f, 0.95f, 0.82f, 1.0f};
		GLfloat spotlightAmbient[] = {0.0f, 0.0f, 0.0f, 1.0f};

		glDisable(GL_LIGHT2);
		glLightfv(GL_LIGHT2, GL_DIFFUSE, spotlightColor);
		glLightfv(GL_LIGHT2, GL_AMBIENT, spotlightAmbient);
		glLightf(GL_LIGHT2, GL_SPOT_CUTOFF, 9.0f);
		glLightf(GL_LIGHT2, GL_SPOT_EXPONENT, 12.0f);
		glLightf(GL_LIGHT2, GL_CONSTANT_ATTENUATION, 0.705f);

		// Luz roxa emitida pelo piso da arena.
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
		GLfloat light0Diff[] = {0.32f, 0.30f, 0.28f, 1.0f};
		GLfloat light0Amb[]  = {0.2f, 0.2f, 0.2f, 1.0f};

    // Luz 1: direcional azulada, de contraluz
    GLfloat light1Pos[] = {-0.8f, 0.3f, -0.6f, 0.0f};
		GLfloat light1Diff[] = {0.08f, 0.12f, 0.20f, 1.0f};
	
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

void Lighting::applyTurnSpotlight(float x, float y, float z, bool enabled) const 
{
    if (!enabled) {
        glDisable(GL_LIGHT2);
        return;
    }

		constexpr GLfloat sourceY = 10.0f;

		const GLfloat position[] = {0.0f, sourceY, 0.0f, 1.0f};
		const GLfloat direction[] = {x, y - sourceY, z};

    glLightfv(GL_LIGHT2, GL_POSITION, position);
    glLightfv(GL_LIGHT2, GL_SPOT_DIRECTION, direction);
    glEnable(GL_LIGHT2);
}

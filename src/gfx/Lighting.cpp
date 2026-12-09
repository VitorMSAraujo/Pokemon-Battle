/*
 * Lighting.cpp - Implementação do sistema de iluminação de múltiplos pontos.
 *
 * Fontes configuradas:
 *   - GL_LIGHT0        : luz direcional principal quente;
 *   - GL_LIGHT1        : luz direcional fria de contraluz (rim light);
 *   - GL_LIGHT2        : holofote (spotlight) focado no Pokémon ativo durante o turno;
 *   - GL_LIGHT4..LIGHT7: quatro luzes pontuais roxas emanando do piso da arena.
 */
#include "gfx/Lighting.hpp"

#include <GL/glut.h>

// -----------------------------------------------------------------------------
// Inicialização dos parâmetros globais de iluminação e materiais
// -----------------------------------------------------------------------------

void Lighting::init() {
		// Luz ambiente global baixa para preservar contraste entre luz e sombra
		const GLfloat sceneAmbient[] = {0.05f, 0.05f, 0.05f, 1.0f};
		glLightModelfv(GL_LIGHT_MODEL_AMBIENT, sceneAmbient);

    GLfloat white[] = {1.0f, 1.0f, 1.0f, 1.0f};
    GLfloat specular[] = {0.25f, 0.25f, 0.25f, 1.0f};

    glShadeModel(GL_SMOOTH);
    glEnable(GL_NORMALIZE);   // mantém vetores normais unitários após escalas e skinning
    glEnable(GL_LIGHT0);
    glEnable(GL_LIGHT1);

    // Propriedades padrão de refletância aplicadas às malhas texturizadas
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, white);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 20.0f);

		// Configuração do holofote (spotlight) de destaque do turno do Pokémon
		GLfloat spotlightColor[] = {1.0f, 0.95f, 0.82f, 1.0f};
		GLfloat spotlightAmbient[] = {0.0f, 0.0f, 0.0f, 1.0f};

		glDisable(GL_LIGHT2);
		glLightfv(GL_LIGHT2, GL_DIFFUSE, spotlightColor);
		glLightfv(GL_LIGHT2, GL_AMBIENT, spotlightAmbient);
		glLightf(GL_LIGHT2, GL_SPOT_CUTOFF, 9.0f);
		glLightf(GL_LIGHT2, GL_SPOT_EXPONENT, 12.0f);
		glLightf(GL_LIGHT2, GL_CONSTANT_ATTENUATION, 0.705f);

		// Luzes roxas emitidas a partir dos quatro quadrantes do piso da arena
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

// -----------------------------------------------------------------------------
// Aplicação das luzes no espaço da câmera (chamar após Camera::apply)
// -----------------------------------------------------------------------------

void Lighting::apply() const {
    // Luz 0: direcional (w = 0), branca quente, fonte principal da cena
		GLfloat light0Diff[] = {0.32f, 0.30f, 0.28f, 1.0f};
		GLfloat light0Amb[]  = {0.2f, 0.2f, 0.2f, 1.0f};

    // Luz 1: direcional azulada, posicionada em contraluz para destacar silhuetas
    GLfloat light1Pos[] = {-0.8f, 0.3f, -0.6f, 0.0f};
		GLfloat light1Diff[] = {0.08f, 0.12f, 0.20f, 1.0f};
	
    glLightfv(GL_LIGHT0, GL_POSITION, sunDirection);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, light0Diff);
    glLightfv(GL_LIGHT0, GL_AMBIENT, light0Amb);
    glLightfv(GL_LIGHT1, GL_POSITION, light1Pos);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, light1Diff);

    // Luzes 4 a 7: fontes posicionais (w = 1) sob o piso apontando para cima (+Y)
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

// -----------------------------------------------------------------------------
// Holofote dinâmico de destaque do turno
// -----------------------------------------------------------------------------

void Lighting::applyTurnSpotlight(float x, float y, float z, bool enabled) const 
{
    if (!enabled) {
        glDisable(GL_LIGHT2);
        return;
    }

		// Origem suspensa no centro superior e direção apontando para o alvo (x, y, z)
		const GLfloat position[] = {0.0f, spotlightHeight, 0.0f, 1.0f};
		const GLfloat direction[] = {x, y - spotlightHeight, z};

    glLightfv(GL_LIGHT2, GL_POSITION, position);
    glLightfv(GL_LIGHT2, GL_SPOT_DIRECTION, direction);
    glEnable(GL_LIGHT2);
}

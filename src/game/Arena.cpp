#include "game/Arena.hpp"
#include "stb_image.h"

#include <GL/glut.h>
#include <GL/glu.h>

#include <memory>
#include <cmath>
#include <iostream>

constexpr GLdouble floorRadius = 8.0f;
constexpr GLint floorSlices = 64;

constexpr float fullCircle = 6.2831853f;
constexpr int grandstandRows = 5;
constexpr int grandstandSegments = 64;
constexpr float grandStandRadius = 0.4f + floorRadius;
constexpr float grandstandRowDepth = 0.8f;
constexpr float grandstandRowHeight = 0.35f;

constexpr float gridSpacing = 0.8f;

constexpr float gridLightBaseY = 0.01f;
constexpr float gridLightTopY = 0.85f;
constexpr int gridLightLineCount = static_cast<int>(floorRadius / gridSpacing);

void Arena::draw() const 
{
    static const std::unique_ptr<GLUquadric, decltype(&gluDeleteQuadric)> // Reutiliza o quadric entre quadros e o libera ao sair.
        disk(gluNewQuadric(), &gluDeleteQuadric);

    if (!disk) return;

    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
    glDisable(GL_LIGHTING);
    glColor3f(0.26f, 0.32f, 0.38f);

		glEnable(GL_TEXTURE_2D);
		glBindTexture(GL_TEXTURE_2D, textureId);
		glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
		glColor3f(1.0f, 1.0f, 1.0f);

		// ------------ PISO --------------
		gluQuadricTexture(disk.get(), GL_TRUE);

		glMatrixMode(GL_TEXTURE);
		glPushMatrix();
		glLoadIdentity();
		const GLfloat repeats = static_cast<GLfloat>(2.0 * floorRadius / gridSpacing);
		// O centro do disco tem UV (0.5, 0.5) e coincide com duas linhas da grade.
		glTranslatef(-repeats * 0.5f, -repeats * 0.5f, 0.0f);
		glScalef(repeats, repeats, 1.0f);

		glMatrixMode(GL_MODELVIEW);
		glPushMatrix();
		glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
		gluDisk(disk.get(), 0.0, floorRadius, floorSlices, 1);
		glPopMatrix();

		glMatrixMode(GL_TEXTURE);
		glPopMatrix();
		glMatrixMode(GL_MODELVIEW);

		if (emblemTextureId != 0) {
				glPushAttrib(GL_ENABLE_BIT | GL_TEXTURE_BIT |
										 GL_POLYGON_BIT | GL_CURRENT_BIT);

				glEnable(GL_TEXTURE_2D);
				glBindTexture(GL_TEXTURE_2D, emblemTextureId);
				glColor3f(1.0f, 1.0f, 1.0f);

				// Dá prioridade ao emblema no teste de profundidade.
				glEnable(GL_POLYGON_OFFSET_FILL);
				glPolygonOffset(-1.0f, -1.0f);

				glMatrixMode(GL_TEXTURE);
				glPushMatrix();
				glLoadIdentity();  // Uma cópia da imagem no disco inteiro.

				glMatrixMode(GL_MODELVIEW);
				glPushMatrix();
				glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
				gluDisk(disk.get(), 0.0, floorRadius / 3.0, floorSlices, 1);
				glPopMatrix();

				glMatrixMode(GL_TEXTURE);
				glPopMatrix();
				glMatrixMode(GL_MODELVIEW);

				glPopAttrib();
		}

		// ------------ ARQUIBANCADA --------------
		for (int row = 0; row < grandstandRows; ++row) 
		{
				const float innerRadius = grandStandRadius + row * grandstandRowDepth;
				const float outerRadius = innerRadius + grandstandRowDepth;
				const float bottom = row * grandstandRowHeight;
				const float top = bottom + grandstandRowHeight;

				// Superfície do assento, voltada para cima.
				glColor3f(0.34f, 0.39f, 0.46f);
				glBegin(GL_QUAD_STRIP);
				glNormal3f(0.0f, 1.0f, 0.0f);

				for (int segment = 0; segment <= grandstandSegments; ++segment) 
				{
						const float angle = fullCircle * (segment % grandstandSegments) / grandstandSegments;
						const float x = std::cos(angle);
						const float z = std::sin(angle);

						glVertex3f(outerRadius * x, top, outerRadius * z);
        		glVertex3f(innerRadius * x, top, innerRadius * z);
				}
				glEnd();

				// Frente do degrau, voltada para o centro da arena.
				glColor3f(0.21f, 0.25f, 0.31f);
				glBegin(GL_QUAD_STRIP);

				for (int segment = 0; segment <= grandstandSegments; ++segment) 
				{
						const float angle = fullCircle * (segment % grandstandSegments) / grandstandSegments;
						const float x = std::cos(angle);
						const float z = std::sin(angle);

						glNormal3f(-x, 0.0f, -z);
						glVertex3f(innerRadius * x, top, innerRadius * z);
						glVertex3f(innerRadius * x, bottom, innerRadius * z);
				}
				glEnd();
		}
    glPopAttrib();
}

void Arena::drawLightGrid() const {

    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT |
                 GL_DEPTH_BUFFER_BIT | GL_CURRENT_BIT | GL_LIGHTING_BIT);

    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_CULL_FACE);         // A faixa aparece dos dois lados.
    glShadeModel(GL_SMOOTH);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);

    glBegin(GL_QUADS);

    for (int i = -gridLightLineCount; i <= gridLightLineCount; ++i) 
		{
        const float offset = i * gridSpacing;
        if (std::abs(offset) >= floorRadius) continue;

        // Limite da linha na borda circular do piso.
        const float extent = std::sqrt(floorRadius * floorRadius - offset * offset);

        // Faixa paralela ao eixo X.
        glColor4f(0.65f, 0.15f, 1.0f, 0.2f);
        glVertex3f(-extent, gridLightBaseY, offset);
        glVertex3f( extent, gridLightBaseY, offset);
        glColor4f(0.65f, 0.15f, 1.0f, 0.0f);
        glVertex3f( extent, gridLightTopY, offset);
        glVertex3f(-extent, gridLightTopY, offset);

        // Faixa paralela ao eixo Z.
        glColor4f(0.65f, 0.15f, 1.0f, 0.2f);
        glVertex3f(offset, gridLightBaseY, -extent);
        glVertex3f(offset, gridLightBaseY,  extent);
        glColor4f(0.65f, 0.15f, 1.0f, 0.0f);
        glVertex3f(offset, gridLightTopY,  extent);
        glVertex3f(offset, gridLightTopY, -extent);
    }

    glEnd();
    glPopAttrib();
}

void Arena::init() 
{
		const char* path = "assets/textures/piso.png";
		int width = 0;
		int height = 0;

		unsigned char* pixels = stbi_load(path, &width, &height, nullptr, STBI_rgb);
		if (!pixels) {
				std::cerr << "Erro ao carregar " << path << ": "
									<< stbi_failure_reason() << '\n';
				return;
		}

    glGenTextures(1, &textureId);
    glBindTexture(GL_TEXTURE_2D, textureId);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    gluBuild2DMipmaps(GL_TEXTURE_2D, GL_RGB, width, height,
                      GL_RGB, GL_UNSIGNED_BYTE, pixels);

		stbi_image_free(pixels);
		glBindTexture(GL_TEXTURE_2D, 0);

		int emblemWidth = 0;
		int emblemHeight = 0;
		unsigned char* emblemPixels = stbi_load(
				"assets/textures/emblema.png",
				&emblemWidth, &emblemHeight, nullptr, STBI_rgb
		);

		if (!emblemPixels) {
				std::cerr << "Erro ao carregar o emblema: " << stbi_failure_reason() << '\n';
				return;
		}

		glGenTextures(1, &emblemTextureId);
		glBindTexture(GL_TEXTURE_2D, emblemTextureId);

		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		gluBuild2DMipmaps(GL_TEXTURE_2D, GL_RGB, emblemWidth, emblemHeight,
											GL_RGB, GL_UNSIGNED_BYTE, emblemPixels);

		stbi_image_free(emblemPixels);
		glBindTexture(GL_TEXTURE_2D, 0);
}

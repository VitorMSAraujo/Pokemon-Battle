#include "game/Arena.hpp"
#include "gfx/Lighting.hpp"
#include "stb_image.h"

#include <GL/glut.h>
#include <GL/glu.h>

#include <memory>
#include <cmath>
#include <iostream>

// Dimensões e parâmetros geométricos da arena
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

constexpr float emblemRadius = floorRadius / 3.0;

// -----------------------------------------------------------------------------
// Desenho principal da arena: piso, emblema central e arquibancada
// -----------------------------------------------------------------------------
void Arena::draw() const 
{
    static const std::unique_ptr<GLUquadric, decltype(&gluDeleteQuadric)> // Reutiliza o quadric entre quadros e o libera ao sair.
        disk(gluNewQuadric(), &gluDeleteQuadric);

    if (!disk) return;

		// ------------ PISO --------------
		glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
		glDisable(GL_LIGHTING);

		// Ativa mapeamento de textura 2D modulada pela iluminação (prática 05)
		glEnable(GL_TEXTURE_2D);
		glBindTexture(GL_TEXTURE_2D, floorTextureId);
		glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
		glColor3f(1.0f, 1.0f, 1.0f);

		// Habilita coordenadas de textura e normais suaves na quádrica (prática 04 e 05)
		gluQuadricTexture(disk.get(), GL_TRUE);
		gluQuadricNormals(disk.get(), GLU_SMOOTH);

		// Escala a matriz de textura para repetir o ladrilho ao longo do piso (prática 05)
		glMatrixMode(GL_TEXTURE);
		glPushMatrix();
		glLoadIdentity();

		const GLfloat repeats = static_cast<GLfloat>(2.0 * floorRadius / gridSpacing);
		glTranslatef(-repeats * 0.5f, -repeats * 0.5f, 0.0f);
		glScalef(repeats, repeats, 1.0f);

		// Rotaciona -90 graus em X para deitar o disco no plano XZ (prática 02)
		glMatrixMode(GL_MODELVIEW);
		glPushMatrix();
		glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);

		glPushAttrib(GL_LIGHTING_BIT);
		glEnable(GL_LIGHTING);
		glShadeModel(GL_SMOOTH); // Sombreamento suave de Gouraud (prática 04)
		// Marca no stencil a superfície que pode receber sombra planar (prática 03).
		glPushAttrib(GL_STENCIL_BUFFER_BIT);
		glEnable(GL_STENCIL_TEST);
		glStencilFunc(GL_ALWAYS, 1, 1);
		glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
		gluDisk(disk.get(), 0.0, floorRadius, 128, 48);
		glPopAttrib();
		glPopAttrib();

		glPopMatrix();

		glMatrixMode(GL_TEXTURE);
		glPopMatrix();
		glMatrixMode(GL_MODELVIEW);

		// ------------ EMBLEMA --------------
		glPushAttrib(GL_ENABLE_BIT | GL_TEXTURE_BIT | GL_POLYGON_BIT |
								 GL_CURRENT_BIT | GL_LIGHTING_BIT);

		glEnable(GL_LIGHTING);
		glShadeModel(GL_SMOOTH);
		glEnable(GL_TEXTURE_2D);
		glBindTexture(GL_TEXTURE_2D, emblemTextureId);
		glColor3f(1.0f, 1.0f, 1.0f);


		// Evita a disputa de profundidade (z-fighting) entre o emblema e o piso (prática 03).
		glEnable(GL_POLYGON_OFFSET_FILL);
		glPolygonOffset(-1.0f, -1.0f);

		glMatrixMode(GL_TEXTURE);
		glPushMatrix();
		glLoadIdentity(); // Uma cópia da imagem no emblema inteiro.

		glMatrixMode(GL_MODELVIEW);
		glPushMatrix();
		glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
		gluDisk(disk.get(), 0.0, emblemRadius, 128, 24);
		glPopMatrix();

		glMatrixMode(GL_TEXTURE);
		glPopMatrix();
		glMatrixMode(GL_MODELVIEW);

		glPopAttrib();

		// ------------ ARQUIBANCADA --------------
		// Constrói degraus circulares em GL_QUAD_STRIP com normais (prática 04) e UVs (prática 05)
		// glDisable(GL_TEXTURE_2D);
		glEnable(GL_TEXTURE_2D);
		glBindTexture(GL_TEXTURE_2D, grandstandTextureId);
		glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
		
		for (int row = 0; row < grandstandRows; ++row) 
		{
				const float innerRadius = grandStandRadius + row * grandstandRowDepth;
				const float outerRadius = innerRadius + grandstandRowDepth;
				const float bottom = row * grandstandRowHeight;
				const float top = bottom + grandstandRowHeight;

				// Superfície do assento, voltada para cima (normal +Y).
				glColor3f(0.223529f, 0.137255f, 0.286275f);
				glBegin(GL_QUAD_STRIP);
				glNormal3f(0.0f, 1.0f, 0.0f);

				for (int segment = 0; segment <= grandstandSegments; ++segment) 
				{
						const float angle = fullCircle * (segment % grandstandSegments) / grandstandSegments;
						const float x = std::cos(angle);
						const float z = std::sin(angle);
						const float u = 24.0f * segment / grandstandSegments;

						glTexCoord2f(u, 1.0f);
						glVertex3f(outerRadius * x, top, outerRadius * z);

						glTexCoord2f(u, 0.0f);
						glVertex3f(innerRadius * x, top, innerRadius * z);
				}
				glEnd();

				// Frente do degrau, voltada para o centro da arena (normal radial interna).
				glColor3f(0.176471f, 0.094118f, 0.239216f);
				glBegin(GL_QUAD_STRIP);

				for (int segment = 0; segment <= grandstandSegments; ++segment) 
				{
						const float angle = fullCircle * (segment % grandstandSegments) / grandstandSegments;
						const float x = std::cos(angle);
						const float z = std::sin(angle);
						const float u = 24.0f * segment / grandstandSegments;

						glNormal3f(-x, 0.0f, -z);

						glTexCoord2f(u, 1.0f);
						glVertex3f(innerRadius * x, top, innerRadius * z);

						glTexCoord2f(u, 0.0f);
						glVertex3f(innerRadius * x, bottom, innerRadius * z);
				}
				glEnd();

		}

		// Parede externa da arquibancada (normal radial externa).
		const float wallOuterRadius = grandStandRadius + grandstandRows * grandstandRowDepth;
		const float wallHeight = grandstandRows * grandstandRowHeight;
		const float arenaBaseY = -0.4f;

		glBegin(GL_QUAD_STRIP);

		for (int segment = 0; segment <= grandstandSegments; ++segment) {
				const float angle = fullCircle * (segment % grandstandSegments) / grandstandSegments;
				const float x = std::cos(angle);
				const float z = std::sin(angle);

				glNormal3f(x, 0.0f, z);
				glVertex3f(wallOuterRadius * x, arenaBaseY, wallOuterRadius * z);
				glVertex3f(wallOuterRadius * x, wallHeight, wallOuterRadius * z);
		}
		glEnd();

		// Base inferior da arena fechada com disco quádrico (prática 02).
		glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);

		glPushMatrix();
		glTranslatef(0.0f, arenaBaseY, 0.0f);
		glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
		gluDisk(disk.get(), 0.0, wallOuterRadius, grandstandSegments, 1);
		glPopMatrix();

		glPopAttrib();

    glPopAttrib();
}

// -----------------------------------------------------------------------------
// Grade luminosa translúcida sobre o piso (blend aditivo sem escrita no Z-Buffer - prática 03)
// -----------------------------------------------------------------------------
void Arena::drawLightGrid() const 
{
    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT |
                 GL_DEPTH_BUFFER_BIT | GL_CURRENT_BIT | GL_LIGHTING_BIT);

    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_CULL_FACE);         // A faixa aparece dos dois lados.
    glShadeModel(GL_SMOOTH);         // Interpola o alpha de 0.2 na base até 0.0 no topo (prática 04).

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);           // Não oculta objetos translúcidos desenhados depois (prática 03).

    glBegin(GL_QUADS);

    for (int i = -gridLightLineCount; i <= gridLightLineCount; ++i) 
		{
        const float offset = i * gridSpacing;
        if (std::abs(offset) >= floorRadius) continue;

        // Limite da linha na borda circular do piso (x^2 + z^2 = R^2).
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

// -----------------------------------------------------------------------------
// Cúpula celeste (Skydome): esfera texturizada vista pelo lado de dentro (prática 05)
// -----------------------------------------------------------------------------
void Arena::drawSky() const {
    if (skyTextureId == 0) return;

    static const std::unique_ptr<GLUquadric, decltype(&gluDeleteQuadric)>
        sphere(gluNewQuadric(), &gluDeleteQuadric);

    if (!sphere) return;

    // Orienta as normais/faces para o interior da esfera (prática 05)
    gluQuadricOrientation(sphere.get(), GLU_INSIDE);
    gluQuadricTexture(sphere.get(), GL_TRUE);

    glPushAttrib(GL_ENABLE_BIT | GL_DEPTH_BUFFER_BIT |
                 GL_TEXTURE_BIT | GL_CURRENT_BIT);

    glDisable(GL_LIGHTING);
    glDisable(GL_BLEND);
    glDisable(GL_DEPTH_TEST);        // O céu fica sempre ao fundo, sem testar profundidade (prática 03)
    glDepthMask(GL_FALSE);

    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, skyTextureId);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE); // Cor pura da textura (prática 05)

    glMatrixMode(GL_TEXTURE);
    glPushMatrix();
    glLoadIdentity();

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f); // Alinha o eixo polar da esfera com +Y (prática 02).
    gluSphere(sphere.get(), 50.0, 64, 32);
    glPopMatrix();

    glMatrixMode(GL_TEXTURE);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);

    glPopAttrib();
}

// -----------------------------------------------------------------------------
// Feixe cônico translúcido do holofote sobre o Pokémon ativo (prática 03 e 04)
// -----------------------------------------------------------------------------
void Arena::drawTurnSpotlightBeam(float x, float y, float z) const {
    constexpr int segments = 48;
    constexpr float cutoff = 9.0f;      // Mesmo ângulo de abertura GL_SPOT_CUTOFF da luz (prática 04).
    constexpr float radians = 3.14159265f / 180.0f;

    const float topY = Lighting::spotlightHeight;
    const float baseY = y + 0.02f;
    const float radius = (topY - baseY) * std::tan(cutoff * radians);

    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT |
                 GL_DEPTH_BUFFER_BIT | GL_CURRENT_BIT | GL_LIGHTING_BIT);

    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_CULL_FACE);
    glShadeModel(GL_SMOOTH);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);

    // Desenha um cone de luz partindo do topo (0, topY, 0) até o círculo no chão (x, baseY, z)
    glBegin(GL_TRIANGLE_FAN);
    glColor4f(1.0f, 1.0f, 1.0f, 0.12f);
		glVertex3f(0.0f, topY, 0.0f);

    glColor4f(1.0f, 1.0f, 1.0f, 0.02f);
    for (int i = 0; i <= segments; ++i) {
        const float angle = 2.0f * 3.14159265f * i / segments;
        glVertex3f(x + radius * std::cos(angle), baseY,
                   z + radius * std::sin(angle));
    }
    glEnd();

    glPopAttrib();
}

// -----------------------------------------------------------------------------
// Carregamento das texturas da arena com stb_image e mipmaps (prática 05)
// -----------------------------------------------------------------------------
void Arena::init() 
{
		// ------------- FLOOR TEXTURE -------------
		const char* path = "assets/textures/piso.png";
		int floorWidth = 0;
		int floorHeight = 0;

		unsigned char* floorPixels = stbi_load(path, &floorWidth, &floorHeight, nullptr, STBI_rgb);
		if (!floorPixels) {
				std::cerr << "Erro ao carregar " << path << ": "
									<< stbi_failure_reason() << '\n';
				return;
		}

    glGenTextures(1, &floorTextureId);
    glBindTexture(GL_TEXTURE_2D, floorTextureId);

    // Repetição em S e T com filtragem trilinear via mipmaps (prática 05)
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    gluBuild2DMipmaps(GL_TEXTURE_2D, GL_RGB, floorWidth, floorHeight,
                      GL_RGB, GL_UNSIGNED_BYTE, floorPixels);

		stbi_image_free(floorPixels);
		glBindTexture(GL_TEXTURE_2D, 0);

		// ------------- EMBLEM TEXTURE -------------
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

		// Grampeamento nas bordas (GL_CLAMP_TO_EDGE) para não repetir o emblema (prática 05)
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		gluBuild2DMipmaps(GL_TEXTURE_2D, GL_RGB, emblemWidth, emblemHeight,
											GL_RGB, GL_UNSIGNED_BYTE, emblemPixels);

		stbi_image_free(emblemPixels);
		glBindTexture(GL_TEXTURE_2D, 0);

		// ------------- SKY TEXTURE -------------
		int skyWidth = 0;
		int skyHeight = 0;
		unsigned char* skyPixels = stbi_load(
				"assets/textures/ceu.png",
				&skyWidth, &skyHeight, nullptr, STBI_rgb
		);

		if (!skyPixels) {
				std::cerr << "Erro ao carregar o emblema: " << stbi_failure_reason() << '\n';
				return;
		}

		glGenTextures(1, &skyTextureId);
		glBindTexture(GL_TEXTURE_2D, skyTextureId);

		// Repetição horizontal (S) e grampeamento vertical nos polos (T) (prática 05)
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		gluBuild2DMipmaps(GL_TEXTURE_2D, GL_RGB, skyWidth, skyHeight,
											GL_RGB, GL_UNSIGNED_BYTE, skyPixels);

		stbi_image_free(skyPixels);
		glBindTexture(GL_TEXTURE_2D, 0);

		// ------------- GRANDSTAND TEXTURE -------------
		int grandstandWidth = 0;
		int grandstandHeight = 0;
		unsigned char* grandstandPixels = stbi_load(
			"assets/textures/concreto.jpg", 
			&grandstandWidth, &grandstandHeight, nullptr, STBI_rgb
		);

		if (!grandstandPixels) {
				std::cerr << "Erro ao carregar " << "assets/textures/concreto.png" << ": "
									<< stbi_failure_reason() << '\n';
				return;
		}

    glGenTextures(1, &grandstandTextureId);
    glBindTexture(GL_TEXTURE_2D, grandstandTextureId);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    gluBuild2DMipmaps(GL_TEXTURE_2D, GL_RGB, grandstandWidth, grandstandHeight,
                      GL_RGB, GL_UNSIGNED_BYTE, grandstandPixels);

		stbi_image_free(grandstandPixels);
		glBindTexture(GL_TEXTURE_2D, 0);
}

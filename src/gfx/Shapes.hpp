/*
 * Shapes.hpp - Interface de primitivas geométricas texturizadas.
 *
 * Responsabilidades:
 *   - encapsular o desenho de superfícies quádricas (gluQuadric) e toroidais com
 *     geração automática de normais e coordenadas UV (gluQuadricTexture), utilizadas
 *     na composição da arena e dos efeitos visuais de golpe.
 */
#pragma once

namespace Shapes {

// Desenha uma esfera centrada na origem com raio e subdivisões especificados.
void sphere(float radius, int slices, int stacks);

// Desenha um disco anular no plano XY entre innerRadius e outerRadius.
void disk(float innerRadius, float outerRadius, int slices);

// Desenha um cilindro (ou tronco de cone) alinhado ao eixo Z com altura height.
void cylinder(float baseRadius, float topRadius, float height, int slices);

// Desenha um toroide (anel) com raio de seção tubeRadius e raio maior ringRadius.
void ring(float tubeRadius, float ringRadius, int sides, int rings);

}  // namespace Shapes

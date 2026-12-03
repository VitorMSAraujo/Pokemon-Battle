/*
 * Shapes.hpp - CONTRATO das formas texturizadas (Fase 3, Integrante A).
 *
 * Funções que desenham primitivas com gluQuadric, já com coordenadas de textura
 * ligadas (gluQuadricTexture), para a arena e os efeitos. Implementação em Shapes.cpp.
 */
#pragma once

namespace Shapes {

void sphere(float radius, int slices, int stacks);
void disk(float innerRadius, float outerRadius, int slices);
void cylinder(float baseRadius, float topRadius, float height, int slices);
void ring(float tubeRadius, float ringRadius, int sides, int rings);   // toroide

}  // namespace Shapes

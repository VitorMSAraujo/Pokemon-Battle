/*
 * Effect.hpp - Contrato (interface abstrata) de um efeito visual de ataque.
 *
 * Cada ataque segue um ciclo de vida normalizado (carga -> voo -> impacto)
 * e é desenhado em dois passes para respeitar o Z-Buffer e a transparência:
 * primeiro as partes opacas, depois as translúcidas (prática 03).
 */
#pragma once

#include "math/Math3D.hpp"

class Effect {
public:
    virtual ~Effect() = default;

    // Inicia o efeito definindo as posições de partida (atacante) e destino (alvo)
    virtual void start(const Vec3& origin, const Vec3& target) = 0;

    // Avança o estado interno e as animações do efeito em dt segundos
    virtual void update(float dt) = 0;

    // Passe 1: partes opacas com iluminação e escrita normal no Z-Buffer (prática 03)
    virtual void drawOpaque() const = 0;

    // Passe 2: partes translúcidas com blend ativado e sem escrever profundidade (prática 03)
    virtual void drawTranslucent() const = 0;

    // Retorna true quando o efeito terminou e pode ser removido
    virtual bool finished() const = 0;

    // Retorna true UMA única vez no instante exato do impacto (para a Battle aplicar o dano)
    virtual bool impact() = 0;
};
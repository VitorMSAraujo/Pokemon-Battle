/*
 * Effect.hpp - CONTRATO de um efeito visual de ataque (Fase 4, Integrante B).
 *
 * Cada ataque é um Effect independente. O efeito corre por um tempo normalizado
 * (carga -> voo -> impacto) e é desenhado em dois passes: primeiro os opacos,
 * depois os translúcidos (prática 03).
 *
 * Só a interface está definida; as classes concretas (ShadowBall, Flamethrower...)
 * ficam em arquivos próprios desta pasta.
 */
#pragma once

#include "math/Math3D.hpp"

class Effect {
public:
    virtual ~Effect() = default;

    // Inicia o efeito: de onde sai (origem) e para onde vai (alvo).
    virtual void start(const Vec3& origin, const Vec3& target) = 0;

    // Avança o efeito em dt segundos.
    virtual void update(float dt) = 0;

    // Partes opacas (luz e z-buffer normais) e translúcidas (blend, sem escrever profundidade).
    virtual void drawOpaque() const = 0;
    virtual void drawTranslucent() const = 0;

    // true quando o efeito terminou e pode ser removido.
    virtual bool finished() const = 0;

    // true UMA vez, no instante exato do impacto (a Battle aplica o dano nesse momento).
    virtual bool impact() = 0;
};

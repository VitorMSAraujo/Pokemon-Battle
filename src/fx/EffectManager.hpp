/*
 * EffectManager.hpp - CONTRATO do gerenciador de efeitos (Fase 4, Integrante B).
 *
 * Guarda os efeitos ativos, atualiza todos e desenha em dois passes.
 * Implementação (EffectManager.cpp) na Fase 4.
 */
#pragma once

#include <memory>
#include <vector>

#include "fx/Effect.hpp"

class EffectManager {
public:
    void add(std::unique_ptr<Effect> effect);
    void update(float dt);          // atualiza e remove os que terminaram
    void drawOpaque() const;        // passe 1
    void drawTranslucent() const;   // passe 2 (ordenado do mais distante ao mais próximo)
    bool busy() const;              // há algum efeito em andamento?
    bool pollImpact();              // true se algum efeito atingiu o impacto neste quadro

private:
    std::vector<std::unique_ptr<Effect>> effects;
};

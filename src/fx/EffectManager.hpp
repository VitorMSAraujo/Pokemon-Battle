/*
 * EffectManager.hpp - Contrato do gerenciador de efeitos visuais ativos.
 *
 * Armazena os efeitos em andamento, atualiza todos a cada quadro e coordena
 * a renderização em dois passes (opacos primeiro, translúcidos depois) (prática 03).
 */
#pragma once

#include <memory>
#include <vector>

#include "fx/Effect.hpp"

class EffectManager {
public:
    void add(std::unique_ptr<Effect> effect); // Adiciona um novo efeito à lista ativa
    void update(float dt);                    // Atualiza e remove os efeitos que já terminaram
    void drawOpaque() const;                  // Passe 1: desenha todos os componentes opacos (prática 03)
    void drawTranslucent() const;             // Passe 2: desenha todos os componentes translúcidos (prática 03)
    bool busy() const;                        // Retorna true se houver algum efeito em andamento
    bool pollImpact();                        // Retorna true se algum efeito atingiu o impacto neste quadro

private:
    std::vector<std::unique_ptr<Effect>> effects; // Lista polimórfica dos efeitos ativos
};
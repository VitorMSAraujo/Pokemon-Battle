/*
 * Lighting.hpp - Configuração da iluminação fixa do OpenGL na cena 3D.
 *
 * Responsabilidades:
 *   - inicializar parâmetros globais de sombreamento, materiais padrão e fontes de luz
 *     (luz principal GL_LIGHT0, contraluz GL_LIGHT1, holofote de turno GL_LIGHT2 e
 *     luzes ambientais roxas do piso GL_LIGHT4..GL_LIGHT7);
 *   - reaplicar posição e direção das luzes a cada quadro APÓS a câmera (gluLookAt),
 *     pois o OpenGL transforma coordenadas de luz pela matriz MODELVIEW vigente.
 *
 * Observação: a ativação/desativação de GL_LIGHTING é gerenciada por cada objeto
 * renderizado (Model, Arena, Hud, ResultScreen).
 */
#pragma once

class Lighting {
public:
    // Altura fixa do holofote suspenso acima do centro da arena
    static constexpr float spotlightHeight = 10.0f;

    // Vetor direcional (w = 0) da fonte principal de iluminação
    static constexpr float sunDirection[4] = {0.6f, 1.0f, 0.8f, 0.0f};

    // Configura propriedades iniciais das luzes, atenuação e material padrão
    void init();

    // Posiciona e orienta as luzes direcionais e pontuais no espaço da câmera
    void apply() const;

    // Ativa e aponta o holofote de destaque (GL_LIGHT2) para o Pokémon ativo no turno
    void applyTurnSpotlight(float x, float y, float z, bool enabled) const;
};

/*
 * ResultScreen.hpp - Tela 3D independente de encerramento da batalha (Vitória/Derrota).
 *
 * Responsabilidades:
 *   - carregar sob demanda o modelo 3D animado do Professor Davi correspondente
 *     ao desfecho da partida ("Victory" ou "Defeat");
 *   - calcular automaticamente o enquadramento (centro e extensão) ao longo de
 *     múltiplas amostras da animação para centralizar o personagem na tela;
 *   - renderizar fundo gradiente 2D, modelo 3D iluminado com câmera ortográfica
 *     própria e faixas superiores/inferiores com o resultado e controles.
 */
#pragma once

#include <memory>
#include "gfx/Model.hpp"
#include "gfx/Lighting.hpp"

// Cena dedicada exibida em tela cheia quando a batalha chega ao fim.
class ResultScreen {
public:
    // Ativa a tela final e carrega o modelo/animação adequados ao resultado.
    void show(bool playerWon);

    // Avança o temporizador e atualiza a animação esquelética do personagem.
    void update(float dt);

    // Renderiza a tela completa (fundo 2D + personagem 3D + interface de texto).
    void draw(const Lighting& lighting) const;

    // Libera o modelo carregado e redefine o estado interno ao reiniciar o jogo.
    void reset();

private:
    std::unique_ptr<Model> trainer;

    bool active{false};
    bool won{false};

    float time{0.0f};

    Vec3 center{0.0f, 0.0f, 0.0f};   // centro da caixa envolvente amostrada
    Vec3 extent{1.0f, 2.0f, 1.0f};   // dimensões máximas ao longo do ciclo animado
};

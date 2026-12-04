#include "gfx/Hud.hpp"

#include <GL/glut.h>
#include <algorithm>
#include <string>

namespace {

// Desenha um retangulo preenchido
void rectangle(float x, float y, float w, float h,
               float r, float g, float b) {

    glColor3f(r, g, b);

    glBegin(GL_QUADS);

        glVertex2f(x, y);
        glVertex2f(x + w, y);
        glVertex2f(x + w, y + h);
        glVertex2f(x, y + h);

    glEnd();
}

// Desenha um texto na tela
void text(float x, float y, const std::string& value,
          float r = 1.0f,
          float g = 1.0f,
          float b = 1.0f) {

    glColor3f(r, g, b);

    glRasterPos2f(x, y);

    for (unsigned char c : value) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, c);
    }
}

// Desenha o painel de vida de um Pokemon
void healthBar(const Pokemon& pokemon,
               float x, float y, float width) {

    float ratio = pokemon.hpMax > 0
        ? static_cast<float>(pokemon.hp) / pokemon.hpMax
        : 0.0f;

    ratio = std::clamp(ratio, 0.0f, 1.0f);

    // Fundo do painel
    rectangle(x, y, width, 85,
              0.10f, 0.13f, 0.19f);

    // Nome do Pokemon
    text(x + 12, y + 60, pokemon.name);

    // Fundo da barra de vida
    rectangle(x + 12, y + 30, width - 24, 18,
              0.25f, 0.25f, 0.25f);

    // Cor da barra conforme a quantidade de vida
    float r, g, b;

    if (ratio > 0.5f) {

        // Verde
        r = 0.15f;
        g = 0.85f;
        b = 0.30f;

    } else if (ratio > 0.2f) {

        // Amarelo
        r = 0.95f;
        g = 0.75f;
        b = 0.10f;

    } else {

        // Vermelho
        r = 0.95f;
        g = 0.15f;
        b = 0.15f;
    }

    // Quantidade de vida restante
    rectangle(x + 12, y + 30,
              (width - 24) * ratio, 18,
              r, g, b);

    // Valor numerico da vida
    text(x + 12, y + 8,
         "HP: " + std::to_string(pokemon.hp) +
         "/" + std::to_string(pokemon.hpMax));
}

} // namespace


void Hud::draw(
    const Pokemon& player,
    const Pokemon& opponent,
    const Battle& battle,
    bool paused
) const {

    int width = glutGet(GLUT_WINDOW_WIDTH);
    int height = glutGet(GLUT_WINDOW_HEIGHT);

    if (width < 320 || height < 240) return;

    // Salva os estados do OpenGL
    glPushAttrib(GL_ENABLE_BIT |
                 GL_CURRENT_BIT |
                 GL_DEPTH_BUFFER_BIT |
                 GL_TRANSFORM_BIT |
                 GL_POLYGON_BIT);

    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);

    glDepthMask(GL_FALSE);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    // Projecao ortografica
    glMatrixMode(GL_PROJECTION);

    glPushMatrix();
    glLoadIdentity();

    glOrtho(0, width, 0, height, -1, 1);

    // Matriz de modelagem e visualizacao
    glMatrixMode(GL_MODELVIEW);

    glPushMatrix();
    glLoadIdentity();

    // Largura dos paineis de vida
    float panelWidth = std::min(
        320.0f,
        (width - 60.0f) / 2.0f
    );

    // Vida do jogador (esquerda)
    healthBar(
        player,
        20,
        height - 105,
        panelWidth
    );

    // Vida do oponente (direita)
    healthBar(
        opponent,
        width - panelWidth - 20,
        height - 105,
        panelWidth
    );

    // Mensagem do estado atual da batalha
    std::string message;

    if (battle.getState() == BattleState::Finished) {

        message = opponent.hp <= 0
            ? "VITORIA! - R para reiniciar"
            : "DERROTA! - R para reiniciar";

    } else if (battle.getState() == BattleState::Fainting) {

        message = opponent.hp <= 0
            ? opponent.name + " desmaiou!"
            : player.name + " desmaiou!";

    } else if (paused) {

        message = "JOGO PAUSADO";

    } else if (battle.isBusy()) {

        message = battle.isPlayerTurn()
            ? player.name + " atacando..."
            : opponent.name + " atacando...";

    } else {

        message = "Seu turno - Escolha um golpe";
    }

    // Painel inferior
    float menuWidth = std::min(400.0f, width - 40.0f);
    float menuX = (width - menuWidth) / 2.0f;

    rectangle(menuX, 20, menuWidth, 110,
              0.10f, 0.13f, 0.19f);

    text(menuX + 15, 105, message);

    // Exibe os dois golpes disponiveis
    for (int i = 0;
         i < static_cast<int>(player.moves.size()) && i < 2;
         i++) {

        const Move& move = player.moves[i];

        float color = (!battle.isBusy() &&
                       !paused &&
                       battle.getState() != BattleState::Finished)
                       ? 1.0f : 0.5f;

        text(
            menuX + 15,
            75 - i * 30,
            "[" + std::to_string(i + 1) + "] " +
            move.name + " (Dano: " +
            std::to_string(move.baseDamage) + ")",
            color, color, color
        );
    }

    // Restaura a matriz de modelagem
    glPopMatrix();

    // Restaura a matriz de projecao
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();

    glMatrixMode(GL_MODELVIEW);

    // Restaura os estados do OpenGL
    glPopAttrib();
}
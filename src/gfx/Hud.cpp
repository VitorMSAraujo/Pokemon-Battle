/*
 * Hud.cpp - Implementação da interface 2D ortográfica da batalha Pokémon.
 *
 * Responsabilidades:
 *   - isolar e restaurar completamente os estados e matrizes OpenGL (glPushAttrib);
 *   - desenhar painéis chanfrados, barras de HP com gradiente e Pokébolas vetoriais;
 *   - converter strings UTF-8 para Latin-1 para compatibilidade com fontes bitmap GLUT;
 *   - compor as placas superiores de status, a caixa de diálogo e o console de ações.
 */
#include "gfx/Hud.hpp"

#include <GL/glut.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <string>
#include <vector>

namespace {

constexpr float PI = 3.14159265358979323846f;

struct Color {
    float r, g, b, a;
};

// Paleta visual inspirada nos títulos modernos de Pokémon (Stadium / Champions / S&V)
constexpr Color COL_PANEL_TOP    = {0.10f, 0.13f, 0.23f, 0.93f};
constexpr Color COL_PANEL_BOT    = {0.06f, 0.08f, 0.15f, 0.93f};
constexpr Color COL_SUBPANEL     = {0.07f, 0.09f, 0.17f, 0.90f};
constexpr Color COL_CARD         = {0.13f, 0.16f, 0.27f, 0.92f};
constexpr Color COL_CARD_DIM     = {0.09f, 0.11f, 0.18f, 0.78f};
constexpr Color COL_CARD_KO      = {0.08f, 0.09f, 0.13f, 0.82f};
constexpr Color COL_SHADOW       = {0.00f, 0.00f, 0.02f, 0.45f};
constexpr Color COL_BORDER       = {0.82f, 0.87f, 0.96f, 0.78f};
constexpr Color COL_BORDER_SOFT  = {0.42f, 0.48f, 0.64f, 0.55f};
constexpr Color COL_TEXT         = {0.97f, 0.98f, 1.00f, 1.00f};
constexpr Color COL_TEXT_MUTED   = {0.66f, 0.72f, 0.84f, 1.00f};
constexpr Color COL_TEXT_DARK    = {0.07f, 0.09f, 0.14f, 1.00f};
constexpr Color COL_PLAYER_ACC   = {0.16f, 0.64f, 1.00f, 1.00f};
constexpr Color COL_OPPONENT_ACC = {0.95f, 0.24f, 0.38f, 1.00f};
constexpr Color COL_SWITCH_BG    = {0.09f, 0.44f, 0.39f, 0.95f};
constexpr Color COL_SWITCH_EDGE  = {0.28f, 0.90f, 0.74f, 0.95f};
constexpr Color COL_GOLD         = {0.98f, 0.76f, 0.16f, 1.00f};
constexpr Color COL_HP_TRACK     = {0.05f, 0.06f, 0.10f, 0.96f};

void setColor(const Color& c) {
    glColor4f(c.r, c.g, c.b, c.a);
}

// -----------------------------------------------------------------------------
// Utilitários de tipografia bitmap (UTF-8 -> Latin-1, alinhamento e quebra de linha)
// -----------------------------------------------------------------------------

// Converte string UTF-8 para Latin-1 (ISO-8859-1), codificação esperada pelas fontes GLUT
std::vector<unsigned char> toLatin1(const std::string& s) {
    std::vector<unsigned char> out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        if (c < 0x80) {
            out.push_back(c);
        } else if ((c & 0xE0) == 0xC0 && i + 1 < s.size()) {
            unsigned char c2 = static_cast<unsigned char>(s[i + 1]);
            unsigned int code = ((c & 0x1F) << 6) | (c2 & 0x3F);
            out.push_back(code <= 0xFF ? static_cast<unsigned char>(code) : '?');
            ++i;
        }
    }
    return out;
}

int textWidth(void* font, const std::string& value) {
    int total = 0;
    for (unsigned char c : toLatin1(value)) {
        total += glutBitmapWidth(font, c);
    }
    return total;
}

void drawText(float x, float y, const std::string& value,
              void* font = GLUT_BITMAP_HELVETICA_18,
              const Color& color = COL_TEXT,
              bool shadow = true) {
    const auto chars = toLatin1(value);
    if (shadow) {
        glColor4f(0.02f, 0.03f, 0.06f, color.a * 0.85f);
        glRasterPos2f(x + 1.0f, y - 1.0f);
        for (unsigned char c : chars) {
            glutBitmapCharacter(font, c);
        }
    }
    setColor(color);
    glRasterPos2f(x, y);
    for (unsigned char c : chars) {
        glutBitmapCharacter(font, c);
    }
}

void drawTextRight(float rightX, float y, const std::string& value,
                   void* font, const Color& color = COL_TEXT,
                   bool shadow = true) {
    float w = static_cast<float>(textWidth(font, value));
    drawText(rightX - w, y, value, font, color, shadow);
}

void drawTextCentered(float centerX, float y, const std::string& value,
                      void* font, const Color& color = COL_TEXT,
                      bool shadow = true) {
    float w = static_cast<float>(textWidth(font, value));
    drawText(centerX - w * 0.5f, y, value, font, color, shadow);
}

// Trunca o texto com reticências caso ultrapasse maxWidth pixels
std::string fitText(void* font, const std::string& value, float maxWidth) {
    if (textWidth(font, value) <= maxWidth) return value;
    std::string trimmed = value;
    while (trimmed.size() > 3 && textWidth(font, trimmed + "...") > maxWidth) {
        // Evita cortar no meio de uma sequência UTF-8 multibyte
        trimmed.pop_back();
        while (!trimmed.empty() && (static_cast<unsigned char>(trimmed.back()) & 0xC0) == 0x80) {
            trimmed.pop_back();
        }
    }
    return trimmed + "...";
}

// Quebra um texto em múltiplas linhas respeitando a largura máxima maxWidth
std::vector<std::string> wrapText(void* font, const std::string& value, float maxWidth) {
    std::vector<std::string> lines;
    std::string current;
    size_t i = 0;
    while (i < value.size()) {
        while (i < value.size() && value[i] == ' ') ++i;
        size_t start = i;
        while (i < value.size() && value[i] != ' ') ++i;
        if (start == i) break;

        std::string word = value.substr(start, i - start);
        std::string candidate = current.empty() ? word : (current + " " + word);
        if (!current.empty() && textWidth(font, candidate) > maxWidth) {
            lines.push_back(current);
            current = word;
        } else {
            current = candidate;
        }
    }
    if (!current.empty()) lines.push_back(current);
    return lines;
}

// -----------------------------------------------------------------------------
// Primitivas vetoriais 2D (retângulos, painéis chanfrados, discos e Pokébolas)
// -----------------------------------------------------------------------------

// Retângulo com gradiente vertical entre bottomCol e topCol
void drawRect(float x, float y, float w, float h,
              const Color& bottomCol, const Color& topCol) {
    glBegin(GL_QUADS);
        setColor(bottomCol);
        glVertex2f(x, y);
        glVertex2f(x + w, y);
        setColor(topCol);
        glVertex2f(x + w, y + h);
        glVertex2f(x, y + h);
    glEnd();
}

void drawRect(float x, float y, float w, float h, const Color& col) {
    drawRect(x, y, w, h, col, col);
}

void drawRectOutline(float x, float y, float w, float h,
                     const Color& col, float lineWidth = 1.5f) {
    glLineWidth(lineWidth);
    setColor(col);
    glBegin(GL_LINE_LOOP);
        glVertex2f(x, y);
        glVertex2f(x + w, y);
        glVertex2f(x + w, y + h);
        glVertex2f(x, y + h);
    glEnd();
}

// Emite vértices de um polígono retangular com cantos chanfrados a 45 graus
void emitChamferVertices(float x, float y, float w, float h,
                         float cutBL, float cutBR, float cutTR, float cutTL) {
    glVertex2f(x + cutBL, y);
    glVertex2f(x + w - cutBR, y);
    if (cutBR > 0.0f) glVertex2f(x + w, y + cutBR);
    glVertex2f(x + w, y + h - cutTR);
    if (cutTR > 0.0f) glVertex2f(x + w - cutTR, y + h);
    glVertex2f(x + cutTL, y + h);
    if (cutTL > 0.0f) glVertex2f(x, y + h - cutTL);
    if (cutBL > 0.0f) glVertex2f(x, y + cutBL);
}

void drawChamferPanel(float x, float y, float w, float h,
                      float cutBL, float cutBR, float cutTR, float cutTL,
                      const Color& bottomCol, const Color& topCol,
                      const Color& borderCol, float borderWidth = 1.5f) {
    // Sombra projetada deslocada atrás do painel
    glBegin(GL_POLYGON);
        setColor(COL_SHADOW);
        emitChamferVertices(x + 3.0f, y - 4.0f, w, h, cutBL, cutBR, cutTR, cutTL);
    glEnd();

    // Preenchimento interno com degradê vertical sutil
    glBegin(GL_POLYGON);
        setColor(bottomCol);
        glVertex2f(x + cutBL, y);
        glVertex2f(x + w - cutBR, y);
        if (cutBR > 0.0f) glVertex2f(x + w, y + cutBR);
        setColor(topCol);
        glVertex2f(x + w, y + h - cutTR);
        if (cutTR > 0.0f) glVertex2f(x + w - cutTR, y + h);
        glVertex2f(x + cutTL, y + h);
        if (cutTL > 0.0f) glVertex2f(x, y + h - cutTL);
        setColor(bottomCol);
        if (cutBL > 0.0f) glVertex2f(x, y + cutBL);
    glEnd();

    // Contorno externo nítido
    if (borderWidth > 0.0f && borderCol.a > 0.0f) {
        glLineWidth(borderWidth);
        setColor(borderCol);
        glBegin(GL_LINE_LOOP);
            emitChamferVertices(x, y, w, h, cutBL, cutBR, cutTR, cutTL);
        glEnd();
    }
}

void drawDisc(float cx, float cy, float radius, const Color& col, int segments = 24) {
    setColor(col);
    glBegin(GL_TRIANGLE_FAN);
        glVertex2f(cx, cy);
        for (int i = 0; i <= segments; ++i) {
            float ang = (2.0f * PI * i) / segments;
            glVertex2f(cx + std::cos(ang) * radius, cy + std::sin(ang) * radius);
        }
    glEnd();
}

void drawSemiDisc(float cx, float cy, float radius,
                  float startAngle, float endAngle,
                  const Color& col, int segments = 16) {
    setColor(col);
    glBegin(GL_TRIANGLE_FAN);
        glVertex2f(cx, cy);
        for (int i = 0; i <= segments; ++i) {
            float t = static_cast<float>(i) / segments;
            float ang = startAngle + (endAngle - startAngle) * t;
            glVertex2f(cx + std::cos(ang) * radius, cy + std::sin(ang) * radius);
        }
    glEnd();
}

void drawCircleOutline(float cx, float cy, float radius,
                       const Color& col, float lineWidth = 1.5f, int segments = 24) {
    glLineWidth(lineWidth);
    setColor(col);
    glBegin(GL_LINE_LOOP);
        for (int i = 0; i < segments; ++i) {
            float ang = (2.0f * PI * i) / segments;
            glVertex2f(cx + std::cos(ang) * radius, cy + std::sin(ang) * radius);
        }
    glEnd();
}

// Desenha um ícone vetorial de Pokébola 2D:
//   - present=false : slot vazio (círculo translúcido discreto)
//   - fainted=true  : Pokébola escurecida (Pokémon desmaiado)
//   - active=true   : halo externo indicando o Pokémon atualmente em campo
void drawPokeball(float cx, float cy, float radius,
                  bool present, bool fainted, bool active,
                  const Color& activeGlow = COL_GOLD) {
    if (!present) {
        drawDisc(cx, cy, radius * 0.85f, {0.06f, 0.08f, 0.14f, 0.55f}, 20);
        drawCircleOutline(cx, cy, radius * 0.85f, {0.34f, 0.39f, 0.52f, 0.45f}, 1.2f, 20);
        return;
    }

    // Halo externo quando o Pokémon está ativo na arena
    if (active && !fainted) {
        drawCircleOutline(cx, cy, radius + 2.6f, activeGlow, 2.0f, 28);
    }

    // Paleta saturada vs. dessaturada (desmaiado)
    Color topCol  = fainted ? Color{0.21f, 0.23f, 0.28f, 0.92f} : Color{0.93f, 0.20f, 0.24f, 1.00f};
    Color botCol  = fainted ? Color{0.13f, 0.15f, 0.19f, 0.92f} : Color{0.94f, 0.96f, 0.99f, 1.00f};
    Color bandCol = fainted ? Color{0.07f, 0.08f, 0.11f, 0.95f} : Color{0.10f, 0.11f, 0.16f, 1.00f};
    Color btnCol  = fainted ? Color{0.26f, 0.28f, 0.34f, 0.95f} : Color{0.98f, 0.99f, 1.00f, 1.00f};
    Color outline = fainted ? Color{0.32f, 0.35f, 0.42f, 0.70f} : Color{0.08f, 0.09f, 0.13f, 1.00f};

    drawSemiDisc(cx, cy, radius, 0.0f, PI, topCol, 16);
    drawSemiDisc(cx, cy, radius, PI, 2.0f * PI, botCol, 16);

    if (!fainted) {
        drawDisc(cx - radius * 0.34f, cy + radius * 0.42f, radius * 0.22f,
                 {1.0f, 0.72f, 0.74f, 0.55f}, 12);
    }

    float bandHalfH = std::max(1.2f, radius * 0.16f);
    drawRect(cx - radius * 0.98f, cy - bandHalfH, radius * 1.96f, bandHalfH * 2.0f, bandCol);

    drawDisc(cx, cy, radius * 0.34f, bandCol, 16);
    drawDisc(cx, cy, radius * 0.21f, btnCol, 16);
    drawCircleOutline(cx, cy, radius, outline, 1.4f, 24);
}

// Marca d'água sutil de Pokébola no fundo da caixa de diálogo
void drawPokeballWatermark(float cx, float cy, float radius) {
    Color wm = {1.0f, 1.0f, 1.0f, 0.075f};
    drawCircleOutline(cx, cy, radius, wm, 2.2f, 32);
    drawCircleOutline(cx, cy, radius * 0.30f, wm, 2.0f, 20);
    glLineWidth(2.2f);
    setColor(wm);
    glBegin(GL_LINES);
        glVertex2f(cx - radius, cy);
        glVertex2f(cx - radius * 0.30f, cy);
        glVertex2f(cx + radius * 0.30f, cy);
        glVertex2f(cx + radius, cy);
    glEnd();
}

// -----------------------------------------------------------------------------
// Cores temáticas por tipo elemental e barras de HP
// -----------------------------------------------------------------------------

// Mapeia o nome do tipo do golpe (em inglês ou português) para sua cor característica
Color moveTypeColor(const std::string& rawType) {
    std::string t = rawType;
    std::transform(t.begin(), t.end(), t.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    if (t == "fire" || t == "fogo")                         return {0.96f, 0.42f, 0.18f, 1.0f};
    if (t == "water" || t == "agua" || t == "água")         return {0.20f, 0.58f, 0.98f, 1.0f};
    if (t == "electric" || t == "eletrico" || t == "elétrico") return {0.98f, 0.80f, 0.15f, 1.0f};
    if (t == "grass" || t == "planta")                      return {0.26f, 0.80f, 0.36f, 1.0f};
    if (t == "dragon" || t == "dragao" || t == "dragão")    return {0.48f, 0.38f, 0.96f, 1.0f};
    if (t == "fighting" || t == "lutador")                  return {0.86f, 0.26f, 0.24f, 1.0f};
    if (t == "ice" || t == "gelo")                          return {0.36f, 0.84f, 0.92f, 1.0f};
    if (t == "psychic" || t == "psiquico" || t == "psíquico") return {0.96f, 0.34f, 0.62f, 1.0f};
    if (t == "ghost" || t == "fantasma")                    return {0.52f, 0.40f, 0.78f, 1.0f};
    if (t == "dark" || t == "sombrio")                      return {0.46f, 0.42f, 0.52f, 1.0f};
    if (t == "flying" || t == "voador")                     return {0.55f, 0.66f, 0.98f, 1.0f};
    if (t == "steel" || t == "aco" || t == "aço")           return {0.62f, 0.69f, 0.78f, 1.0f};
    if (t == "ground" || t == "terrestre")                  return {0.89f, 0.75f, 0.40f, 1.0f};
    if (t == "rock" || t == "pedra")                        return {0.72f, 0.65f, 0.42f, 1.0f};
    if (t == "poison" || t == "venenoso")                   return {0.64f, 0.25f, 0.79f, 1.0f};
    if (t == "fairy" || t == "fada")                        return {0.93f, 0.57f, 0.93f, 1.0f};
    if (t == "bug" || t == "inseto")                        return {0.65f, 0.73f, 0.12f, 1.0f};
    return {0.66f, 0.70f, 0.78f, 1.0f}; // Normal / padrão
}

// Seleciona verde (>50%), amarelo (>20%) ou vermelho (<=20%) conforme a fração de HP
void hpBarColors(float ratio, Color& mainCol, Color& hiCol) {
    if (ratio > 0.50f) {
        mainCol = {0.14f, 0.82f, 0.34f, 1.0f};
        hiCol   = {0.42f, 0.96f, 0.56f, 1.0f};
    } else if (ratio > 0.20f) {
        mainCol = {0.95f, 0.72f, 0.12f, 1.0f};
        hiCol   = {1.00f, 0.88f, 0.40f, 1.0f};
    } else {
        mainCol = {0.92f, 0.18f, 0.22f, 1.0f};
        hiCol   = {1.00f, 0.46f, 0.46f, 1.0f};
    }
}

void drawGlossyHpBar(float x, float y, float w, float h, float ratio, bool showBadge) {
    ratio = std::clamp(ratio, 0.0f, 1.0f);

    drawRect(x, y, w, h, COL_HP_TRACK);
    drawRectOutline(x, y, w, h, {0.66f, 0.73f, 0.86f, 0.75f}, 1.3f);

    float fillX = x + 2.0f;
    float fillW = w - 4.0f;

    if (showBadge) {
        float badgeW = 28.0f;
        drawRect(x + 1.0f, y + 1.0f, badgeW, h - 2.0f,
                 {0.86f, 0.58f, 0.06f, 1.0f}, COL_GOLD);
        drawTextCentered(x + 1.0f + badgeW * 0.5f, y + (h - 10.0f) * 0.5f + 1.0f,
                         "HP", GLUT_BITMAP_HELVETICA_12, COL_TEXT_DARK, false);
        fillX = x + badgeW + 3.0f;
        fillW = std::max(0.0f, w - badgeW - 5.0f);
    }

    float currentW = fillW * ratio;
    if (currentW > 0.5f) {
        Color mainCol, hiCol;
        hpBarColors(ratio, mainCol, hiCol);
        float innerY = y + 2.0f;
        float innerH = h - 4.0f;
        float split  = innerH * 0.48f;

        drawRect(fillX, innerY, currentW, innerH - split, mainCol);
        drawRect(fillX, innerY + (innerH - split), currentW, split, mainCol, hiCol);
    }
}

// -----------------------------------------------------------------------------
// Componentes principais da HUD (placas de status, diálogo e painéis de ação)
// -----------------------------------------------------------------------------

// Placa superior de vida + bandeja de Pokébolas (layout espelhado entre jogador e oponente)
void drawPokemonPlate(
    const Pokemon& pokemon,
    const std::array<HudTeamSlot, HudState::TEAM_SIZE>& team,
    float x, float y, float width,
    bool isPlayer
) {
    constexpr float cardH = 82.0f;
    const Color accent = isPlayer ? COL_PLAYER_ACC : COL_OPPONENT_ACC;

    float ratio = pokemon.hpMax > 0
        ? std::clamp(static_cast<float>(pokemon.hp) / pokemon.hpMax, 0.0f, 1.0f)
        : 0.0f;

    // Painel chanfrado apontando para o centro da arena
    if (isPlayer) {
        drawChamferPanel(x, y, width, cardH,
                         0.0f, 16.0f, 8.0f, 0.0f,
                         COL_PANEL_BOT, COL_PANEL_TOP, COL_BORDER, 1.6f);
        drawRect(x, y, 6.0f, cardH, accent);
    } else {
        drawChamferPanel(x, y, width, cardH,
                         16.0f, 0.0f, 0.0f, 8.0f,
                         COL_PANEL_BOT, COL_PANEL_TOP, COL_BORDER, 1.6f);
        drawRect(x + width - 6.0f, y, 6.0f, cardH, accent);
    }

    const float padL = isPlayer ? 16.0f : 18.0f;
    const float padR = isPlayer ? 18.0f : 16.0f;
    const float innerX = x + padL;
    const float innerW = width - padL - padR;

    // Linha 1: Nome do Pokémon + etiqueta do lado / K.O.
    const bool fainted = (pokemon.hp <= 0 || pokemon.state == PokemonState::Fainted);
    std::string roleTag = fainted ? "K.O." : (isPlayer ? "SEU TIME" : "OPONENTE");
    float tagW = static_cast<float>(textWidth(GLUT_BITMAP_HELVETICA_12, roleTag)) + 14.0f;

    std::string displayName = fitText(GLUT_BITMAP_HELVETICA_18, pokemon.name, innerW - tagW - 8.0f);
    drawText(innerX, y + 57.0f, displayName, GLUT_BITMAP_HELVETICA_18, COL_TEXT, true);

    float tagX = innerX + innerW - tagW;
    float tagY = y + 54.0f;
    Color tagBg = fainted
        ? Color{0.82f, 0.16f, 0.22f, 0.95f}
        : Color{accent.r, accent.g, accent.b, 0.22f};
    Color tagBorder = fainted
        ? Color{1.0f, 0.45f, 0.45f, 0.95f}
        : Color{accent.r, accent.g, accent.b, 0.85f};
    drawRect(tagX, tagY, tagW, 18.0f, tagBg);
    drawRectOutline(tagX, tagY, tagW, 18.0f, tagBorder, 1.1f);
    drawTextCentered(tagX + tagW * 0.5f, tagY + 4.5f, roleTag,
                     GLUT_BITMAP_HELVETICA_12,
                     fainted ? COL_TEXT : Color{0.92f, 0.96f, 1.0f, 1.0f}, false);

    // Linha 2: Barra de vida clássica com selo "HP" dourado
    drawGlossyHpBar(innerX, y + 29.0f, innerW, 18.0f, ratio, true);

    // Linha 3: Status atual + valor numérico do HP
    std::string hpStr = std::to_string(pokemon.hp) + " / " + std::to_string(pokemon.hpMax);
    drawText(innerX, y + 9.0f,
             fainted ? "Desmaiado" : "Em campo",
             GLUT_BITMAP_HELVETICA_12,
             fainted ? Color{0.98f, 0.44f, 0.48f, 1.0f} : COL_TEXT_MUTED, true);
    drawTextRight(innerX + innerW, y + 9.0f, hpStr,
                  GLUT_BITMAP_9_BY_15, COL_TEXT, true);

    // Bandeja acoplada logo abaixo com as Pokébolas do time
    constexpr float trayH = 26.0f;
    const float trayW = std::min(width - 14.0f, 224.0f);
    const float trayX = isPlayer ? x : (x + width - trayW);
    const float trayY = y - trayH - 4.0f;

    if (isPlayer) {
        drawChamferPanel(trayX, trayY, trayW, trayH,
                         0.0f, 10.0f, 0.0f, 0.0f,
                         COL_SUBPANEL, COL_PANEL_TOP, COL_BORDER_SOFT, 1.2f);
        drawRect(trayX, trayY, 4.0f, trayH, accent);
    } else {
        drawChamferPanel(trayX, trayY, trayW, trayH,
                         10.0f, 0.0f, 0.0f, 0.0f,
                         COL_SUBPANEL, COL_PANEL_TOP, COL_BORDER_SOFT, 1.2f);
        drawRect(trayX + trayW - 4.0f, trayY, 4.0f, trayH, accent);
    }

    int aliveCount = 0;
    int totalCount = 0;
    for (const auto& slot : team) {
        if (slot.present) {
            ++totalCount;
            if (!slot.fainted) ++aliveCount;
        }
    }

    constexpr float ballR = 8.0f;
    constexpr float spacing = 25.0f;
    const float ballY = trayY + trayH * 0.5f;
    const float startBallX = isPlayer
        ? (trayX + 20.0f)
        : (trayX + trayW - 20.0f - (HudState::TEAM_SIZE - 1) * spacing);

    for (int i = 0; i < HudState::TEAM_SIZE; ++i) {
        const int idx = isPlayer ? i : (HudState::TEAM_SIZE - 1 - i);
        const auto& slot = team[idx];
        float cx = startBallX + i * spacing;
        drawPokeball(cx, ballY, ballR, slot.present, slot.fainted, slot.active, COL_GOLD);
    }

    std::string countStr = std::to_string(aliveCount) + "/" + std::to_string(totalCount);
    if (isPlayer) {
        drawTextRight(trayX + trayW - 12.0f, trayY + 8.0f, countStr,
                      GLUT_BITMAP_9_BY_15, COL_TEXT_MUTED, true);
    } else {
        drawText(trayX + 14.0f, trayY + 8.0f, countStr,
                 GLUT_BITMAP_9_BY_15, COL_TEXT_MUTED, true);
    }
}

// Painel inferior esquerdo: caixa de diálogo e status do turno
void drawDialogueBox(
    float x, float y, float w, float h,
    const std::string& badgeText,
    const Color& badgeColor,
    const std::string& message,
    const std::string& hintText
) {
    drawChamferPanel(x, y, w, h,
                     0.0f, 12.0f, 8.0f, 0.0f,
                     COL_PANEL_BOT, COL_PANEL_TOP, COL_BORDER, 1.6f);

    drawRect(x, y, 6.0f, h, badgeColor);
    drawPokeballWatermark(x + w - 42.0f, y + 40.0f, 28.0f);

    // Selo superior indicando a fase atual do turno
    float pillW = static_cast<float>(textWidth(GLUT_BITMAP_HELVETICA_12, badgeText)) + 18.0f;
    float pillX = x + 16.0f;
    float pillY = y + h - 29.0f;
    drawRect(pillX, pillY, pillW, 19.0f,
             {badgeColor.r, badgeColor.g, badgeColor.b, 0.24f});
    drawRectOutline(pillX, pillY, pillW, 19.0f, badgeColor, 1.2f);
    drawText(pillX + 9.0f, pillY + 5.0f, badgeText,
             GLUT_BITMAP_HELVETICA_12, COL_TEXT, false);

    // Mensagem principal com quebra automática de linha
    auto lines = wrapText(GLUT_BITMAP_HELVETICA_18, message, w - 34.0f);
    float textY = y + h - 60.0f;
    for (size_t i = 0; i < lines.size() && i < 2; ++i) {
        drawText(x + 16.0f, textY - static_cast<float>(i) * 25.0f,
                 lines[i], GLUT_BITMAP_HELVETICA_18, COL_TEXT, true);
    }

    // Linha divisória sutil + atalhos de teclado no rodapé
    drawRect(x + 16.0f, y + 30.0f, w - 32.0f, 1.0f, {1.0f, 1.0f, 1.0f, 0.14f});
    drawText(x + 16.0f, y + 11.0f,
             fitText(GLUT_BITMAP_HELVETICA_12, hintText, w - 32.0f),
             GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED, false);
}

// Modo 1 do painel direito: grade 2x2 de golpes + botão [T] Trocar Pokémon
void drawMovesPanel(
    float x, float y, float w, float h,
    const Pokemon& player,
    const std::array<HudTeamSlot, HudState::TEAM_SIZE>& playerTeam,
    bool canAct
) {
    drawChamferPanel(x, y, w, h,
                     12.0f, 0.0f, 0.0f, 8.0f,
                     COL_PANEL_BOT, COL_PANEL_TOP, COL_BORDER, 1.6f);

    const float padX = 14.0f;
    const float innerX = x + padX;
    const float innerW = w - padX * 2.0f;

    // Botão inferior dedicado para troca de Pokémon
    constexpr float switchH = 31.0f;
    const float switchY = y + 10.0f;

    int availableBench = 0;
    for (const auto& s : playerTeam) {
        if (s.present && !s.fainted && !s.active) ++availableBench;
    }

    const bool canSwitch = canAct && availableBench > 0;
    Color swBg     = canSwitch ? COL_SWITCH_BG : COL_CARD_DIM;
    Color swBorder = canSwitch ? COL_SWITCH_EDGE : COL_BORDER_SOFT;
    Color swText   = canSwitch ? COL_TEXT : COL_TEXT_MUTED;

    drawChamferPanel(innerX, switchY, innerW, switchH,
                     6.0f, 0.0f, 6.0f, 0.0f,
                     {swBg.r * 0.78f, swBg.g * 0.78f, swBg.b * 0.78f, swBg.a},
                     swBg, swBorder, 1.4f);

    drawPokeball(innerX + 20.0f, switchY + switchH * 0.5f, 8.0f, true, !canSwitch, false);
    drawText(innerX + 36.0f, switchY + 10.0f,
             "[T] TROCAR POKÉMON",
             GLUT_BITMAP_9_BY_15, swText, true);

    std::string benchLabel = availableBench > 0
        ? (std::to_string(availableBench) + (availableBench == 1 ? " disponível" : " disponíveis"))
        : "Sem reservas";
    drawTextRight(innerX + innerW - 12.0f, switchY + 10.5f,
                  benchLabel, GLUT_BITMAP_HELVETICA_12,
                  canSwitch ? Color{0.76f, 0.98f, 0.90f, 1.0f} : COL_TEXT_MUTED, false);

    // Grade 2x2 de golpes acima do botão de troca (até 4 movimentos)
    const float gridBottom = switchY + switchH + 9.0f;
    const float gridTop    = y + h - 11.0f;
    const float gridH      = gridTop - gridBottom;
    constexpr float gap    = 8.0f;
    const float cellW      = (innerW - gap) * 0.5f;
    const float cellH      = (gridH - gap) * 0.5f;

    for (int i = 0; i < 4; ++i) {
        int col = i % 2;
        int row = i / 2;
        float cx = innerX + col * (cellW + gap);
        float cy = gridTop - (row + 1) * cellH - row * gap;

        bool hasMove = i < static_cast<int>(player.moves.size());
        if (!hasMove) {
            drawRect(cx, cy, cellW, cellH, {0.08f, 0.10f, 0.17f, 0.60f});
            drawRectOutline(cx, cy, cellW, cellH, {0.32f, 0.37f, 0.50f, 0.38f}, 1.0f);
            drawText(cx + 12.0f, cy + cellH * 0.5f - 4.0f,
                     "[" + std::to_string(i + 1) + "]  ---",
                     GLUT_BITMAP_HELVETICA_12, {0.44f, 0.49f, 0.62f, 0.75f}, false);
            continue;
        }

        const Move& move = player.moves[i];
        Color typeCol = moveTypeColor(move.type);
        if (!canAct) {
            typeCol = {typeCol.r * 0.55f, typeCol.g * 0.55f, typeCol.b * 0.55f, 0.85f};
        }

        Color bgBot = canAct ? Color{0.10f, 0.13f, 0.22f, 0.94f} : COL_CARD_DIM;
        Color bgTop = canAct ? Color{0.15f, 0.19f, 0.31f, 0.94f} : COL_CARD_DIM;
        Color edge  = canAct ? Color{typeCol.r, typeCol.g, typeCol.b, 0.75f} : COL_BORDER_SOFT;

        drawRect(cx, cy, cellW, cellH, bgBot, bgTop);
        drawRectOutline(cx, cy, cellW, cellH, edge, 1.2f);
        drawRect(cx, cy, 5.0f, cellH, typeCol);

        // Etiqueta da tecla [1]..[4]
        float keyX = cx + 11.0f;
        float keyY = cy + cellH - 22.0f;
        drawRect(keyX, keyY, 22.0f, 16.0f,
                 canAct ? Color{typeCol.r, typeCol.g, typeCol.b, 0.28f}
                        : Color{0.20f, 0.22f, 0.30f, 0.50f});
        drawRectOutline(keyX, keyY, 22.0f, 16.0f, typeCol, 1.0f);
        drawTextCentered(keyX + 11.0f, keyY + 3.5f,
                         std::to_string(i + 1), GLUT_BITMAP_HELVETICA_12,
                         canAct ? COL_TEXT : COL_TEXT_MUTED, false);

        // Nome do golpe
        std::string moveTitle = fitText(GLUT_BITMAP_9_BY_15, move.name, cellW - 44.0f);
        drawText(keyX + 28.0f, keyY + 2.5f, moveTitle,
                 GLUT_BITMAP_9_BY_15, canAct ? COL_TEXT : COL_TEXT_MUTED, true);

        // Linha inferior do cartão: Tipo + Dano base
        std::string typeLabel = move.type.empty() ? "NORMAL" : move.type;
        std::transform(typeLabel.begin(), typeLabel.end(), typeLabel.begin(),
                       [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
        drawText(cx + 12.0f, cy + 6.5f, typeLabel,
                 GLUT_BITMAP_HELVETICA_12, typeCol, false);

        std::string dmgLabel = "DANO " + std::to_string(move.baseDamage);
        drawTextRight(cx + cellW - 10.0f, cy + 6.5f, dmgLabel,
                      GLUT_BITMAP_HELVETICA_12,
                      canAct ? COL_TEXT_MUTED : Color{0.46f, 0.50f, 0.60f, 0.85f}, false);
    }
}

// Modo 2 do painel direito: grade com os Pokémon do time para troca
void drawSwitchPanel(
    float x, float y, float w, float h,
    const std::array<HudTeamSlot, HudState::TEAM_SIZE>& playerTeam,
    bool forced,
    int highlightedSlot
) {
    Color headerAccent = forced ? COL_GOLD : COL_SWITCH_EDGE;
    drawChamferPanel(x, y, w, h,
                     12.0f, 0.0f, 0.0f, 8.0f,
                     COL_PANEL_BOT, COL_PANEL_TOP, headerAccent, 1.8f);

    const float padX = 14.0f;
    const float innerX = x + padX;
    const float innerW = w - padX * 2.0f;

    const std::string keys = "[1-" + std::to_string(HudState::TEAM_SIZE) + "]";
    std::string title = forced
        ? "TROCA OBRIGATÓRIA - ESCOLHA O PRÓXIMO " + keys
        : "ESCOLHA UM POKÉMON PARA ENTRAR " + keys;
    drawText(innerX + 2.0f, y + h - 20.0f,
             fitText(GLUT_BITMAP_HELVETICA_12, title, innerW - (forced ? 6.0f : 86.0f)),
             GLUT_BITMAP_HELVETICA_12, headerAccent, true);

    if (!forced) {
        drawTextRight(innerX + innerW - 2.0f, y + h - 20.0f,
                      "[T] Voltar", GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED, false);
    }

    // Grade de 3 colunas; o número de linhas adapta-se ao tamanho do time
    constexpr int cols     = 3;
    constexpr int rows     = (HudState::TEAM_SIZE + cols - 1) / cols;
    const float areaTop    = y + h - 28.0f;
    const float areaBottom = y + 11.0f;
    const float areaH      = areaTop - areaBottom;
    constexpr float gap    = 7.0f;
    const float cellW      = (innerW - gap * (cols - 1)) / cols;
    const float cellH      = std::min((areaH - gap * (rows - 1)) / rows, 72.0f);
    const float blockH     = rows * cellH + (rows - 1) * gap;
    const float gridTop    = areaTop - (areaH - blockH) * 0.5f;   // centraliza verticalmente a grade

    for (int i = 0; i < HudState::TEAM_SIZE; ++i) {
        int col = i % cols;
        int row = i / cols;
        float cx = innerX + col * (cellW + gap);
        float cy = gridTop - (row + 1) * cellH - row * gap;

        const auto& slot = playerTeam[i];
        const bool isHighlighted = (i == highlightedSlot && !slot.fainted);

        Color bg = !slot.present
            ? Color{0.07f, 0.09f, 0.14f, 0.55f}
            : (slot.fainted ? COL_CARD_KO : COL_CARD);

        // Prioriza estado desmaiado (K.O.) antes de "ativo" na cor da borda
        Color border = !slot.present
            ? Color{0.28f, 0.32f, 0.44f, 0.40f}
            : (slot.fainted ? Color{0.48f, 0.22f, 0.26f, 0.72f}
              : (slot.active ? COL_PLAYER_ACC
                : (isHighlighted ? COL_GOLD : COL_BORDER_SOFT)));

        float borderW = (!slot.fainted && (slot.active || isHighlighted)) ? 1.8f : 1.1f;

        drawRect(cx, cy, cellW, cellH, bg);
        drawRectOutline(cx, cy, cellW, cellH, border, borderW);

        // Mini Pokébola do slot (apagada se desmaiado)
        drawPokeball(cx + 15.0f, cy + cellH - 17.0f, 7.2f,
                     slot.present, slot.fainted, slot.active && !slot.fainted, COL_PLAYER_ACC);

        if (!slot.present) {
            drawText(cx + 28.0f, cy + cellH - 21.0f,
                     "[" + std::to_string(i + 1) + "] Vazio",
                     GLUT_BITMAP_HELVETICA_12, {0.42f, 0.46f, 0.56f, 0.75f}, false);
            continue;
        }

        std::string label = "[" + std::to_string(i + 1) + "] " +
                            (slot.name.empty() ? ("Pokémon " + std::to_string(i + 1)) : slot.name);
        drawText(cx + 27.0f, cy + cellH - 21.0f,
                 fitText(GLUT_BITMAP_HELVETICA_12, label, cellW - 33.0f),
                 GLUT_BITMAP_HELVETICA_12,
                 slot.fainted ? Color{0.52f, 0.55f, 0.62f, 0.90f} : COL_TEXT, !slot.fainted);

        float ratio = slot.hpMax > 0
            ? std::clamp(static_cast<float>(slot.hp) / slot.hpMax, 0.0f, 1.0f)
            : 0.0f;
        drawGlossyHpBar(cx + 8.0f, cy + 7.0f, cellW - 16.0f, 7.0f,
                        slot.fainted ? 0.0f : ratio, false);

        std::string statusTxt = slot.fainted
            ? "K.O."
            : (slot.active ? "EM CAMPO"
                           : (std::to_string(slot.hp) + "/" + std::to_string(slot.hpMax)));
        Color statusCol = slot.fainted
            ? Color{0.85f, 0.30f, 0.35f, 0.95f}
            : (slot.active ? COL_PLAYER_ACC : COL_TEXT_MUTED);
        drawTextRight(cx + cellW - 8.0f, cy + 17.5f, statusTxt,
                      GLUT_BITMAP_HELVETICA_12, statusCol, false);
    }
}

// Cria um HudState padrão caso a sobrecarga simplificada de 4 argumentos seja utilizada
HudState makeDefaultState(const Pokemon& player, const Pokemon& opponent) {
    HudState st;

    auto fillTeam = [](std::array<HudTeamSlot, HudState::TEAM_SIZE>& team, const Pokemon& activeMon) {
        team[0].name    = activeMon.name;
        team[0].hp      = activeMon.hp;
        team[0].hpMax   = activeMon.hpMax;
        team[0].present = true;
        team[0].active  = true;
        team[0].fainted = (activeMon.hp <= 0 || activeMon.state == PokemonState::Fainted);

        for (int i = 1; i < HudState::TEAM_SIZE; ++i) {
            team[i].name    = "Reserva " + std::to_string(i + 1);
            team[i].hp      = 100;
            team[i].hpMax   = 100;
            team[i].present = true;
            team[i].active  = false;
            team[i].fainted = false;
        }
    };

    fillTeam(st.playerTeam, player);
    fillTeam(st.opponentTeam, opponent);
    return st;
}

}  // namespace

// -----------------------------------------------------------------------------
// Pontos de entrada públicos da HUD
// -----------------------------------------------------------------------------

void Hud::draw(
    const Pokemon& player,
    const Pokemon& opponent,
    const Battle& battle,
    bool paused
) const {
    HudState defaultState = makeDefaultState(player, opponent);
    draw(player, opponent, battle, paused, defaultState);
}

void Hud::draw(
    const Pokemon& player,
    const Pokemon& opponent,
    const Battle& battle,
    bool paused,
    const HudState& state
) const {
    int width = glutGet(GLUT_WINDOW_WIDTH);
    int height = glutGet(GLUT_WINDOW_HEIGHT);

    if (width < 320 || height < 240) return;

    // Preserva todos os atributos OpenGL modificados pela HUD (blending, linhas, profundidade)
    glPushAttrib(GL_ENABLE_BIT |
                 GL_CURRENT_BIT |
                 GL_COLOR_BUFFER_BIT |
                 GL_DEPTH_BUFFER_BIT |
                 GL_TRANSFORM_BIT |
                 GL_POLYGON_BIT |
                 GL_LINE_BIT);

    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_CULL_FACE);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_LINE_SMOOTH);
    glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);

    glDepthMask(GL_FALSE);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    // Projeção ortográfica em pixels (origem no canto inferior esquerdo da janela)
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, width, 0, height, -1, 1);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    // -------------------------------------------------------------------------
    // 1. Placas superiores de HP + bandeja de Pokébolas de cada treinador
    // -------------------------------------------------------------------------
    const float marginX = 20.0f;
    const float topY = static_cast<float>(height) - 98.0f;
    const float panelW = std::clamp((static_cast<float>(width) - marginX * 2.0f - 60.0f) * 0.45f,
                                    240.0f, 355.0f);

    drawPokemonPlate(player, state.playerTeam, marginX, topY, panelW, true);
    drawPokemonPlate(opponent, state.opponentTeam,
                     static_cast<float>(width) - marginX - panelW, topY, panelW, false);

    // -------------------------------------------------------------------------
    // 2. Definição do selo, texto narrativo e dicas conforme o estado da batalha
    // -------------------------------------------------------------------------
    std::string badgeText;
    Color badgeColor = COL_PLAYER_ACC;
    std::string message;

    if (state.menuMode == HudMenuMode::ForcedSwitch) {
        badgeText  = "TROCA OBRIGATÓRIA";
        badgeColor = COL_GOLD;
        message    = player.name + " desmaiou! Escolha o próximo Pokémon.";
    } else if (battle.getState() == BattleState::Finished) {
        bool won   = (opponent.hp <= 0);
        badgeText  = won ? "VITÓRIA" : "DERROTA";
        badgeColor = won ? COL_GOLD : COL_OPPONENT_ACC;
        message    = won
            ? "Você venceu a batalha! Pressione R para reiniciar."
            : "Seu time foi derrotado! Pressione R para reiniciar.";
    } else if (battle.getState() == BattleState::Fainting) {
        badgeText  = "K.O.";
        badgeColor = COL_OPPONENT_ACC;
        message    = (opponent.hp <= 0 ? opponent.name : player.name) + " desmaiou!";
    } else if (paused) {
        badgeText  = "PAUSADO";
        badgeColor = COL_TEXT_MUTED;
        message    = "Jogo pausado. Pressione ESPAÇO para continuar.";
    } else if (battle.getState() == BattleState::Switching) {
        badgeText  = "TROCA";
        badgeColor = COL_SWITCH_EDGE;
        message    = "Trocando de Pokémon...";
    } else if (battle.isBusy()) {
        badgeText  = battle.isPlayerTurn() ? "SEU ATAQUE" : "TURNO DO OPONENTE";
        badgeColor = battle.isPlayerTurn() ? COL_PLAYER_ACC : COL_OPPONENT_ACC;
        message    = battle.isPlayerTurn()
            ? (player.name + " está atacando!")
            : (opponent.name + " está atacando!");
    } else if (state.menuMode == HudMenuMode::Switch) {
        badgeText  = "TROCAR POKÉMON";
        badgeColor = COL_SWITCH_EDGE;
        message    = "Escolha qual Pokémon do time vai entrar na arena.";
    } else {
        badgeText  = "SEU TURNO";
        badgeColor = COL_PLAYER_ACC;
        message    = "O que " + player.name + " vai fazer?";
    }

    if (!state.customMessage.empty()) {
        message = state.customMessage;
    }

    std::string hintText;
    if (state.menuMode == HudMenuMode::ForcedSwitch) {
        hintText = "[1-" + std::to_string(HudState::TEAM_SIZE) + "] Enviar próximo Pokémon";
    } else if (state.menuMode == HudMenuMode::Switch) {
        hintText = "[1-" + std::to_string(HudState::TEAM_SIZE) + "] Trocar   |   [T] Voltar aos golpes";
    } else {
        hintText = "[1-4] Golpes   |   [T] Trocar   |   [R] Reiniciar";
    }

    // -------------------------------------------------------------------------
    // 3. Console inferior: caixa de diálogo (esquerda) + ações/troca (direita)
    // -------------------------------------------------------------------------
    const float consoleW = std::min(960.0f, static_cast<float>(width) - 32.0f);
    const float consoleH = 154.0f;
    const float consoleX = (static_cast<float>(width) - consoleW) * 0.5f;
    const float consoleY = 16.0f;
    constexpr float gap  = 12.0f;

    const float leftW  = consoleW * 0.39f;
    const float rightW = consoleW - leftW - gap;

    drawDialogueBox(consoleX, consoleY, leftW, consoleH,
                    badgeText, badgeColor, message, hintText);

    const bool canAct = !battle.isBusy() &&
                        !paused &&
                        battle.getState() != BattleState::Finished &&
                        battle.isPlayerTurn();

    if (state.menuMode == HudMenuMode::Moves) {
        drawMovesPanel(consoleX + leftW + gap, consoleY, rightW, consoleH,
                       player, state.playerTeam, canAct);
    } else {
        drawSwitchPanel(consoleX + leftW + gap, consoleY, rightW, consoleH,
                        state.playerTeam,
                        state.menuMode == HudMenuMode::ForcedSwitch,
                        state.highlightedSlot);
    }

    // Restaura matrizes e atributos do OpenGL para não interferir na cena 3D
    glPopMatrix();

    glMatrixMode(GL_PROJECTION);
    glPopMatrix();

    glMatrixMode(GL_MODELVIEW);
    glPopAttrib();
}

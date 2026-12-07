/*
 * MoveData.cpp - AQUI SE DEFINEM OS GOLPES.
 *
 * Para criar um golpe novo, acrescente uma linha em defineAllMoves():
 *
 *   projectile(v, "id", "Nome na HUD", Type::Fire, dano, {r, g, b}, tamanho);
 *
 * Cada função (melee, projectile, bolt, shockwave) já devolve o golpe com valores
 * razoáveis. Para ajustar um detalhe, mexa no que ela devolve:
 *
 *   projectile(v, "flamethrower", "Lança-chamas", Type::Fire, 40, {1.0f, 0.45f, 0.08f}, 0.32f).trail = true;
 *
 * Campos que se pode ajustar: animation, minDuration, launchAt, impactAt, glow,
 * size, arc, grows, trail (veja MoveData.hpp). Depois é só listar o id do golpe
 * nos 4 golpes de um Pokémon em Species.cpp.
 */
#include "game/MoveData.hpp"

#include <iostream>

namespace {

using Moves = std::vector<MoveDef>;

// Valores iniciais de cada tipo de golpe
MoveDef& add(Moves& v, MoveKind kind, const char* id, const char* name, Type type, int damage, Rgb color) {
    v.emplace_back();
    MoveDef& m = v.back();
    m.id = id;
    m.name = name;
    m.type = type;
    m.baseDamage = damage;
    m.kind = kind;
    m.color = color;
    m.glow = color;
    return m;
}

// Investida: avança até o alvo; 'color' é a cor do clarão do impacto
MoveDef& melee(Moves& v, const char* id, const char* name, Type type, int damage, Rgb color) {
    MoveDef& m = add(v, MoveKind::Melee, id, name, type, damage, color);
    m.animation = "Attack 1";
    m.launchAt = 0.0f;
    m.impactAt = 0.55f;
    m.size = 0.5f;
    return m;
}

// Esfera em curva de Bézier; 'size' é o raio
MoveDef& projectile(Moves& v, const char* id, const char* name, Type type, int damage, Rgb color, float size) {
    MoveDef& m = add(v, MoveKind::Projectile, id, name, type, damage, color);
    m.animation = "Attack 2";
    m.minDuration = 1.6f;
    m.launchAt = 0.20f;
    m.impactAt = 0.75f;
    m.size = size;
    return m;
}

// Raio vindo do céu; 'size' é a abertura do zigue-zague
MoveDef& bolt(Moves& v, const char* id, const char* name, Type type, int damage, Rgb color, float size) {
    MoveDef& m = add(v, MoveKind::Bolt, id, name, type, damage, color);
    m.animation = "Attack 2";
    m.minDuration = 1.6f;
    m.launchAt = 0.25f;
    m.impactAt = 0.55f;
    m.size = size;
    return m;
}

// Anéis de choque pelo chão; 'size' é o tamanho do clarão no impacto
MoveDef& shockwave(Moves& v, const char* id, const char* name, Type type, int damage, Rgb color, float size) {
    MoveDef& m = add(v, MoveKind::Shockwave, id, name, type, damage, color);
    m.animation = "Attack 2";
    m.minDuration = 1.8f;
    m.launchAt = 0.25f;
    m.impactAt = 0.70f;
    m.size = size;
    return m;
}

void defineAllMoves(Moves& v) {
    // ---------------------------------------------------------------------
    // Investidas (Melee): id, nome, tipo, dano, cor do clarão
    // ---------------------------------------------------------------------
    melee(v, "tackle",       "Investida",           Type::Normal,   20, {0.95f, 0.95f, 0.95f});
    melee(v, "quick_attack", "Ataque Rápido",       Type::Normal,   25, {0.95f, 0.95f, 0.70f}).impactAt = 0.45f;
    melee(v, "body_slam",    "Pancada Corporal",    Type::Normal,   35, {0.95f, 0.85f, 0.70f}).size = 0.7f;
    melee(v, "dragon_claw",  "Garra de Dragão",     Type::Dragon,   35, {0.45f, 0.35f, 1.00f});
    melee(v, "wing_attack",  "Ataque de Asa",       Type::Flying,   30, {0.60f, 0.75f, 1.00f});
    melee(v, "crunch",       "Mordida",             Type::Dark,     35, {0.55f, 0.40f, 0.70f});
    melee(v, "close_combat", "Combate Corpo a Corpo", Type::Fighting, 45, {1.00f, 0.35f, 0.25f}).size = 0.7f;
    melee(v, "iron_head",    "Cabeça de Ferro",     Type::Steel,    35, {0.75f, 0.82f, 0.90f});
    melee(v, "play_rough",   "Brincadeira Bruta",   Type::Fairy,    40, {1.00f, 0.65f, 0.90f});

    // ---------------------------------------------------------------------
    // Projéteis (Projectile): id, nome, tipo, dano, cor, raio
    // ---------------------------------------------------------------------
    projectile(v, "energy_pulse", "Pulso de Energia", Type::Normal,   30, {0.10f, 0.60f, 1.00f}, 0.25f);
    projectile(v, "hyper_beam",   "Hiper Raio",       Type::Normal,   50, {1.00f, 0.95f, 0.80f}, 0.45f).grows = true;
    projectile(v, "flamethrower", "Lança-chamas",     Type::Fire,     40, {1.00f, 0.45f, 0.08f}, 0.32f).trail = true;
    projectile(v, "water_pulse",  "Pulso d'Água",     Type::Water,    35, {0.20f, 0.55f, 1.00f}, 0.30f);
    projectile(v, "hydro_pump",   "Hidrobomba",       Type::Water,    45, {0.15f, 0.45f, 1.00f}, 0.42f).trail = true;
    projectile(v, "shadow_ball",  "Bola Sombria",     Type::Ghost,    40, {0.50f, 0.20f, 0.80f}, 0.34f).grows = true;
    projectile(v, "dark_pulse",   "Pulso Sombrio",    Type::Dark,     35, {0.30f, 0.15f, 0.45f}, 0.30f).trail = true;
    projectile(v, "dragon_pulse", "Pulso do Dragão",  Type::Dragon,   40, {0.35f, 0.30f, 1.00f}, 0.32f).trail = true;
    projectile(v, "aura_sphere",  "Esfera de Aura",   Type::Fighting, 40, {0.20f, 0.55f, 1.00f}, 0.30f).grows = true;
    projectile(v, "flash_cannon", "Canhão de Aço",    Type::Steel,    40, {0.85f, 0.90f, 0.95f}, 0.28f).arc = 0.6f;
    projectile(v, "moonblast",    "Raio Lunar",       Type::Fairy,    40, {1.00f, 0.60f, 0.90f}, 0.32f).grows = true;
    projectile(v, "sludge_bomb",  "Bomba de Lodo",    Type::Poison,   35, {0.65f, 0.20f, 0.75f}, 0.30f).arc = 2.2f;
    projectile(v, "psychic",      "Psíquico",         Type::Psychic,  40, {1.00f, 0.35f, 0.65f}, 0.30f).grows = true;
    projectile(v, "rock_throw",   "Lançar Pedra",     Type::Rock,     35, {0.55f, 0.45f, 0.30f}, 0.36f).arc = 2.4f;

    // ---------------------------------------------------------------------
    // Raios (Bolt): id, nome, tipo, dano, cor, abertura do zigue-zague
    // ---------------------------------------------------------------------
    bolt(v, "thunderbolt", "Relâmpago", Type::Electric, 35, {1.00f, 0.95f, 0.30f}, 0.5f);
    bolt(v, "thunder",     "Trovão",    Type::Electric, 45, {1.00f, 1.00f, 0.80f}, 0.8f).glow = {0.40f, 0.60f, 1.00f};

    // ---------------------------------------------------------------------
    // Ondas de choque (Shockwave): id, nome, tipo, dano, cor, tamanho do clarão
    // ---------------------------------------------------------------------
    shockwave(v, "earthquake", "Terremoto", Type::Ground, 45, {0.80f, 0.60f, 0.30f}, 0.5f).glow = {1.00f, 0.75f, 0.35f};

    // ---------------------------------------------------------------------
    // Ajustes de cor do brilho (halo) de alguns projéteis
    // ---------------------------------------------------------------------
    auto setGlow = [&v](const char* id, Rgb glow) {
        for (MoveDef& m : v) {
            if (m.id == id) m.glow = glow;
        }
    };
    setGlow("dark_pulse",   {0.60f, 0.30f, 0.90f});
    setGlow("dragon_pulse", {0.40f, 0.90f, 0.95f});
    setGlow("aura_sphere",  {0.50f, 0.90f, 1.00f});
    setGlow("rock_throw",   {0.70f, 0.55f, 0.35f});
}

Moves& registry() {
    static Moves moves = [] {
        Moves v;
        v.reserve(64);   // os ponteiros devolvidos por findMove() precisam continuar válidos
        defineAllMoves(v);
        return v;
    }();
    return moves;
}

}  // namespace

const std::vector<MoveDef>& allMoves() {
    return registry();
}

const MoveDef* findMove(const std::string& id) {
    for (const MoveDef& m : registry()) {
        if (m.id == id) return &m;
    }
    return nullptr;
}

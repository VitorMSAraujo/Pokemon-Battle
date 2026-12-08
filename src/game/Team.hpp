/*
 * Team.hpp - Time de até 6 Pokémon de um lado da batalha.
 *
 * Guarda os Pokémon carregados, qual está em campo (o "ativo") e responde às
 * perguntas da batalha: quem ainda pode lutar? para quem dá para trocar?
 * Só o Pokémon ativo é atualizado e desenhado; os da reserva ficam parados.
 */
#pragma once

#include <string>
#include <vector>

#include "game/Pokemon.hpp"

class Team {
public:
    static constexpr int SIZE = 3;   // Pokémon por time (a HUD usa HudState::TEAM_SIZE, mantenha igual)

    // Carrega os Pokémon (um .glb por caminho, até SIZE). Devolve false se algum falhar.
    bool load(const std::vector<std::string>& paths);
    void unload();

    int size() const { return static_cast<int>(members.size()); }
    int activeIndex() const { return activeIdx; }

    Pokemon& active() { return members[activeIdx]; }
    const Pokemon& active() const { return members[activeIdx]; }
    Pokemon& at(int i) { return members[i]; }
    const Pokemon& at(int i) const { return members[i]; }

    // Pokémon que ainda tem vida?
    bool isAlive(int i) const { return i >= 0 && i < size() && members[i].hp > 0; }
    int aliveCount() const;
    bool hasAlive() const { return aliveCount() > 0; }

    // Dá para trocar para o slot i? (existe, está vivo e não é o que já está em campo)
    bool canSwitchTo(int i) const { return isAlive(i) && i != activeIdx; }
    bool hasBench() const;      // existe alguém na reserva que possa entrar?
    int nextAlive() const;      // primeiro Pokémon vivo fora de campo (-1 se não houver)

    void setActive(int i) { if (i >= 0 && i < size()) activeIdx = i; }

    // Posição e direção de todos os membros (o ativo aparece onde os outros ficariam).
    void place(const Vec3& position, const Vec3& rotation);

    // Nova batalha: vida cheia para todos e o primeiro Pokémon em campo.
    void resetAll();

private:
    std::vector<Pokemon> members;
    int activeIdx{0};
};

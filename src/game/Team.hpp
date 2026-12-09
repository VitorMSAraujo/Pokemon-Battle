/*
 * Team.hpp - Gerencia a equipe de Pokémon de um lado da batalha.
 *
 * Controla o carregamento e liberação dos modelos na GPU, rastreia qual Pokémon
 * está ativo em campo e consulta disponibilidade para trocas e condição de derrota.
 */
#pragma once

#include <string>
#include <vector>

#include "game/Pokemon.hpp"

class Team {
public:
    static constexpr int SIZE = 3;   // Número de Pokémon por time (sincronizado com HudState::TEAM_SIZE)

    // Carrega os modelos .glb da equipe (até SIZE). Retorna false se algum falhar.
    bool load(const std::vector<std::string>& paths);

    // Libera os recursos de GPU de todos os Pokémon do time
    void unload();

    int size() const { return static_cast<int>(members.size()); }
    int activeIndex() const { return activeIdx; }

    // Acesso ao Pokémon ativo em campo ou a um membro específico pelo índice
    Pokemon& active() { return members[activeIdx]; }
    const Pokemon& active() const { return members[activeIdx]; }
    Pokemon& at(int i) { return members[i]; }
    const Pokemon& at(int i) const { return members[i]; }

    // Consultas de estado de combate da equipe
    bool isAlive(int i) const { return i >= 0 && i < size() && members[i].hp > 0; }
    int aliveCount() const;
    bool hasAlive() const { return aliveCount() > 0; }

    // Verifica se é possível trocar para o slot i (existe, está vivo e não está em campo)
    bool canSwitchTo(int i) const { return isAlive(i) && i != activeIdx; }
    bool hasBench() const;      // Retorna true se houver algum Pokémon vivo na reserva
    int nextAlive() const;      // Retorna o índice do próximo Pokémon vivo fora de campo (-1 se não houver)

    void setActive(int i) { if (i >= 0 && i < size()) activeIdx = i; }

    // Define a posição e orientação espacial de todos os membros do time na arena (prática 02)
    void place(const Vec3& position, const Vec3& rotation);

    // Restaura vida cheia e estado inicial de todos os membros para uma nova batalha
    void resetAll();

private:
    std::vector<Pokemon> members; // Lista dos Pokémon carregados na equipe
    int activeIdx{0};             // Índice do Pokémon atualmente em campo
};

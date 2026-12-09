#include "game/Team.hpp"

// Carrega sequencialmente os modelos .glb dos membros da equipe
bool Team::load(const std::vector<std::string>& paths) {
    unload();
    members.reserve(SIZE);

    for (const std::string& path : paths) {
        if (size() >= SIZE) break;

        members.emplace_back();
        if (!members.back().load(path)) {
            members.pop_back();
            return false;
        }
    }

    activeIdx = 0;
    return !members.empty();
}

// Libera texturas e buffers da GPU antes do encerramento do contexto OpenGL
void Team::unload() {
    for (Pokemon& p : members) p.unload();
    members.clear();
    activeIdx = 0;
}

// Conta quantos Pokémon da equipe ainda possuem HP > 0
int Team::aliveCount() const {
    int n = 0;
    for (const Pokemon& p : members) {
        if (p.hp > 0) ++n;
    }
    return n;
}

bool Team::hasBench() const {
    return nextAlive() >= 0;
}

// Encontra o primeiro Pokémon vivo na reserva para entrada automática ou consulta
int Team::nextAlive() const {
    for (int i = 0; i < size(); ++i) {
        if (i != activeIdx && members[i].hp > 0) return i;
    }
    return -1;
}

// Aplica a posição e orientação inicial de batalha a todos os Pokémon do time (prática 02)
void Team::place(const Vec3& position, const Vec3& rotation) {
    for (Pokemon& p : members) {
        p.transform.position = position;
        p.transform.rotation = rotation;
    }
}

// Reinicia todos os membros para uma nova partida
void Team::resetAll() {
    for (Pokemon& p : members) p.resetBattleState();
    activeIdx = 0;
}

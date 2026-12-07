#include "game/Team.hpp"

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

void Team::unload() {
    for (Pokemon& p : members) p.unload();   // libera a GPU enquanto o contexto ainda existe
    members.clear();
    activeIdx = 0;
}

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

int Team::nextAlive() const {
    for (int i = 0; i < size(); ++i) {
        if (i != activeIdx && members[i].hp > 0) return i;
    }
    return -1;
}

void Team::place(const Vec3& position, const Vec3& rotation) {
    for (Pokemon& p : members) {
        p.transform.position = position;
        p.transform.rotation = rotation;
    }
}

void Team::resetAll() {
    for (Pokemon& p : members) p.resetBattleState();
    activeIdx = 0;
}

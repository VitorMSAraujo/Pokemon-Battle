#include "game/Pokemon.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <iostream>
#include <map>

namespace {

// Altura de cada Pokémon na cena (em unidades). A chave é o nome do arquivo .glb
// sem a extensão, em minúsculas. Ajuste os valores a olho até ficar bom.
// Pokémon que não estiverem na lista usam ALTURA_PADRAO.
const std::map<std::string, float> ALTURAS = {
    {"pikachu",          0.9f},
    {"mimikyu",          0.8f},
    {"lucario",          1.6f},
    {"hisuian_samurott", 2.0f},
    {"garchomp",         2.3f},
    {"charizard",        2.4f},
    {"mega_charizard_x", 2.5f},
    {"snorlax",          2.8f},
};
constexpr float ALTURA_PADRAO = 2.0f;

float alturaDaEspecie(const std::string& path) {
    std::string chave = std::filesystem::path(path).stem().string();
    std::transform(chave.begin(), chave.end(), chave.begin(),
                   [](unsigned char c) { return std::tolower(c); });
    auto it = ALTURAS.find(chave);
    return it != ALTURAS.end() ? it->second : ALTURA_PADRAO;
}

// "hisuian_samurott.glb" -> "Hisuian Samurott"
std::string nomeBonito(const std::string& path) {
    std::string nome = std::filesystem::path(path).stem().string();
    bool maiuscula = true;
    for (char& c : nome) {
        if (c == '_' || c == '-') {
            c = ' ';
            maiuscula = true;
        } else if (maiuscula) {
            c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
            maiuscula = false;
        }
    }
    return nome;
}

}  // namespace

bool Pokemon::load(const std::string& path) {
    auto novo = std::make_unique<Model>();
    if (!novo->loadFile(path)) return false;
    novo->initGLResources();

    std::string nomeNovo = nomeBonito(path);
    std::cout << "\nCarregando " << nomeNovo << " (" << path << ")\n";
    novo->printSummary(nomeNovo);

    // Animação inicial: "idle" se existir; senão a primeira
    int idx = novo->findAnimationByName("idle");
    if (idx < 0) idx = 0;
    if (!novo->selectAnimation(idx)) {
        std::cout << "  aviso: o modelo não tem animações (fica parado na pose original)\n";
    }
    novo->update(0.0f);

    // Normaliza o tamanho: altura própria de cada espécie e pés em y = 0
    Vec3 mn, mx;
    float novaEscala = 1.0f;
    Vec3 novoPivot{0.0f, 0.0f, 0.0f};
    if (novo->computeBounds(mn, mx) && (mx.y - mn.y) > 1e-4f) {
        novaEscala = alturaDaEspecie(path) / (mx.y - mn.y);
        novoPivot = {(mn.x + mx.x) * 0.5f, mn.y, (mn.z + mx.z) * 0.5f};
        std::cout << "  altura original: " << (mx.y - mn.y) << " -> escala aplicada: " << novaEscala << "\n";
    } else {
        std::cout << "  aviso: não foi possível medir o modelo; usando escala 1\n";
    }

    // Só agora troca o modelo (se algo falhou antes, o anterior continua intacto)
    model = std::move(novo);
    name = nomeNovo;
    baseScale = novaEscala;
    pivot = novoPivot;
    animTime = 0.0f;
    animationLoop = true;

    // Inicializa os dados de batalha
    hpMax = 100;
    hp = hpMax;
    state = PokemonState::Idle;

    // Golpes iniciais do Pokémon
    moves = {
        {"Investida", "Normal", 20, {}},
        {"Pulso de Energia", "Normal", 30, {}}
    };
    std::cout << "\nDados de batalha:\n";
    std::cout << "Pokemon: " << name << "\n";
    std::cout << "HP: " << hp << "/" << hpMax << "\n";

    for (const auto& move : moves) {
        std::cout << "Golpe: " << move.name
                << " | Dano: " << move.baseDamage
                << "\n";
    }

    return true;
}

void Pokemon::update(float dt) {
    if (!model) return;

    animTime += dt;

    // Retorna ao repouso quando uma animacao nao repetitiva termina
    if (!animationLoop && animTime >= model->getDuration()) {
        animationLoop = true;

        if (!playAnimation("Battle Idle")) {
            playAnimation("Idle");
        }
    }

    model->update(animTime);
}

// Posiciona o modelo: transform do mundo, depois normalização de escala e pivô.
// (o OpenGL aplica as chamadas de baixo para cima nos vértices: primeiro o pivô.)
void Pokemon::applyPlacement() const {
    transform.apply();
    glScalef(baseScale, baseScale, baseScale);
    glTranslatef(-pivot.x, -pivot.y, -pivot.z);
}
bool Pokemon::playAnimation(const std::string& animation, bool loop) {
    if (!model) return false;

    int idx = model->findAnimationByName(animation);

    if (idx < 0) {
        std::cout << "Animacao nao encontrada: " << animation << "\n";
        return false;
    }

    selectAnimation(idx);
    animationLoop = loop;

    return true;
}

void Pokemon::drawOpaque() const {
    if (!model || state == PokemonState::Fainted) return;
    glPushMatrix();
        applyPlacement();
        model->drawOpaque();
    glPopMatrix();
}

void Pokemon::drawTranslucent() const {
    if (!model || state == PokemonState::Fainted) return;
    glPushMatrix();
        applyPlacement();
        model->drawTranslucent();
    glPopMatrix();
}

void Pokemon::selectAnimation(int idx) {
    if (!model) return;
    int n = model->getAnimationCount();
    if (n <= 0) return;
    idx = ((idx % n) + n) % n;
    animTime = 0.0f;
    animationLoop = true;
    model->selectAnimation(idx);
    model->update(0.0f);
}

void Pokemon::restartAnimation() {
    if (!model) return;
    animTime = 0.0f;
    model->update(0.0f);
}

int Pokemon::animationCount() const { return model ? model->getAnimationCount() : 0; }
int Pokemon::animationIndex() const { return model ? model->getCurrentAnimationIndex() : -1; }
const char* Pokemon::animationName() const { return model ? model->getCurrentAnimName() : "-"; }
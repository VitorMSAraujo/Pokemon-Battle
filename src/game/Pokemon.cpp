#include "game/Pokemon.hpp"

#include <cctype>
#include <filesystem>
#include <iostream>

namespace {

// Altura (em unidades da cena) que todos os Pokémon passam a ter.
constexpr float ALTURA_ALVO = 2.0f;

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

    // Normaliza o tamanho: mesma altura para todos e pés em y = 0
    Vec3 mn, mx;
    float novaEscala = 1.0f;
    Vec3 novoPivot{0.0f, 0.0f, 0.0f};
    if (novo->computeBounds(mn, mx) && (mx.y - mn.y) > 1e-4f) {
        novaEscala = ALTURA_ALVO / (mx.y - mn.y);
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
    return true;
}

void Pokemon::update(float dt) {
    if (!model) return;
    animTime += dt;
    model->update(animTime);
}

// Posiciona o modelo: transform do mundo, depois normalização de escala e pivô.
// (o OpenGL aplica as chamadas de baixo para cima nos vértices: primeiro o pivô.)
void Pokemon::applyPlacement() const {
    transform.apply();
    glScalef(baseScale, baseScale, baseScale);
    glTranslatef(-pivot.x, -pivot.y, -pivot.z);
}

void Pokemon::drawOpaque() const {
    if (!model) return;
    glPushMatrix();
        applyPlacement();
        model->drawOpaque();
    glPopMatrix();
}

void Pokemon::drawTranslucent() const {
    if (!model) return;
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

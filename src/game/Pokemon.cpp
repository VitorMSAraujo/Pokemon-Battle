#include "game/Pokemon.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <iostream>

#include "game/MoveData.hpp"
#include "game/Species.hpp"

namespace {

// Altura padrão (em unidades de mundo) usada por Pokémon fora da tabela Species.cpp
constexpr float ALTURA_PADRAO = 2.0f;

// Converte o nome do arquivo ("hisuian_samurott.glb") em nome legível ("Hisuian Samurott")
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

// -----------------------------------------------------------------------------
// Carregamento do modelo .glb, texturas (prática 05) e normalização de escala (prática 02)
// -----------------------------------------------------------------------------
bool Pokemon::load(const std::string& path) {
    auto novo = std::make_unique<Model>();
    if (!novo->loadFile(path)) return false;
    novo->initGLResources(); // Cria as texturas 2D na GPU (prática 05)

    // Dados do Pokémon vêm da tabela de Species.cpp (pelo nome do arquivo)
    const Species* especie = findSpecies(keyFromPath(path));
    if (!especie) {
        std::cout << "  aviso: \"" << keyFromPath(path) << "\" não está em Species.cpp; "
                     "usando dados padrão (golpes genéricos)\n";
    }
    std::string nomeNovo = especie ? especie->name : nomeBonito(path);
    std::cout << "\nCarregando " << nomeNovo << " (" << path << ")\n";
    novo->printSummary(nomeNovo);

    // Animação inicial: "idle" se existir; senão a primeira disponível
    int idx = novo->findAnimationByName("idle");
    if (idx < 0) idx = 0;
    if (!novo->selectAnimation(idx)) {
        std::cout << "  aviso: o modelo não tem animações (fica parado na pose original)\n";
    }
    novo->update(0.0f);

    // Normaliza o tamanho pela bounding box: altura própria de cada espécie e pés em y = 0 (prática 02)
    Vec3 mn, mx;
    float novaEscala = 1.0f;
    Vec3 novoPivot{0.0f, 0.0f, 0.0f};
    if (novo->computeBounds(mn, mx) && (mx.y - mn.y) > 1e-4f) {
        novaEscala = (especie ? especie->height : ALTURA_PADRAO) / (mx.y - mn.y);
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

    // Inicializa os dados de batalha (tipos, vida e golpes vêm de Species.cpp)
    type1 = especie ? especie->type1 : Type::Normal;
    type2 = especie ? especie->type2 : Type::None;
    hpMax = especie ? especie->hp : 100;
    hp = hpMax;
    state = PokemonState::Idle;

    // Golpes nas teclas 1 a 4. Sem espécie cadastrada, usa dois golpes genéricos.
    moves.clear();
    auto addMove = [this](const std::string& id) {
        const MoveDef* def = findMove(id);
        if (!def) return;
        Move m;
        m.name = def->name;
        m.type = typeName(def->type);
        m.baseDamage = def->baseDamage;
        m.def = def;
        moves.push_back(m);
    };
    if (especie) {
        for (const char* id : especie->moves) addMove(id);
    } else {
        addMove("tackle");
        addMove("energy_pulse");
    }

    std::cout << "\nDados de batalha:\n";
    std::cout << "Pokemon: " << name << " (" << typeName(type1)
              << (type2 != Type::None ? std::string(" / ") + typeName(type2) : std::string()) << ")\n";
    std::cout << "HP: " << hp << "/" << hpMax << "\n";

    for (const auto& move : moves) {
        std::cout << "Golpe: " << move.name
                  << " | Tipo: " << move.type
                  << " | Dano: " << move.baseDamage
                  << "\n";
    }

    return true;
}

void Pokemon::update(float dt) {
    if (!model) return;

    animTime += dt;

    // Retorna ao repouso quando uma animação não repetitiva (ataque, dano) termina
    if (!animationLoop && animTime >= model->getDuration()) {
        animationLoop = true;

        if (!playAnimation("Battle Idle")) {
            playAnimation("Idle");
        }
    }

    model->update(animTime);
}

// Posiciona o modelo na arena: transform do mundo, depois normalização de escala e pivô (prática 02).
// (O OpenGL aplica as transformações em ordem inversa aos vértices: primeiro centraliza o pivô.)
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

void Pokemon::playIdle() {
    if (!playAnimation("Battle Idle")) {
        playAnimation("Idle");
    }
}

void Pokemon::resetBattleState() {
    hp = hpMax;
    state = PokemonState::Idle;
    transform.scale = {1.0f, 1.0f, 1.0f};
    playIdle();
}

// Desenha a silhueta preta usada na projeção de sombra planar no piso (prática 02 e 03)
void Pokemon::drawShadow() const {
    if (!model || state == PokemonState::Fainted) return;
    glPushMatrix();
        applyPlacement();
        model->drawSilhouette();
    glPopMatrix();
}

// Passe 1: desenha as malhas sólidas/opacas do modelo isolando a matriz (prática 02 e 03)
void Pokemon::drawOpaque() const {
    if (!model || state == PokemonState::Fainted) return;
    glPushMatrix();
        applyPlacement();
        model->drawOpaque();
    glPopMatrix();
}

// Passe 2: desenha eventuais malhas translúcidas do modelo (prática 03)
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

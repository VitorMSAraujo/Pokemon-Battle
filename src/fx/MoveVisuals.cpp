#include "fx/MoveVisuals.hpp"

#include <GL/glut.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "math/Bezier.hpp"

namespace {

constexpr float PI = 3.14159265f;

// Limita o valor ao intervalo [0, 1]
float clamp01(float x) { return std::clamp(x, 0.0f, 1.0f); }

// Interpolação Hermite cúbica (Smoothstep) para suavizar transições de escala e brilho
float smooth(float x) {
    x = clamp01(x);
    return x * x * (3.0f - 2.0f * x);
}

// Número pseudo-aleatório determinístico entre 0 e 1 baseado em dois inteiros
// (faz o raio "tremular" ao variar a semente ao longo do tempo).
float hash01(int a, int b) {
    std::uint32_t h = static_cast<std::uint32_t>(a) * 73856093u ^ static_cast<std::uint32_t>(b) * 19349663u;
    h ^= h >> 13;
    h *= 0x5bd1e995u;
    h ^= h >> 15;
    return static_cast<float>(h & 0xFFFFu) / 65535.0f;
}

// Guarda e restaura automaticamente os estados do OpenGL em cada passe de desenho (prática 03).
class GlScope {
public:
    explicit GlScope(bool translucent) {
        glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_COLOR_BUFFER_BIT |
                     GL_DEPTH_BUFFER_BIT | GL_LINE_BIT);
        // Desativa iluminação e texturas para que as cores emissivas dos golpes brilhem puras
        glDisable(GL_LIGHTING);
        glDisable(GL_TEXTURE_2D);
        glEnable(GL_DEPTH_TEST);   // Mantém o teste de oclusão contra arena e Pokémon (prática 03)
        if (translucent) {
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE);   // Blend aditivo: soma brilhos e independe da ordem (prática 03)
            glDepthMask(GL_FALSE);               // Não escreve no Z-Buffer para não ocultar camadas internas (prática 03)
        } else {
            glDisable(GL_BLEND);
            glDepthMask(GL_TRUE);                // Partes opacas gravam profundidade normalmente
        }
    }
    ~GlScope() { glPopAttrib(); }

    GlScope(const GlScope&) = delete;
    GlScope& operator=(const GlScope&) = delete;
};

// ---------------------------------------------------------------------------
// Peças básicas (primitivas 3D e isolamento com pilha de matrizes - prática 02)
// ---------------------------------------------------------------------------

// Desenha uma esfera sólida na posição 'p' isolando a transformação na pilha
void sphereAt(const Vec3& p, float radius, const Rgb& c, float alpha) {
    if (radius <= 0.001f) return;
    glColor4f(c.r, c.g, c.b, alpha);
    glPushMatrix();
        glTranslatef(p.x, p.y, p.z);
        glutSolidSphere(radius, 20, 20);
    glPopMatrix();
}

// Anel deitado no chão (toroide fino girado -90 graus em X) (prática 02)
void groundRing(const Vec3& center, float radius, float thickness, const Rgb& c, float alpha) {
    if (radius <= thickness || alpha <= 0.01f) return;
    glColor4f(c.r, c.g, c.b, alpha);
    glPushMatrix();
        glTranslatef(center.x, 0.06f, center.z);
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
        glutSolidTorus(thickness, radius, 8, 56);
    glPopMatrix();
}

// Clarão que expande e desaparece (p vai de 0 a 1): halo colorido + núcleo branco
void burst(const Vec3& center, float p, const Rgb& color, float size) {
    float radius = size * (0.6f + 2.4f * p);
    float alpha = (1.0f - p) * 0.75f;
    sphereAt(center, radius, color, alpha);
    sphereAt(center, radius * 0.55f, {1.0f, 1.0f, 1.0f}, alpha);
}

// Desenha uma polilinha contínua (GL_LINE_STRIP) com espessura e transparência definidas
void polyline(const std::vector<Vec3>& pts, float width, const Rgb& c, float alpha) {
    glLineWidth(width);
    glColor4f(c.r, c.g, c.b, alpha);
    glBegin(GL_LINE_STRIP);
    for (const Vec3& p : pts) glVertex3f(p.x, p.y, p.z);
    glEnd();
}

// ---------------------------------------------------------------------------
// Projectile: esfera de energia em trajetória de curva de Bézier (prática 06)
// ---------------------------------------------------------------------------
struct ProjectileState {
    bool visible{false};
    bool flying{false};
    Vec3 pos;
    float scale{1.0f};
    float flightT{0.0f};   // Parâmetro t [0..1] ao longo da curva de Bézier
};

// Calcula visibilidade, escala e posição do projétil nas fases de carga e voo
ProjectileState projectileState(const MoveFxContext& c) {
    const MoveDef& d = *c.def;
    ProjectileState s;
    if (c.t >= d.impactAt) return s;   // Após o impacto a esfera desaparece
    s.visible = true;

    if (c.t < d.launchAt) {
        // Carga: a esfera surge no ponto de saída p0 (e cresce gradualmente se 'grows' for true)
        float k = smooth(c.t / std::max(d.launchAt, 0.001f));
        s.pos = c.p0;
        s.scale = d.grows ? (0.2f + 0.8f * k) : (0.7f + 0.3f * k);
    } else {
        // Voo: avalia a posição na curva de Bézier cúbica entre p0 e p3 (prática 06)
        s.flying = true;
        s.flightT = clamp01((c.t - d.launchAt) / std::max(d.impactAt - d.launchAt, 0.001f));
        s.pos = bezier(c.p0, c.p1, c.p2, c.p3, s.flightT);
        s.scale = 1.0f;
    }
    s.scale *= 1.0f + 0.07f * std::sin(c.time * 22.0f);   // Pulsação senoidal contínua
    return s;
}

// Passe 1 (Opaco): desenha o núcleo sólido da esfera de energia (prática 03)
void projectileOpaque(const MoveFxContext& c) {
    ProjectileState s = projectileState(c);
    if (s.visible) sphereAt(s.pos, c.def->size * s.scale, c.def->color, 1.0f);
}

// Passe 2 (Translúcido): desenha aura em duas camadas, rastro na curva de Bézier e clarão de impacto
void projectileTranslucent(const MoveFxContext& c) {
    const MoveDef& d = *c.def;
    ProjectileState s = projectileState(c);

    if (s.visible) {
        float r = d.size * s.scale;
        sphereAt(s.pos, r * 1.8f, d.glow, 0.30f);   // Camada interna de brilho
        sphereAt(s.pos, r * 2.6f, d.glow, 0.12f);   // Camada externa difusa

        // Rastro: amostra 8 pontos anteriores ao longo da mesma curva de Bézier (prática 06)
        if (d.trail && s.flying) {
            for (int i = 1; i <= 8; ++i) {
                float tt = s.flightT - i * 0.035f;
                if (tt < 0.0f) break;
                float fade = 1.0f - i / 9.0f;
                sphereAt(bezier(c.p0, c.p1, c.p2, c.p3, tt), r * (0.25f + 0.75f * fade), d.glow, 0.35f * fade);
            }
        }
    }

    // Impacto: clarão expansivo no destino p3
    if (c.t >= d.impactAt) {
        float len = std::clamp(1.0f - d.impactAt, 0.15f, 0.30f);
        float p = (c.t - d.impactAt) / len;
        if (p < 1.0f) burst(c.p3, p, d.glow, d.size * 1.3f);
    }
}

// ---------------------------------------------------------------------------
// Melee: clarão de impacto direto sobre o alvo
// ---------------------------------------------------------------------------
void meleeTranslucent(const MoveFxContext& c) {
    const MoveDef& d = *c.def;
    if (c.t < d.impactAt) return;
    float p = (c.t - d.impactAt) / 0.25f;
    if (p >= 1.0f) return;
    Vec3 hit = c.target;
    hit.y += 1.0f;
    burst(hit, p, d.color, d.size);
}

// ---------------------------------------------------------------------------
// Bolt: raio elétrico procedural em zigue-zague que cai do céu
// ---------------------------------------------------------------------------

// Gera os vértices do raio interpolando de 'top' a 'bottom' e deslocando X e Z nos pontos internos
std::vector<Vec3> lightningPath(const Vec3& top, const Vec3& bottom, float amplitude,
                                int step, int seed, int segments) {
    std::vector<Vec3> pts;
    pts.reserve(segments + 1);
    for (int i = 0; i <= segments; ++i) {
        float k = static_cast<float>(i) / segments;
        Vec3 p = lerp(top, bottom, k);
        if (i != 0 && i != segments) {   // As extremidades ficam fixas; os pontos internos oscilam
            p.x += (hash01(i + seed * 31, step * 2) - 0.5f) * 2.0f * amplitude;
            p.z += (hash01(i + seed * 31, step * 2 + 1) - 0.5f) * 2.0f * amplitude;
        }
        pts.push_back(p);
    }
    return pts;
}

void boltTranslucent(const MoveFxContext& c) {
    const MoveDef& d = *c.def;
    const float strikeLen = 0.30f;   // Duração da descarga elétrica em fração do tempo total

    if (c.t < d.launchAt) {
        // Carga: faísca oscilando acima do atacante
        float k = smooth(c.t / std::max(d.launchAt, 0.001f));
        Vec3 spark = c.origin;
        spark.y += 1.6f;
        sphereAt(spark, 0.10f + 0.20f * k + 0.04f * std::sin(c.time * 40.0f), d.color, 0.7f);
    } else if (c.t < d.impactAt) {
        // Acúmulo: nuvem carregada se formando no céu sobre o alvo
        float k = smooth((c.t - d.launchAt) / std::max(d.impactAt - d.launchAt, 0.001f));
        Vec3 cloud = c.p3;
        cloud.y = 6.0f;
        float flick = 0.7f + 0.3f * hash01(static_cast<int>(c.time * 30.0f), 7);
        sphereAt(cloud, d.size * (0.5f + 1.5f * k), d.glow, 0.35f * flick);
    }

    if (c.t >= d.impactAt && c.t < d.impactAt + strikeLen) {
        int step = static_cast<int>(c.time * 30.0f);   // Atualiza a geometria ~30 vezes por segundo
        float flick = 0.6f + 0.4f * hash01(step, 99);

        Vec3 bottom = c.p3;
        Vec3 top{bottom.x, 7.0f, bottom.z};
        std::vector<Vec3> main = lightningPath(top, bottom, d.size * 0.6f, step, 0, 12);

        // Dois ramos secundários saindo de vértices intermediários do tronco principal
        std::vector<Vec3> branchA = lightningPath(main[4], {main[4].x + 1.4f, 0.1f, main[4].z - 0.8f}, d.size * 0.4f, step, 1, 6);
        std::vector<Vec3> branchB = lightningPath(main[6], {main[6].x - 1.2f, 0.1f, main[6].z + 1.0f}, d.size * 0.4f, step, 2, 5);

        // Desenha cada ramo em 3 camadas de espessura para simular brilho intenso
        for (const auto* path : {&main, &branchA, &branchB}) {
            polyline(*path, 12.0f, d.glow, 0.18f * flick);    // Brilho externo largo
            polyline(*path, 5.0f, d.color, 0.55f * flick);    // Corpo colorido
            polyline(*path, 2.0f, {1.0f, 1.0f, 1.0f}, 1.0f);  // Núcleo central branco
        }
        sphereAt(bottom, d.size * (1.0f + flick), d.glow, 0.45f * flick);   // Clarão no ponto atingido
    }

    // Depois da descarga: clarão se dissipando no alvo
    float after = (c.t - (d.impactAt + strikeLen)) / 0.2f;
    if (after >= 0.0f && after < 1.0f) burst(c.p3, after, d.glow, d.size * 1.1f);
}

// ---------------------------------------------------------------------------
// Shockwave: anéis de choque pelo chão e detritos arremessados
// ---------------------------------------------------------------------------
float groundDistance(const Vec3& a, const Vec3& b) {
    float dx = b.x - a.x, dz = b.z - a.z;
    return std::sqrt(dx * dx + dz * dz);
}

// Passe 2 (Translúcido): expande 3 anéis concêntricos pelo chão até o alvo
void shockwaveTranslucent(const MoveFxContext& c) {
    const MoveDef& d = *c.def;
    float dist = groundDistance(c.origin, c.target);

    if (c.t < d.launchAt) {
        // Carga: anel luminoso sob o atacante
        float k = smooth(c.t / std::max(d.launchAt, 0.001f));
        groundRing(c.origin, 0.4f + 0.6f * k, 0.06f, d.glow, 0.6f * k);
        return;
    }

    float span = std::max(d.impactAt - d.launchAt, 0.001f);
    float fadeOut = 1.0f - clamp01((c.t - d.impactAt) / std::max(1.0f - d.impactAt, 0.001f));

    for (int k = 0; k < 3; ++k) {   // Três anéis defasados no tempo
        float pr = clamp01((c.t - d.launchAt - k * 0.05f) / span);
        if (pr <= 0.0f) continue;
        float radius = pr * dist * 1.05f + 0.3f;
        float alpha = (0.85f - 0.25f * k) * (1.0f - 0.5f * pr) * fadeOut;
        groundRing(c.origin, radius, 0.10f + 0.04f * k, d.glow, alpha);
        groundRing(c.origin, radius, 0.04f, {1.0f, 1.0f, 1.0f}, alpha * 0.8f);
    }

    if (c.t >= d.impactAt) {
        float p = (c.t - d.impactAt) / 0.30f;
        if (p < 1.0f) burst({c.target.x, 0.5f, c.target.z}, p, d.glow, d.size * 1.4f);
    }
}

// Passe 1 (Opaco): 7 pedras (cubos) arremessadas em arco parabólico ao redor do alvo (prática 02)
void shockwaveOpaque(const MoveFxContext& c) {
    const MoveDef& d = *c.def;
    if (c.t < d.impactAt) return;

    float p = clamp01((c.t - d.impactAt) / std::max(1.0f - d.impactAt, 0.001f));
    glColor3f(0.45f, 0.34f, 0.22f);
    for (int i = 0; i < 7; ++i) {
        float ang = i * (2.0f * PI / 7.0f) + 0.4f;
        float rad = 0.4f + 0.12f * (i % 3);
        float h = 4.0f * p * (1.0f - p) * (1.3f + 0.25f * (i % 4));
        glPushMatrix();
            glTranslatef(c.target.x + std::cos(ang) * rad, 0.1f + h, c.target.z + std::sin(ang) * rad);
            glRotatef(c.time * 180.0f + i * 40.0f, 1.0f, 1.0f, 0.0f);
            glutSolidCube(0.16f + 0.04f * (i % 3));
        glPopMatrix();
    }
}

}

namespace MoveVisuals {

// Passe 1: desenha as partes sólidas do golpe atual (prática 03)
void drawOpaque(const MoveFxContext& ctx) {
    if (!ctx.def) return;
    GlScope scope(false);

    switch (ctx.def->kind) {
        case MoveKind::Projectile: projectileOpaque(ctx); break;
        case MoveKind::Shockwave:  shockwaveOpaque(ctx); break;
        case MoveKind::Melee:
        case MoveKind::Bolt:
            break;   // Só possuem partes translúcidas
    }
}

// Passe 2: desenha as partes luminosas/translúcidas do golpe atual (prática 03)
void drawTranslucent(const MoveFxContext& ctx) {
    if (!ctx.def) return;
    GlScope scope(true);

    switch (ctx.def->kind) {
        case MoveKind::Melee:      meleeTranslucent(ctx); break;
        case MoveKind::Projectile: projectileTranslucent(ctx); break;
        case MoveKind::Bolt:       boltTranslucent(ctx); break;
        case MoveKind::Shockwave:  shockwaveTranslucent(ctx); break;
    }
}

// Clarão luminoso na saída e entrada durante a troca de Pokémon (prática 03)
void drawSwitchFlash(const Vec3& center, float progress, const Rgb& color) {
    GlScope scope(true);
    burst(center, clamp01(progress), color, 0.9f);
}

}
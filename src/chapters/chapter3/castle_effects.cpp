#include <GL/freeglut.h>
#include <cmath>
#include <vector>

#include "chapters/chapter3/castle_effects.h"
#include "chapters/chapter3/castle_layout.h"
#include "chapters/chapter3/castle_state.h"
#include "shared/paper.h"

using namespace pl;
using namespace castle;

namespace castle_fx
{
struct Star { float x, y, r, ph, sp; };
static Star g_star[70];
static fx::ParticleSystem g_ps;
struct Flame { float x, y, vx, vy, life, size; };
static std::vector<Flame> g_flame;
struct Rip { float x, y, t; };
static std::vector<Rip> g_rip;
struct Conf { float x, y, vx, vy, rot, vr, life, size; Col c; };
static std::vector<Conf> g_conf;
struct Shoot { float x, y, t; bool on; };
static Shoot g_shoot = { 0, 0, 0, false };
static float g_moon = 0.0f, g_t = 0.0f, g_shootTimer = 9.0f;
// portal orbiters
static float g_orb = 0.0f;

fx::ParticleSystem& particles() { return g_ps; }

void init()
{
    g_ps.clear(); g_flame.clear(); g_rip.clear(); g_conf.clear();
    g_moon = 0; g_t = 0; g_shoot.on = false; g_shootTimer = 9.0f; g_orb = 0;
    seedRandom(303);
    for (int i = 0; i < 70; i++)
    {
        g_star[i].x = rnd(-20, 1020); g_star[i].y = rnd(300, 620);
        g_star[i].r = rnd(1.2f, 3.2f); g_star[i].ph = rnd(0, 6.28f); g_star[i].sp = rnd(0.8f, 2.6f);
    }
}

void pulseMoon() { g_moon = 1.0f; }
float moonPulse() { return g_moon; }
void shootingStar() { if (g_shoot.on) return; g_shoot.on = true; g_shoot.t = 0; g_shoot.x = rnd(250, 700); g_shoot.y = rnd(500, 570); }
void ripple(float x, float y) { Rip r; r.x = x; r.y = y; r.t = 0; g_rip.push_back(r); }

void update(float dt)
{
    g_t += dt;
    g_ps.update(dt);
    g_orb += dt * (0.8f + 1.6f * st().portal);
    if (g_moon > 0) g_moon = std::max(0.0f, g_moon - dt * 0.7f);
    g_shootTimer -= dt;
    if (g_shootTimer <= 0 && !g_shoot.on) { shootingStar(); g_shootTimer = rnd(11.0f, 18.0f); }
    if (g_shoot.on) { g_shoot.t += dt; if (g_shoot.t > 1.1f) g_shoot.on = false; }
    for (size_t i = 0; i < g_flame.size();)
    {
        Flame& f = g_flame[i];
        f.life -= dt; f.x += f.vx * dt; f.y += f.vy * dt; f.vy += 30.0f * dt; f.size += dt * 14.0f;
        if (f.life <= 0) { g_flame[i] = g_flame.back(); g_flame.pop_back(); } else i++;
    }
    for (size_t i = 0; i < g_rip.size();)
    { g_rip[i].t += dt; if (g_rip[i].t > 1.5f) { g_rip[i] = g_rip.back(); g_rip.pop_back(); } else i++; }
    for (size_t i = 0; i < g_conf.size();)
    {
        Conf& c = g_conf[i];
        c.life += dt; c.vy -= 60.0f * dt; if (c.vy < -70.0f) c.vy = -70.0f;
        c.x += (c.vx + std::sin(c.life * 4.0f + c.rot) * 20.0f) * dt; c.y += c.vy * dt; c.rot += c.vr * dt;
        if (c.life > 6.0f || c.y < B - 10.0f) { g_conf[i] = g_conf.back(); g_conf.pop_back(); } else i++;
    }
    // ambient: gold motes drift up once the castle is awake, soft fireflies before
    State& s = st();
    float rate = 0.8f + 10.0f * s.awaken;
    if (rnd() < dt * rate)
    {
        float x = rnd(150, 850), y = rnd(BANK_Y, 300);
        Col c = s.awaken > 0.3f ? (rnd() < 0.5f ? Col(1.0f, 0.88f, 0.45f) : Col(0.85f, 0.65f, 1.0f)) : Col(1.0f, 0.95f, 0.65f);
        g_ps.motes(x, y, 1, c, 18);
    }
    if (s.chestOpen > 0.15f && s.phase <= TREASURE_OPENING + 1 && rnd() < dt * 18.0f) goldRising(CHEST_X, CHEST_Y + 30, 1);
}

void sparkleBurst(float x, float y, int n, bool gold)
{
    g_ps.sparkles(x, y, n, gold ? Col(1.0f, 0.88f, 0.40f) : Col(0.80f, 0.70f, 1.0f), 130, 8);
}
void goldRising(float x, float y, int n)
{
    for (int i = 0; i < n; i++)
    {
        fx::Particle p;
        p.x = x + rnd(-18, 18); p.y = y; p.vx = rnd(-14, 14); p.vy = rnd(40, 110); p.gravity = -6.0f;
        p.life = p.maxLife = rnd(1.8f, 3.2f); p.size = rnd(4, 8); p.rot = rnd(0, 6); p.vr = rnd(-3, 3); p.phase = rnd(0, 6);
        p.c = Col(1.0f, rnd(0.78f, 0.92f), rnd(0.25f, 0.5f)); p.kind = fx::PK_SPARK; p.groundY = -1;
        g_ps.add(p);
    }
}
void confetti(float x, float y, int n)
{
    static const Col cols[] = { Col(1.0f, 0.82f, 0.35f), Col(0.85f, 0.60f, 1.0f), Col(0.50f, 0.85f, 1.0f), Col(1.0f, 0.60f, 0.75f) };
    for (int i = 0; i < n && g_conf.size() < 260; i++)
    {
        Conf c; c.x = x + rnd(-60, 60); c.y = y; c.vx = rnd(-60, 60); c.vy = rnd(-20, 90); c.rot = rnd(0, 6.28f);
        c.vr = rnd(-6, 6); c.life = 0; c.size = rnd(4, 8); c.c = cols[rndi(4)]; g_conf.push_back(c);
    }
}

void flame(float x, float y, int dir, float power)
{
    for (int i = 0; i < 3; i++)
    {
        Flame f; f.x = x; f.y = y + rnd(-3, 3);
        f.vx = dir * rnd(140, 230) * power; f.vy = rnd(-25, 25); f.life = rnd(0.35f, 0.6f); f.size = rnd(7, 11);
        g_flame.push_back(f);
    }
    if (rnd() < 0.5f) g_ps.sparkles(x + dir * 40, y, 1, Col(1.0f, 0.7f, 0.2f), 60, 5);
}

void drawFlames()
{
    for (size_t i = 0; i < g_flame.size(); i++)
    {
        const Flame& f = g_flame[i];
        float k = clamp01(f.life / 0.6f);
        glow(f.x, f.y, f.size * 1.8f, Col(1.0f, 0.55f, 0.15f, 0.55f * k));
        circle(f.x, f.y, f.size * 0.8f, Col(1.0f, 0.55f, 0.15f, 0.8f * k));
        circle(f.x, f.y, f.size * 0.45f, Col(1.0f, 0.92f, 0.45f, 0.9f * k));
    }
}

void drawStars(float visible)
{
    float v = clamp01(visible) * (1.0f - 0.55f * st().light);
    if (v <= 0.01f) return;
    for (int i = 0; i < 70; i++)
    {
        const Star& s = g_star[i];
        float tw = 0.5f + 0.5f * std::sin(g_t * s.sp + s.ph);
        float a = v * (0.35f + 0.65f * tw);
        if (s.r > 2.4f) sparkle4(s.x, s.y, s.r * (1.2f + tw), g_t * 0.2f + s.ph, Col(1.0f, 0.97f, 0.85f, a));
        else circle(s.x, s.y, s.r * (0.7f + 0.4f * tw), Col(1.0f, 0.97f, 0.88f, a));
    }
    if (g_shoot.on)
    {
        float k = g_shoot.t / 1.1f;
        float x = g_shoot.x + k * 220, y = g_shoot.y - k * 110;
        for (int i = 0; i < 12; i++) circle(x - i * 8, y + i * 4, 2.6f - i * 0.18f, Col(1.0f, 0.95f, 0.8f, (1 - k) * (1 - i / 12.0f)));
        glow(x, y, 16, Col(1.0f, 0.95f, 0.8f, 0.5f * (1 - k)));
    }
}

void drawParticles() { g_ps.draw(); drawFlames();
    for (size_t i = 0; i < g_conf.size(); i++)
    {
        const Conf& c = g_conf[i];
        glPushMatrix(); glTranslatef(c.x, c.y, 0); glRotatef(c.rot * 57.3f, 0, 0, 1);
        rect(-c.size / 2, -c.size / 4, c.size / 2, c.size / 4, c.c); glPopMatrix();
    }
}

void drawRipples()
{
    for (size_t i = 0; i < g_rip.size(); i++)
    {
        const Rip& r = g_rip[i]; float k = r.t / 1.5f;
        for (int q = 0; q < 3; q++)
        {
            float kk = clamp01(k * 1.4f - q * 0.18f); if (kk <= 0) continue;
            ring(r.x, r.y, 4 + kk * 32, 5.5f + kk * 32, Col(1, 1, 1, 0.5f * (1 - kk) * (1 - k)));
        }
    }
}

void drawLightOverlay()
{
    State& s = st();
    // lighting changes gradually: twilight -> brighter -> golden -> glowing
    float a = 0.10f * s.light + 0.10f * s.awaken;
    if (a > 0.001f) overlay(Col(1.0f, 0.86f, 0.55f, a));
    // golden glow around the chest and a magical haze while it opens
    if (s.chestOpen > 0.01f)
    {
        float k = s.chestOpen * (s.phase <= TREASURE_OPENING ? 1.0f : 0.5f);
        glow(CHEST_X, CHEST_Y + 28, 150 + 90 * k, Col(1.0f, 0.86f, 0.40f, 0.45f * k));
        if (s.phase == TREASURE_OPENING) overlay(Col(1.0f, 0.88f, 0.5f, 0.12f * s.chestOpen * (0.6f + 0.4f * std::sin(g_t * 5))));
    }
}

void drawPortal()
{
    State& s = st();
    float p = s.portal;
    if (p <= 0.01f) return;
    float k = easeOutBack(clamp01(p));
    float pulse = 1.0f + 0.07f * std::sin(g_t * 3.0f);
    float r = PORTAL_R * k * pulse;
    glow(PORTAL_X, PORTAL_Y, r * 2.6f, Col(0.75f, 0.55f, 1.0f, 0.35f * p));
    glow(PORTAL_X, PORTAL_Y, r * 1.7f, Col(0.55f, 0.90f, 1.0f, 0.30f * p));
    // swirling disc
    circle(PORTAL_X, PORTAL_Y, r, Col(0.22f, 0.12f, 0.45f, 0.95f * p));
    for (int i = 0; i < 6; i++)
    {
        float a0 = g_t * (0.9f + i * 0.2f) * (i % 2 ? -1 : 1) + i * 1.1f;
        float rr = r * (0.88f - i * 0.13f);
        circle(PORTAL_X + std::cos(a0) * rr * 0.18f, PORTAL_Y + std::sin(a0) * rr * 0.18f, rr, Col(0.45f + 0.08f * i, 0.30f + 0.1f * (i % 3), 0.85f, 0.35f * p));
    }
    circle(PORTAL_X, PORTAL_Y, r * 0.35f, Col(1.0f, 0.95f, 1.0f, 0.75f * p));
    ring(PORTAL_X, PORTAL_Y, r, r + 8, Col(1.0f, 0.85f, 0.45f, 0.95f * p));
    ring(PORTAL_X, PORTAL_Y, r + 8, r + 12, Col(0.85f, 0.65f, 1.0f, 0.7f * p));
    // particles orbiting the ring
    for (int i = 0; i < 18; i++)
    {
        float a0 = g_orb * 1.4f + i * (2 * PI / 18.0f);
        float rr = r + 20 + 8 * std::sin(g_orb * 2 + i);
        Col c = (i % 3 == 0) ? Col(1.0f, 0.88f, 0.45f) : ((i % 3 == 1) ? Col(0.85f, 0.65f, 1.0f) : Col(0.5f, 0.9f, 1.0f));
        sparkle4(PORTAL_X + std::cos(a0) * rr, PORTAL_Y + std::sin(a0) * rr * 1.05f, 3.5f + 2.0f * std::sin(g_orb * 3 + i), a0, withA(c, p));
    }
    if (rnd() < 0.5f) g_ps.motes(PORTAL_X + rnd(-r, r), PORTAL_Y + rnd(-r, r), 1, Col(0.85f, 0.7f, 1.0f), 10);
}
}

#include <GL/freeglut.h>
#include <cmath>
#include <vector>

#include "chapters/chapter2/village_effects.h"
#include "chapters/chapter2/village_layout.h"

using namespace pl;

namespace village_fx
{
struct Confetti { float x, y, vx, vy, rot, vr, life, size; Col c; };
static fx::ParticleSystem g_ps;
static std::vector<Confetti> g_conf;

struct Fly { float cx, cy, rx, ry, sp, ph; Col c; float x, y; };
static Fly g_fly[5] = {
    { 200, 150, 150, 26, 0.45f, 0.0f, Col(1.0f, 0.62f, 0.25f), 0, 0 },
    { 430, 140, 60, 20, 0.60f, 1.3f, Col(0.95f, 0.50f, 0.75f), 0, 0 },
    { 570, 145, 60, 22, 0.52f, 2.6f, Col(0.55f, 0.72f, 1.0f), 0, 0 },
    { 810, 165, 120, 30, 0.40f, 3.9f, Col(1.0f, 0.90f, 0.35f), 0, 0 },
    { 340, 300, 160, 40, 0.35f, 5.1f, Col(0.80f, 0.60f, 0.95f), 0, 0 } };
static float g_excite = 0.0f, g_flyT = 0.0f, g_exX = 500, g_exY = 150;

fx::ParticleSystem& particles() { return g_ps; }

void init() { g_ps.clear(); g_conf.clear(); g_conf.reserve(300); g_excite = 0; g_flyT = 0; }

void update(float dt)
{
    g_ps.update(dt);
    g_excite -= dt * 0.25f; if (g_excite < 0) g_excite = 0;
    g_flyT += dt * (1.0f + 1.8f * g_excite);
    for (size_t i = 0; i < g_conf.size();)
    {
        Confetti& c = g_conf[i];
        c.life += dt;
        c.vy -= 60.0f * dt;
        if (c.vy < -70.0f) c.vy = -70.0f;
        c.vx *= (1.0f - 0.6f * dt);
        c.x += (c.vx + std::sin(c.life * 4.0f + c.rot) * 20.0f) * dt;
        c.y += c.vy * dt;
        c.rot += c.vr * dt;
        if (c.life > 6.0f || c.y < village::B - 10.0f) { g_conf[i] = g_conf.back(); g_conf.pop_back(); }
        else i++;
    }
}

void sparkleBurst(float x, float y, int n, bool gold)
{
    g_ps.sparkles(x, y, n, gold ? Col(1.0f, 0.88f, 0.40f) : Col(0.70f, 0.92f, 1.0f), 130, 8);
}

void goldDust(float x, float y) { g_ps.motes(x, y, 2, Col(1.0f, 0.88f, 0.45f), 22); }

void confetti(float x, float y, int n)
{
    static const Col cols[] = { Col(0.95f, 0.40f, 0.40f), Col(0.98f, 0.82f, 0.32f), Col(0.45f, 0.72f, 0.92f),
                                Col(0.55f, 0.82f, 0.45f), Col(0.85f, 0.55f, 0.85f) };
    for (int i = 0; i < n && g_conf.size() < 260; i++)
    {
        Confetti c;
        c.x = x + rnd(-40, 40); c.y = y + rnd(-10, 10);
        c.vx = rnd(-120, 120); c.vy = rnd(80, 260);
        c.rot = rnd(0, 6.28f); c.vr = rnd(-8, 8); c.life = 0; c.size = rnd(3, 6);
        c.c = cols[rndi(5)];
        g_conf.push_back(c);
    }
}

void exciteButterflies(float x, float y) { g_excite = std::min(1.0f, g_excite + 0.35f); g_exX = x; g_exY = y; }

bool pokeButterfly(float x, float y, bool react)
{
    for (int i = 0; i < 5; i++)
        if (std::hypot(x - g_fly[i].x, y - g_fly[i].y) < 22 && g_fly[i].x != 0)
        {
            if (react) { g_excite = std::min(1.0f, g_excite + 0.5f); g_ps.sparkles(g_fly[i].x, g_fly[i].y, 8, g_fly[i].c, 60, 5); }
            return true;
        }
    return false;
}

void drawButterflies(float alive)
{
    float vis = clamp01((alive - 0.25f) * 2.0f);
    if (vis <= 0.01f) { for (int i = 0; i < 5; i++) g_fly[i].x = 0; return; }
    for (int i = 0; i < 5; i++)
    {
        Fly& f = g_fly[i];
        float a = g_flyT * f.sp + f.ph;
        float x = f.cx + std::cos(a) * f.rx, y = f.cy + std::sin(a * 1.7f) * f.ry + std::sin(a * 4.0f) * 6.0f;
        float pull = g_excite * 0.35f;                         // excited ones drift toward the touched flower
        x = lerp(x, g_exX, pull); y = lerp(y, g_exY + 25, pull);
        f.x = x; f.y = y;
        float dirx = -std::sin(a) * f.rx;
        float flap = std::fabs(std::sin(g_flyT * (9.0f + i) * (1.0f + g_excite)));
        glPushMatrix();
        glTranslatef(x, y, 0);
        glScalef(vis * (dirx >= 0 ? 1.0f : -1.0f), vis, 1);
        float w = 4.0f + 7.0f * flap;
        paperShadow(1.2f, -1.2f, 0.15f);
        ellipse(-w * 0.55f, 4, w, 6.5f, f.c);
        ellipse(-w * 0.45f, -4, w * 0.75f, 5.0f, shade(f.c, 0.85f));
        noShadow();
        circle(-w * 0.55f, 5, 1.6f, Col(1, 1, 1, 0.7f));
        line(0, 4, 0, -5, 2.2f, Col(0.25f, 0.15f, 0.1f));
        line(0, 4, 3, 9, 1.0f, Col(0.25f, 0.15f, 0.1f));
        line(0, 4, -2, 9, 1.0f, Col(0.25f, 0.15f, 0.1f));
        glPopMatrix();
    }
}

void drawFront()
{
    g_ps.draw();
    for (size_t i = 0; i < g_conf.size(); i++)
    {
        const Confetti& c = g_conf[i];
        float fade = c.life > 5.0f ? 6.0f - c.life : 1.0f;
        float sx = std::fabs(std::cos(c.rot));
        glPushMatrix();
        glTranslatef(c.x, c.y, 0);
        glRotatef(c.rot * 20.0f, 0, 0, 1);
        rect(-c.size * sx, -c.size * 0.6f, c.size * sx, c.size * 0.6f, Col(c.c.r, c.c.g, c.c.b, fade));
        glPopMatrix();
    }
}
}

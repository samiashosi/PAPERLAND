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

fx::ParticleSystem& particles() { return g_ps; }

void init() { g_ps.clear(); g_conf.clear(); g_conf.reserve(300); }

void update(float dt)
{
    g_ps.update(dt);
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

#include "confetti.h"
#include <cstdlib>

static float rnd(float a, float b) { return a + (b - a) * (std::rand() / (float)RAND_MAX); }

void spawnConfetti(std::vector<Particle>& ps, int n, float aspect) {
    static const Col pal[6] = { {1.0f,0.25f,0.30f}, {1.0f,0.80f,0.20f}, {0.30f,0.90f,0.40f},
                                {0.30f,0.60f,1.0f}, {0.80f,0.40f,1.0f}, {1.0f,0.50f,0.80f} };
    for (int i = 0; i < n; i++) {
        Particle p;
        p.pos   = { rnd(-aspect, aspect), rnd(1.05f, 1.7f) };
        p.vel   = { rnd(-0.15f, 0.15f), rnd(-0.9f, -0.4f) };
        p.angle = rnd(0.0f, 6.28f);
        p.spin  = rnd(-6.0f, 6.0f);
        p.size  = rnd(12.0f, 22.0f);
        p.phase = rnd(0.0f, 6.28f);
        p.col   = pal[std::rand() % 6];
        ps.push_back(p);
    }
}

void updateConfetti(std::vector<Particle>& ps, float dt, float now) {
    for (size_t i = 0; i < ps.size();) {
        Particle& p = ps[i];
        p.pos.x += (p.vel.x + 0.25f * std::sin(now * 3.0f + p.phase)) * dt;   // njihanje
        p.pos.y += p.vel.y * dt;                                              // pad
        p.angle += p.spin * dt;                                               // rotacija
        if (p.pos.y < -1.1f) { ps[i] = ps.back(); ps.pop_back(); }            // ispala ispod ekrana
        else i++;
    }
}

void fillConfettiBuffer(const std::vector<Particle>& ps, std::vector<float>& buf) {
    buf.clear();
    buf.reserve(ps.size() * 7);
    for (const Particle& p : ps) {
        buf.push_back(p.pos.x); buf.push_back(p.pos.y);
        buf.push_back(p.angle); buf.push_back(p.size);
        buf.push_back(p.col.r); buf.push_back(p.col.g); buf.push_back(p.col.b);
    }
}

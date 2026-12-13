// confetti.h - sistem cestica za konfete (simulacija na CPU-u)
#pragma once
#include <vector>
#include "math2d.h"

struct Particle { V2 pos, vel; float angle, spin, size, phase; Col col; };

// dodaje n novih cestica iznad ekrana
void spawnConfetti(std::vector<Particle>& ps, int n, float aspect);

// pomera cestice (pad, njihanje, rotacija) i brise one ispod ekrana
void updateConfetti(std::vector<Particle>& ps, float dt, float now);

// puni bafer za graficku: po 7 float po cestici (pozicija2, ugao, velicina, boja3)
void fillConfettiBuffer(const std::vector<Particle>& ps, std::vector<float>& buf);

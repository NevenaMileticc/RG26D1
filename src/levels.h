// levels.h - definicije nivoa
#pragma once
#include <vector>
#include "optics.h"

struct Target { V2 pos; float r; float nmMin, nmMax; };   // meta: centar, poluprecnik, opseg talasnih duzina

// da li duz a-b (zrak talasne duzine nm) pogadja metu
inline bool targetHit(const Target& t, float nm, V2 a, V2 b) {
    return nm >= t.nmMin && nm <= t.nmMax && distPointSeg(t.pos, a, b) < t.r;
}

struct Level {
    std::vector<Mirror> mirrors;     // pocetne pozicije ogledala
    Prism prism;                     // pocetna pozicija prizme
    std::vector<Target> targets;
};

std::vector<Level> makeLevels();

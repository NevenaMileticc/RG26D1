// math2d.h - osnovni 2D tipovi i geometrija (header-only)
#pragma once
#include <cmath>

struct V2  { float x, y; };            // 2D tacka ili vektor
struct Col { float r, g, b; };         // boja (HDR, moze preci 1.0)

inline V2    operator+(V2 a, V2 b)    { return {a.x + b.x, a.y + b.y}; }
inline V2    operator-(V2 a, V2 b)    { return {a.x - b.x, a.y - b.y}; }
inline V2    operator*(V2 a, float s) { return {a.x * s, a.y * s}; }
inline float dot(V2 a, V2 b)          { return a.x * b.x + a.y * b.y; }
inline float cross(V2 a, V2 b)        { return a.x * b.y - a.y * b.x; }
inline V2    normalize(V2 a)          { float l = std::sqrt(dot(a, a)); return {a.x / l, a.y / l}; }

// rastojanje tacke p od duzi ab
inline float distPointSeg(V2 p, V2 a, V2 b) {
    V2 pa = p - a, ba = b - a;
    float h = dot(pa, ba) / dot(ba, ba);
    h = h < 0.0f ? 0.0f : (h > 1.0f ? 1.0f : h);
    V2 q = pa - ba * h;
    return std::sqrt(dot(q, q));
}

// rotacija tacke p oko centra c za ugao ang (radijani)
inline V2 rotateAround(V2 p, V2 c, float ang) {
    float s = std::sin(ang), co = std::cos(ang);
    V2 d = p - c;
    return { c.x + d.x * co - d.y * s, c.y + d.x * s + d.y * co };
}

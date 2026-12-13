#include "generator.h"
#include <random>
#include <algorithm>

// Algoritam ide UNAZAD: prvo nasumicno napravi RESENJE (prizma i ogledala na pozicijama kroz koje
// zraci stvarno idu), pa mete postavi tamo gde zraci zavrse. Zato je nivo resiv po konstrukciji.
// Zatim odbaci nivoe koji su losi (mete preblizu, ogledalo nepotrebno, previse osetljiv raspored).

namespace {

struct Rng {
    std::mt19937 g;
    explicit Rng(unsigned s) : g(s) {}
    float f(float a, float b) { return std::uniform_real_distribution<float>(a, b)(g); }
    int   i(int a, int b)     { return std::uniform_int_distribution<int>(a, b)(g); }
};

const float kPi = 3.14159265f;
const int   kMaxSeg = 8;
const int   kRedSample  = 6;     // 657 nm, sredina crvenog opsega (600-700)
const int   kBlueSample = 1;     // 443 nm, sredina plavog opsega (400-490)
const float kBoxX = 1.55f, kBoxY = 0.88f;    // meta mora da bude unutar ove oblasti

struct Scene { Prism prism; std::vector<Mirror> mir; };

Prism movePrism(const Prism& p, float dx, float dy) {
    Prism q = p;
    for (auto& v : q.v) { v.x += dx; v.y += dy; }
    return q;
}

Mirror makeMirror(V2 c, float ang, float len) {
    V2 d = {std::cos(ang) * len * 0.5f, std::sin(ang) * len * 0.5f};
    return { c - d, c + d };
}

Mirror moveMirror(const Mirror& m, float dx, float dy, float rot) {
    V2 c = (m.a + m.b) * 0.5f;
    Mirror r = { rotateAround(m.a, c, rot), rotateAround(m.b, c, rot) };
    r.a.x += dx; r.a.y += dy; r.b.x += dx; r.b.y += dy;
    return r;
}

// koliko daleko moze zrak iz tacke a u pravcu d dok ne izadje iz oblasti (box)
float distToBox(V2 a, V2 d) {
    float t = 1e9f;
    if (d.x >  1e-6f) t = std::min(t, ( kBoxX - a.x) / d.x);
    if (d.x < -1e-6f) t = std::min(t, (-kBoxX - a.x) / d.x);
    if (d.y >  1e-6f) t = std::min(t, ( kBoxY - a.y) / d.y);
    if (d.y < -1e-6f) t = std::min(t, (-kBoxY - a.y) / d.y);
    return t;
}

// koje su mete pogodjene u datoj sceni
void evaluate(const Scene& s, const std::vector<Target>& tg, bool* hit) {
    for (size_t t = 0; t < tg.size(); t++) hit[t] = false;
    for (int w = 0; w < kNumWavelengths; w++) {
        float nm = sampleNm(w);
        std::vector<V2> p = traceRay(kEmitter, laserDir(), nm / 1000.0f, s.mir, s.prism, kMaxSeg);
        for (size_t k = 0; k + 1 < p.size(); k++)
            for (size_t t = 0; t < tg.size(); t++)
                if (targetHit(tg[t], nm, p[k], p[k + 1])) hit[t] = true;
    }
}

bool solved(const Scene& s, const std::vector<Target>& tg) {
    bool hit[4];
    evaluate(s, tg, hit);
    for (size_t t = 0; t < tg.size(); t++) if (!hit[t]) return false;
    return true;
}

// poslednji (beskonacni) segment zraka jednog uzorka: pocetak a i pravac d
bool lastSegment(const Scene& s, int sample, V2& a, V2& d) {
    std::vector<V2> p = traceRay(kEmitter, laserDir(), sampleNm(sample) / 1000.0f, s.mir, s.prism, kMaxSeg);
    size_t n = p.size();
    if (n < 2) return false;
    a = p[n - 2];
    d = normalize(p[n - 1] - p[n - 2]);
    return true;
}

}  // namespace

#ifdef GEN_DEBUG
std::vector<Mirror> g_dbgMirrors; Prism g_dbgPrism; int g_dbgAttempts = 0;
#endif

Level generateLevel(unsigned seed, int difficulty) {
    Rng R(seed);
    int   k      = difficulty <= 1 ? 1 : (difficulty <= 3 ? 2 : 3);        // potrebna ogledala
    int   decoys = difficulty >= 5 ? 2 : (difficulty >= 3 ? 1 : 0);        // suvisna ogledala
    float radius = std::max(0.08f, 0.14f - 0.01f * difficulty);

    const Prism base = {{ {-0.30f, -0.17f}, {0.30f, -0.17f}, {0.0f, 0.35f} }};
    const Prism start = movePrism(base, 0.0f, -0.6f);                      // pocetak: prizma dole, van zraka
    const V2 slots[5] = { {-1.1f, 0.8f}, {-0.6f, 0.8f}, {-1.1f, 0.5f}, {-0.6f, 0.5f}, {-1.1f, 0.2f} };

    for (int attempt = 0; attempt < 6000; attempt++) {
#ifdef GEN_DEBUG
        g_dbgAttempts = attempt + 1;
#endif
        // 1) resenje: prizma blizu sredine (mala nasumicna pomeranja), ugao ostaje isti
        Scene sol;
        sol.prism = movePrism(base, R.f(-0.15f, 0.15f), R.f(-0.08f, 0.08f));
        bool ok = true;
        for (int w = 0; w < kNumWavelengths && ok; w++) {          // svi zraci moraju da prodju kroz prizmu
            auto p = traceRay(kEmitter, laserDir(), sampleNm(w) / 1000.0f, {}, sol.prism, kMaxSeg);
            if (p.size() != 4) ok = false;
        }
        if (!ok) continue;

        // 2) ogledala: svako se stavlja na putanju crvenog ili plavog zraka i okrece za 30-150 stepeni
        for (int m = 0; m < k && ok; m++) {
            V2 a, d;
            if (!lastSegment(sol, R.i(0, 1) ? kRedSample : kBlueSample, a, d)) { ok = false; break; }
            float tBox = distToBox(a, d);
            if (tBox < 0.5f) { ok = false; break; }
            V2 P = a + d * R.f(0.25f, 0.85f) * tBox;
            float turn = R.f(30.0f, 150.0f) * kPi / 180.0f * (R.i(0, 1) ? 1.0f : -1.0f);
            V2 nd = { d.x * std::cos(turn) - d.y * std::sin(turn), d.x * std::sin(turn) + d.y * std::cos(turn) };
            V2 n  = normalize(nd - d);                              // normala ogledala: n ~ d' - d
            sol.mir.push_back(makeMirror(P, std::atan2(n.x, -n.y), 0.30f));   // pravac ogledala je normalan na n
        }
        if (!ok) continue;

        // 3) mete: na krajnjem segmentu crvenog i plavog zraka, unutar ekrana
        std::vector<Target> tg;
        for (int g = 0; g < 2 && ok; g++) {
            V2 a, d;
            if (!lastSegment(sol, g == 0 ? kRedSample : kBlueSample, a, d)) { ok = false; break; }
            float tBox = distToBox(a, d);
            if (tBox < 0.5f) { ok = false; break; }
            V2 c = a + d * R.f(0.35f, 0.9f) * tBox;
            tg.push_back({ c, radius, g == 0 ? 600.0f : 400.0f, g == 0 ? 700.0f : 490.0f });
        }
        if (!ok) continue;

        // 4) provere kvaliteta
        if (!solved(sol, tg)) continue;
        V2 dd = tg[0].pos - tg[1].pos;
        if (std::sqrt(dot(dd, dd)) < 2 * radius + 0.15f) continue;                  // mete se preklapaju
        for (const Target& t : tg) {                                                // meta ne sme da bude na objektu
            if (inTriangle(t.pos, sol.prism)) { ok = false; break; }
            for (int j = 0; j < 3; j++)
                if (distPointSeg(t.pos, sol.prism.v[j], sol.prism.v[(j + 1) % 3]) < radius + 0.05f) ok = false;
            for (const Mirror& m : sol.mir)
                if (distPointSeg(t.pos, m.a, m.b) < radius + 0.05f) ok = false;
        }
        if (!ok) continue;
        for (size_t j = 0; j < sol.mir.size(); j++) {                               // svako ogledalo mora da bude potrebno
            Scene w = sol; w.mir.erase(w.mir.begin() + j);
            if (solved(w, tg)) { ok = false; break; }
        }
        if (!ok) continue;
        int good = 0, tries = 40;                                                   // otpornost na male greske igraca
        for (int r = 0; r < tries; r++) {
            Scene w; w.prism = movePrism(sol.prism, R.f(-0.025f, 0.025f), R.f(-0.025f, 0.025f));
            for (const Mirror& m : sol.mir)
                w.mir.push_back(moveMirror(m, R.f(-0.025f, 0.025f), R.f(-0.025f, 0.025f), R.f(-0.04f, 0.04f)));
            if (solved(w, tg)) good++;
        }
        if (good < tries * 4 / 10) continue;

        // 5) pocetni raspored: potrebna + suvisna ogledala na nasumicnim "mestima" levo gore, prizma dole
        Level L;
        std::vector<int> order = {0, 1, 2, 3, 4};
        std::shuffle(order.begin(), order.end(), R.g);
        for (int i = 0; i < k + decoys; i++)
            L.mirrors.push_back(makeMirror({slots[order[i]].x + R.f(-0.1f, 0.1f), slots[order[i]].y}, R.f(0.0f, kPi), 0.30f));
        L.prism = start;
        L.targets = tg;
        Scene st; st.prism = L.prism; st.mir = L.mirrors;
        if (solved(st, tg)) continue;                                               // ne sme da bude resen na pocetku
#ifdef GEN_DEBUG
        g_dbgMirrors = sol.mir; g_dbgPrism = sol.prism;
#endif
        return L;
    }
    return makeLevels().back();           // rezerva (veoma redak slucaj)
}
